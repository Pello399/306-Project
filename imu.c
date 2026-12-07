// COE 306 - Introduction to Embedded Systems (Term 261)
// Course Project - Controller (GY-ICM20948V2 over I2C1, state machine)
// Ahmed Shabana - s202432520
// Omar Almutairi - 202350730

#include "LPC17xx.h"
#include "imu.h"
#include <stdio.h>

// GY-ICM20948V2 defaults to 0x69 (AD0=H on PCB); change to 0x68 if AD0 is tied to GND
#define IMU_ADDR 0x68

enum ImuState imu_state = IMU_NOT_READY;

volatile signed short ax = 0, ay = 0, az = 0;
volatile signed short gx = 0, gy = 0, gz = 0;
volatile int imu_done = 0;

int ax_samples[IMU_SAMPLES_BUFFER_SIZE];
int ay_samples[IMU_SAMPLES_BUFFER_SIZE];
int az_samples[IMU_SAMPLES_BUFFER_SIZE];
int gx_samples[IMU_SAMPLES_BUFFER_SIZE];
int gy_samples[IMU_SAMPLES_BUFFER_SIZE];
int gz_samples[IMU_SAMPLES_BUFFER_SIZE];
int ax_sample_idx = 0;
int ay_sample_idx = 0;
int az_sample_idx = 0;
int gx_sample_idx = 0;
int gy_sample_idx = 0;
int gz_sample_idx = 0;
int ax_first = 1;
int ay_first = 1;
int az_first = 1;
int gx_first = 1;
int gy_first = 1;
int gz_first = 1;


