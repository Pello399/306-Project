// COE 306 - Introduction to Embedded Systems (Term 261)
// Course Project - Controller (GY-ICM20948V2 over I2C1 header)
// Ahmed Shabana - s202432520
// Omar Almutairi - 202350730

#ifndef IMU_INCLUDED
#define IMU_INCLUDED

#define IMU_SAMPLES_BUFFER_SIZE 10

enum ImuState {
	IMU_NOT_READY,
	IMU_WAKE_ADDR,
	IMU_WAKE_REG,
	IMU_WAKE_VAL,
	IMU_WAKE_STOP,
	IMU_READ_START,
	IMU_READ_WADDR,
	IMU_READ_REG,
	IMU_READ_RSTART,
	IMU_READ_RADDR,
	IMU_READ_FIRST_ACK,
	IMU_READ_DATA
};

extern volatile signed short ax, ay, az; // 16-bit accelerometer X, Y, Z
extern volatile signed short gx, gy, gz; // 16-bit gyroscope X, Y, Z
extern volatile int imu_done; // 1 when all 6 axes are updated

void imu_handler(void);

void TIMER2_IRQHandler(void);

void imu_config(void);

int imu_main(void);

#endif
