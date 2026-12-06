#ifndef ACCELEROMETER_INCLUDED
#define ACCELEROMETER_INCLUDED

enum AccelerometerState {
	NOT_READY,
	WAIT_AFTER_SENDING_ADDRESS_FOR_READY,
	WAIT_AFTER_SENDING_8_FOR_READY,
	SEND_ADDRESS_FOR_RECIEVE_XYZ,
	WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ,
	WAIT_AFTER_FOR_RECIEVE_XYZ,
	XL,
	XH,
	YL,
	YH,
	ZL,
	ZH
};

extern enum AccelerometerState accelerometer_state;
extern enum AccelerometerState accelerometer_recieve_variable;

extern signed int x, y, z;
extern int accel_done; // 1 when x, y, z are fully updated (idle until next sample)


void accelerometer_handler(void);


void TIMER2_IRQHandler(void);


int accel_main(void);

void accel_config();

#endif