void imu_handler(void) {
	// Advances the ICM-20948 I2C1 state machine one step
	static unsigned char raw[12];
	static int byte_idx = 0;

	int si_ready = (LPC_I2C1 -> I2CONSET & (1<<3)); // SI flag: 1 when bus step finished
	unsigned int status = LPC_I2C1 -> I2STAT;

	// Auto-recover if slave NACKs or bus errors
	if (si_ready && (status == 0x20 || status == 0x30 || status == 0x48 || status == 0x00)) {
		LPC_I2C1 -> I2CONSET = (1<<4); // Send STOP
		LPC_I2C1 -> I2CONCLR = (1<<3) | (1<<5); // Clear SI and STA
		imu_state = IMU_NOT_READY;
		return;
	}

	switch (imu_state) {
		// ── Wake up ICM-20948: write 0x01 to PWR_MGMT_1 (0x06) ──
		case IMU_NOT_READY: {
			LPC_I2C1 -> I2CONSET = (1<<5); // Send START
			imu_state = IMU_WAKE_ADDR;
			break;
		}
		case IMU_WAKE_ADDR: {
			if (si_ready) {
				LPC_I2C1 -> I2DAT = (IMU_ADDR << 1); // Slave address + Write (0)
				LPC_I2C1 -> I2CONCLR = (1<<3) | (1<<5); // Clear SI and STA
				imu_state = IMU_WAKE_REG;
			}
			break;
		}
		case IMU_WAKE_REG: {
			if (si_ready) {
				LPC_I2C1 -> I2DAT = 0x06; // PWR_MGMT_1 register (Bank 0)
				LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI
				imu_state = IMU_WAKE_VAL;
			}
			break;
		}
		case IMU_WAKE_VAL: {
			if (si_ready) {
				LPC_I2C1 -> I2DAT = 0x01; // Clear SLEEP bit, auto clock
				LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI
				imu_state = IMU_WAKE_STOP;
			}
			break;
		}
		case IMU_WAKE_STOP: {
			if (si_ready) {
				LPC_I2C1 -> I2CONSET = (1<<4); // Send STOP
				LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI
				imu_state = IMU_READ_START;
			}
			break;
		}

		// ── Burst-read 12 bytes: 0x2D..0x38 (Accel XYZ + Gyro XYZ) ──
		case IMU_READ_START: {
			LPC_I2C1 -> I2CONSET = (1<<5); // Send START
			imu_state = IMU_READ_WADDR;
			break;
		}
		case IMU_READ_WADDR: {
			if (si_ready) {
				LPC_I2C1 -> I2DAT = (IMU_ADDR << 1); // Slave address + Write (0)
				LPC_I2C1 -> I2CONCLR = (1<<3) | (1<<5); // Clear SI and STA
				imu_state = IMU_READ_REG;
			}
			break;
		}
		case IMU_READ_REG: {
			if (si_ready) {
				LPC_I2C1 -> I2DAT = 0x2D; // ACCEL_XOUT_H (start of 12-byte burst)
				LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI
				imu_state = IMU_READ_RSTART;
			}
			break;
		}
		case IMU_READ_RSTART: {
			if (si_ready) {
				LPC_I2C1 -> I2CONSET = (1<<5); // Send repeated START
				LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI
				imu_state = IMU_READ_RADDR;
			}
			break;
		}
		case IMU_READ_RADDR: {
			if (si_ready) {
				LPC_I2C1 -> I2DAT = (IMU_ADDR << 1) | 1; // Slave address + Read (1)
				LPC_I2C1 -> I2CONCLR = (1<<3) | (1<<5); // Clear SI and STA
				byte_idx = 0;
				imu_state = IMU_READ_FIRST_ACK;
			}
			break;
		}
		case IMU_READ_FIRST_ACK: {
			if (si_ready) {
				LPC_I2C1 -> I2CONSET = (1<<2); // Set AA to ACK byte 0
				LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI to start receiving byte 0
				imu_state = IMU_READ_DATA;
			}
			break;
		}
		case IMU_READ_DATA: {
			if (si_ready) {
				raw[byte_idx] = LPC_I2C1 -> I2DAT; // Save received byte
				byte_idx++;

				if (byte_idx < 11) {
					LPC_I2C1 -> I2CONSET = (1<<2); // ACK next byte
					LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI
				} else if (byte_idx == 11) {
					LPC_I2C1 -> I2CONCLR = (1<<2) | (1<<3); // Clear AA (NACK final byte) and SI
				} else {
					LPC_I2C1 -> I2CONSET = (1<<4); // Send STOP
					LPC_I2C1 -> I2CONCLR = (1<<3); // Clear SI

					// Assemble 16-bit big-endian Accel and Gyro values
					signed short new_ax = (signed short)((raw[0] << 8) | raw[1]);
					signed short new_ay = (signed short)((raw[2] << 8) | raw[3]);
					signed short new_az = (signed short)((raw[4] << 8) | raw[5]);
					signed short new_gx = (signed short)((raw[6] << 8) | raw[7]);
					signed short new_gy = (signed short)((raw[8] << 8) | raw[9]);
					signed short new_gz = (signed short)((raw[10] << 8) | raw[11]);

					// Process data moving average
					ax_sample_idx = (ax_sample_idx + 1 ) % IMU_SAMPLES_BUFFER_SIZE;
					ax_samples[ax_sample_idx] = new_ax;

					// Fill buffer with all x for the first reading only
					if (ax_first) {
						ax_first = 0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							ax_samples[i] = new_ax;
						}
						ax = new_ax;
					} else {
						// Otherwise, calculate average
						int sum=0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							sum += ax_samples[i];
						}
						ax = sum / IMU_SAMPLES_BUFFER_SIZE;
					}


					// Process data moving average
					ay_sample_idx = (ay_sample_idx + 1 ) % IMU_SAMPLES_BUFFER_SIZE;
					ay_samples[ay_sample_idx] = new_ay;

					// Fill buffer with all x for the first reading only
					if (ay_first) {
						ay_first = 0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							ay_samples[i] = new_ay;
						}
						ay = new_ay;
					} else {
						// Otherwise, calculate average
						int sum=0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							sum += ay_samples[i];
						}
						ay = sum / IMU_SAMPLES_BUFFER_SIZE;
					}


					// Process data moving average
					az_sample_idx = (az_sample_idx + 1 ) % IMU_SAMPLES_BUFFER_SIZE;
					az_samples[az_sample_idx] = new_az;

					// Fill buffer with all x for the first reading only
					if (az_first) {
						az_first = 0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							az_samples[i] = new_az;
						}
						az = new_az;
					} else {
						// Otherwise, calculate average
						int sum=0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							sum += az_samples[i];
						}
						az = sum / IMU_SAMPLES_BUFFER_SIZE;
					}

					// Process data moving average
					gx_sample_idx = (gx_sample_idx + 1 ) % IMU_SAMPLES_BUFFER_SIZE;
					gx_samples[gx_sample_idx] = new_gx;

					// Fill buffer with all x for the first reading only
					if (gx_first) {
						gx_first = 0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							gx_samples[i] = new_gx;
						}
						gx = new_gx;
					} else {
						// Otherwise, calculate average
						int sum=0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							sum += gx_samples[i];
						}
						gx = sum / IMU_SAMPLES_BUFFER_SIZE;
					}


					// Process data moving average
					gy_sample_idx = (gy_sample_idx + 1 ) % IMU_SAMPLES_BUFFER_SIZE;
					gy_samples[gy_sample_idx] = new_gy;

					// Fill buffer with all x for the first reading only
					if (gy_first) {
						gy_first = 0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							gy_samples[i] = new_gy;
						}
						gy = new_gy;
					} else {
						// Otherwise, calculate average
						int sum=0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							sum += gy_samples[i];
						}
						gy = sum / IMU_SAMPLES_BUFFER_SIZE;
					}


					// Process data moving average
					gz_sample_idx = (gz_sample_idx + 1 ) % IMU_SAMPLES_BUFFER_SIZE;
					gz_samples[gz_sample_idx] = new_gz;

					// Fill buffer with all x for the first reading only
					if (gz_first) {
						gz_first = 0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							gz_samples[i] = new_gz;
						}
						gz = new_gz;
					} else {
						// Otherwise, calculate average
						int sum=0;
						for (int i=0; i<IMU_SAMPLES_BUFFER_SIZE; i++) {
							sum += gz_samples[i];
						}
						gz = sum / IMU_SAMPLES_BUFFER_SIZE;
					}


					imu_done = 1; // All 6 axes ready
					imu_state = IMU_READ_START;
				}
			}
			break;
		}

		default:
			imu_state = IMU_NOT_READY;
	}
}

