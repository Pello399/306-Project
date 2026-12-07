#include "LPC17xx.h"
#include <stdio.h>
#include "accelerometer.h"


enum AccelerometerState accelerometer_state = NOT_READY;
enum AccelerometerState accelerometer_recieve_variable = XL;

signed int x, y, z;
int accel_done = 1; // 1 when x, y, z are fully updated (idle until next sample)


void accelerometer_handler(void) {
	// Advances the ADXL345 SPI state machine one step
	// printf("%d\n", LPC_SSP0 -> SR & (1<<4));
	int not_busy = !(LPC_SSP0 -> SR & (1<<4));

	static int xl, yl, zl;

	// State transitions
	switch (accelerometer_state) {
		case NOT_READY:{
			if (not_busy) {
				LPC_GPIO0 -> FIOCLR = (1<<16); // Make the GPIO pin LOW
				LPC_SSP0 -> DR = 0x2D; // The address of the register in the device
				accelerometer_state = WAIT_AFTER_SENDING_ADDRESS_FOR_READY;
			}
			break;}

		case WAIT_AFTER_SENDING_ADDRESS_FOR_READY:{
			if (not_busy) {
				LPC_SSP0 -> DR; // Accessing DR register will clear what was received
				LPC_SSP0 -> DR = 8; // 8 is sent to the register that has the address
				accelerometer_state = WAIT_AFTER_SENDING_8_FOR_READY;
			}
			break;}

		case WAIT_AFTER_SENDING_8_FOR_READY:{
			if (not_busy) {
				LPC_SSP0 -> DR; // Accessing DR register will clear what was received
				LPC_GPIO0 -> FIOSET = (1<<16); // Make the GPIO pin HIGH (end of this transfer)
				accelerometer_state = SEND_ADDRESS_FOR_RECIEVE_XYZ;
			}
			break;}

		case SEND_ADDRESS_FOR_RECIEVE_XYZ:{
			if (not_busy) {
				LPC_GPIO0 -> FIOCLR = (1<<16); // Make the GPIO pin LOW (start of a new transfer)

				// Determine what data to request
				switch (accelerometer_recieve_variable) {
					case XL: {
						LPC_SSP0 -> DR = 0x32 | (1 << 7); // The address of the register in the device
						break;}
					case XH: {
						LPC_SSP0 -> DR = 0x33 | (1 << 7); // The address of the register in the device
						break;}
					case YL: {
						LPC_SSP0 -> DR = 0x34 | (1 << 7); // The address of the register in the device
						break;}
					case YH: {
						LPC_SSP0 -> DR = 0x35 | (1 << 7); // The address of the register in the device
						break;}
					case ZL: {
						LPC_SSP0 -> DR = 0x36 | (1 << 7); // The address of the register in the device
						break;}
					case ZH: {
						LPC_SSP0 -> DR = 0x37 | (1 << 7); // The address of the register in the device
						break;}
					default: accelerometer_recieve_variable = XL;
				}
				accelerometer_state = WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ;
			}
			break;}

		case WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ:{
			if (not_busy) {
				LPC_SSP0 -> DR; // Accessing DR register will clear what was received
				LPC_SSP0 -> DR = 0x00; // DUMMY is sent to the register that has the address
				accelerometer_state = WAIT_AFTER_FOR_RECIEVE_XYZ;
			}
			break;}

		case WAIT_AFTER_FOR_RECIEVE_XYZ:{
			if (not_busy) {
				// Receive good data, then assign to correct variable
				int good_data = LPC_SSP0 -> DR; // Accessing DR register will clear what was received
				LPC_GPIO0 -> FIOSET = (1<<16); // Make the GPIO pin HIGH (end of this transfer)
				switch (accelerometer_recieve_variable) {
					case XL: {
						xl = good_data;
						accelerometer_recieve_variable = XH; // Next variable
						break;}
					case XH: {
						x = (((signed int) (good_data << 30)) >> 22) | xl; // x is the concatenation of xl and xh
						accelerometer_recieve_variable = YL; // Next variable
						break;}
					case YL: {
						yl = good_data;
						accelerometer_recieve_variable = YH; // Next variable
						break;}
					case YH: {
						y = (((signed int) (good_data << 30)) >> 22) | yl; // y is the concatenation of yl and yh
						accelerometer_recieve_variable = ZL; // Next variable
						break;}
					case ZL: {
						zl = good_data;
						accelerometer_recieve_variable = ZH; // Next variable
						break;}
					case ZH: {
						z = (((signed int) (good_data << 30)) >> 22) | zl; // z is the concatenation of zl and zh
						accelerometer_recieve_variable = XL; // Next variable
						accel_done = 1; // x, y, z are all updated
						break;}
					default: accelerometer_recieve_variable = XL;
				}

				accelerometer_state = SEND_ADDRESS_FOR_RECIEVE_XYZ;
			}
			break;}

		default: accelerometer_state = NOT_READY;
	}
}


void TIMER29_IRQHandler(void) {
	// Sampling timer handler: signals main to start a new x, y, z read
	if (LPC_TIM2 -> IR & 1) {
		LPC_TIM2 -> IR = 1; // Reset IR flag
		accelerometer_handler();
	}
}

void accel_config() {
	LPC_PINCON -> PINSEL0 |= (2u<<30); // P0.15 is to become SCK0
	LPC_PINCON -> PINSEL1 |= (2<<2) | (2<<4); // P0.17 is to become MISO0 and P0.18 is to become MOSI0

	LPC_GPIO0 -> FIODIR |= (1<<16); // P0.16 (p14) is the GPIO pin, output
	LPC_GPIO0 -> FIOSET = (1<<16); // Initially HIGH

	LPC_SSP0 -> CR0 |= 7 | (1<<6) | (1<<7); // 8 bit data, SPI, CPOL = 1, CPHA = 1
	// LPC_SSP0 -> CPSR = 26; // Clock prescaler (must be set): 25MHz / 26 = about 1MHz
	LPC_SSP0 -> CR1 |= (1<<1); // Enable SSP0 (master)

	// Timer2 setup: sampling timer every 15ms
	LPC_SC -> PCONP |= (1<<22); // Power on timer 2
	LPC_TIM2 -> TCR = 2; // Manual reset timer
	LPC_TIM2 -> IR = 1; // Reset IR flag
	LPC_TIM2 -> MR0 = 3 * 25000; // Assuming 25MHz, 15ms sample period
	LPC_TIM2 -> MCR = 1 | (1<<1); // Interrupt and reset on match
	LPC_TIM2 -> TCR = 1; // Start timer
	NVIC_EnableIRQ(TIMER2_IRQn);
}


int accel_main(void) {
	// SETUP
	accel_config();

	// SEND
	while (1) {
		if (accel_done) {
			printf("Current x y z : %d %d %d\n", x, y, z);
			accel_done = 0;
		}
	}
	return 0;
}
