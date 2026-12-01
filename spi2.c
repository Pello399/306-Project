//// COE 306 - Introduction to Embedded Systems (Term 261)
//// Course Project - Controller (accelerometer over SPI, polling)
//// Ahmed Shabana - s202432520
//// Omar Almutairi - 202350730
//
//#include "LPC17xx.h"
//#include <stdio.h>
//
//
//enum AccelerometerState {
//	NOT_READY,
//	WAIT_AFTER_SENDING_ADDRESS_FOR_READY,
//	WAIT_AFTER_SENDING_8_FOR_READY,
//	WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ,
//	WAIT_AFTER_FOR_RECIEVE_XYZ,
//	XL,
//	XH,
//	YL,
//	YH,
//	ZL,
//	ZH
//};
//
//enum AccelerometerState accelerometer_state= NOT_READY;
//enum AccelerometerState accelerometer_recieve_variable= XL;
//
//int x, y, z;
//
//void accelerometer_handler() {
//	printf("%d\n", LPC_SSP0 -> SR & (1<<4));
//	int not_busy = !(LPC_SSP0 -> SR & (1<<4));
//
//	static int xl, yl, zl;
//
//	// State transitions
//	switch (accelerometer_state) {
//		case NOT_READY:{
//			if (not_busy) {
//				LPC_GPIO0 -> FIOCLR = (1<<16); // Make the GPIO pin LOW
//				LPC_SSP0 -> DR = 0x2D; // The address of the register in the device
//				accelerometer_state = WAIT_AFTER_SENDING_ADDRESS_FOR_READY;
//			}
//			break;}
//
//		case WAIT_AFTER_SENDING_ADDRESS_FOR_READY:{
//			if (not_busy) {
//				LPC_SSP0 -> DR; // Accessing DR register will clear what was received
//				LPC_SSP0 -> DR = 8; // 8 is sent to the register that has the address
//				accelerometer_state = WAIT_AFTER_SENDING_8_FOR_READY;
//			}
//			break;}
//
//		case WAIT_AFTER_SENDING_8_FOR_READY:{
//			if (not_busy) {
//				LPC_SSP0 -> DR; // Accessing DR register will clear what was received
//
//				// Determine what data to request
//				switch (accelerometer_recieve_variable) {
//					case XL: {
//						LPC_SSP0 -> DR = 0x32; // The address of the register in the device
//						break;}
//					case XH: {
//						LPC_SSP0 -> DR = 0x33; // The address of the register in the device
//						break;}
//					case YL: {
//						LPC_SSP0 -> DR = 0x34; // The address of the register in the device
//						break;}
//					case YH: {
//						LPC_SSP0 -> DR = 0x35; // The address of the register in the device
//						break;}
//					case ZL: {
//						LPC_SSP0 -> DR = 0x36; // The address of the register in the device
//						break;}
//					case ZH: {
//						LPC_SSP0 -> DR = 0x37; // The address of the register in the device
//						break;}
//					default: accelerometer_recieve_variable = XL;
//				}
//				accelerometer_state = WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ;
//			}
//			break;}
//
//		case WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ:{
//			if (not_busy) {
//				LPC_SSP0 -> DR; // Accessing DR register will clear what was received
//				LPC_SSP0 -> DR = 0x00; // DUMMY is sent to the register that has the address
//				accelerometer_state = WAIT_AFTER_FOR_RECIEVE_XYZ;
//			}
//			break;}
//
//		case WAIT_AFTER_FOR_RECIEVE_XYZ:{
//			if (not_busy) {
//				// Receive good data, then assign to correct variable
//				int good_data = LPC_SSP0 -> DR; // Accessing DR register will clear what was received
//				switch (accelerometer_recieve_variable) {
//					case XL: {
//						xl = good_data;
//						accelerometer_recieve_variable = XH; // Next variable
//						break;}
//					case XH: {
//						x = (((signed int) (good_data << 30)) >> 22) | xl; //xX is the concatenation of xl and xh
//						accelerometer_recieve_variable = YL; // Next variable
//						break;}
//					case YL: {
//						yl = good_data;
//						accelerometer_recieve_variable = YH; // Next variable
//						break;}
//					case YH: {
//						y = (((signed int) (good_data << 30)) >> 22) | yl; // y is the concatenation of yl and yh
//						accelerometer_recieve_variable = ZL; // Next variable
//						break;}
//					case ZL: {
//						zl = good_data;
//						accelerometer_recieve_variable = ZH; // Next variable
//						break;}
//					case ZH: {
//						z = (((signed int) (good_data << 30)) >> 22) | zl; // z is the concatenation of zl and zh
//						accelerometer_recieve_variable = XL; // Next variable
//						break;}
//					default: accelerometer_recieve_variable = XL;
//				}
//
//				// Determine what data to request
//				switch (accelerometer_recieve_variable) {
//					case XL: {
//						LPC_SSP0 -> DR = 0x32; // The address of the register in the device
//						break;}
//					case XH: {
//						LPC_SSP0 -> DR = 0x33; // The address of the register in the device
//						break;}
//					case YL: {
//						LPC_SSP0 -> DR = 0x34; // The address of the register in the device
//						break;}
//					case YH: {
//						LPC_SSP0 -> DR = 0x35; // The address of the register in the device
//						break;}
//					case ZL: {
//						LPC_SSP0 -> DR = 0x36; // The address of the register in the device
//						break;}
//					case ZH: {
//						LPC_SSP0 -> DR = 0x37; // The address of the register in the device
//						break;}
//					default: accelerometer_recieve_variable = XL;
//				}
//				accelerometer_state = WAIT_AFTER_SENDING_ADDRESS_FOR_RECIEVE_XYZ;
//			}
//			break;}
//
//		default:accelerometer_state=NOT_READY;
//	}
//}
//
//
//int main2(void) {
//	// SETUP
//	LPC_PINCON -> PINSEL0 |= (2u<<30); // P0.15 is to become SCK0
//	LPC_PINCON -> PINSEL1 |= (2<<2); // P0.17 is to become MISO0
//	LPC_PINCON -> PINSEL1 |= (2<<4); // P0.18 is to become MOSI0
//
//	LPC_GPIO0 -> FIODIR |= (1<<16); // P0.16 (p14) is the GPIO pin, output
//	LPC_GPIO0 -> FIOSET = (1<<16); // Initially HIGH
//
//	LPC_SSP0 -> CR0 |= 7 | (1<<6) | (1<<7); // 8 bit data, SPI, CPOL = 1, CPHA = 1
//	LPC_SSP0 -> CPSR = 26; // Clock prescaler (must be set): 25MHz / 26 = about 1MHz
//	LPC_SSP0 -> CR1 |= (1<<1); // Enable SSP0 (master)
//
//	// SEND
//	while (1) {
//		printf("Current State: %d Variable:%d\n", accelerometer_state, accelerometer_recieve_variable);
//		printf("Current x y z : %d %d %d\n", x, y, z);
//		accelerometer_handler();
//		for (int i=0; i<5000000;i++);
//	}
//	return 0 ;
//}
