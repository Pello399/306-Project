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
					ax = (signed short)((raw[0] << 8) | raw[1]);
					ay = (signed short)((raw[2] << 8) | raw[3]);
					az = (signed short)((raw[4] << 8) | raw[5]);
					gx = (signed short)((raw[6] << 8) | raw[7]);
					gy = (signed short)((raw[8] << 8) | raw[9]);
					gz = (signed short)((raw[10] << 8) | raw[11]);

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
	LPC_TIM2 -> MR0 = 25000; // Assuming 25MHz, 1ms tick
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