void TIMER2_IRQHandler(void) {
	// Sampling timer handler: steps the IMU I2C state machine every 1ms
	if (LPC_TIM2 -> IR & 1) {
		LPC_TIM2 -> IR = 1; // Reset IR flag
		imu_handler();
	}
}

void imu_config(void) {
	// Configures I2C1 on p9 (SDA1) and p10 (SCL1) at 100kHz and Timer2 at 1ms
	LPC_SC -> PCONP |= (1<<19); // Power on I2C1
	LPC_PINCON -> PINSEL0 = (LPC_PINCON -> PINSEL0 & ~0xF) | (3<<0) | (3<<2); // P0.0=SDA1, P0.1=SCL1
	LPC_PINCON -> PINMODE0 = (LPC_PINCON -> PINMODE0 & ~0xF) | (2<<0) | (2<<2); // Neither pull-up nor pull-down
	LPC_PINCON -> PINMODE_OD0 |= (1<<0) | (1<<1); // Open-drain mode for I2C1

	LPC_I2C1 -> I2SCLH = 125; // 25MHz / 250 = 100kHz I2C clock
	LPC_I2C1 -> I2SCLL = 125;
	LPC_I2C1 -> I2CONCLR = (1<<2) | (1<<3) | (1<<5) | (1<<6); // Clear all flags
	LPC_I2C1 -> I2CONSET = (1<<6); // Enable I2C1

	// Timer2 setup: 1ms tick (17 steps = ~17ms per full 6-axis read)
	LPC_SC -> PCONP |= (1<<22); // Power on Timer2
	LPC_TIM2 -> TCR = 2; // Manual reset timer
	LPC_TIM2 -> IR = 1; // Reset IR flag
	LPC_TIM2 -> MR0 = 5 * 25000; // Assuming 25MHz, 1ms tick
	LPC_TIM2 -> MCR = 1 | (1<<1); // Interrupt and reset on match
	LPC_TIM2 -> TCR = 1; // Start timer
	NVIC_EnableIRQ(TIMER2_IRQn);
}

int imu_main(void) {
	// Standalone test: prints Accel (ax ay az) and Gyro (gx gy gz)
	imu_config();
	printf("ICM-20948 test started\n");

	while (1) {
		if (imu_done) {
			imu_done = 0;
			printf("A: %d %d %d | G: %d %d %d\n", ax, ay, az, gx, gy, gz);
		}
	}
	return 0;
}
