// COE 306 - Introduction to Embedded Systems (Term 261)
// Course Project - Controller (accelerometer over SPI, polling)
// Ahmed Shabana - s202432520
// Omar Almutairi - 202350730

#include "LPC17xx.h"
#include <stdio.h>


void spi_send(int address, int data) {
	// Writes data to a register in the accelerometer
	LPC_GPIO0 -> FIOCLR = (1<<16); // Make the GPIO pin LOW

	LPC_SSP0 -> DR = address; // The address of the register in the device
	while (LPC_SSP0 -> SR & (1<<4)) {} // Wait while busy
	LPC_SSP0 -> DR; // Accessing DR register will clear what was received

	LPC_SSP0 -> DR = data; // data is sent to the register that has the address
	while (LPC_SSP0 -> SR & (1<<4)) {} // Wait while busy
	LPC_SSP0 -> DR; // Accessing DR register will clear what was received

	LPC_GPIO0 -> FIOSET = (1<<16); // Make the GPIO pin HIGH
}

int spi_receive(int address) {
	// Reads one register in the accelerometer
	int good_data;
	LPC_GPIO0 -> FIOCLR = (1<<16); // Make the GPIO pin LOW

	LPC_SSP0 -> DR = address; // The address of the register in the device
	while (LPC_SSP0 -> SR & (1<<4)) {} // Wait while busy
	LPC_SSP0 -> DR; // Accessing DR register will clear what was received

	LPC_SSP0 -> DR = 0x00; // DUMMY is sent to the register that has the address
	while (LPC_SSP0 -> SR & (1<<4)) {} // Wait while busy
	good_data = LPC_SSP0 -> DR; // Accessing DR register will clear what was received

	LPC_GPIO0 -> FIOSET = (1<<16); // Make the GPIO pin HIGH
	return good_data;
}

int main1(void) {
	int XL, XH, YL, YH, ZL, ZH;
	short X, Y, Z;

	// SETUP
	LPC_PINCON -> PINSEL0 |= (2u<<30); // P0.15 is to become SCK0
	LPC_PINCON -> PINSEL1 |= (2<<2); // P0.17 is to become MISO0
	LPC_PINCON -> PINSEL1 |= (2<<4); // P0.18 is to become MOSI0

	LPC_GPIO0 -> FIODIR |= (1<<16); // P0.16 (p14) is the GPIO pin, output
	LPC_GPIO0 -> FIOSET = (1<<16); // Initially HIGH

	LPC_SSP0 -> CR0 |= 7 | (1<<6) | (1<<7); // 8 bit data, SPI, CPOL = 1, CPHA = 1
	LPC_SSP0 -> CPSR = 26; // Clock prescaler (must be set): 25MHz / 26 = about 1MHz
	LPC_SSP0 -> CR1 |= (1<<1); // Enable SSP0 (master)

	// SEND
	spi_send(0x2D, 8); // 8 is sent to the register that has an address of 0x2D

	XL = spi_receive(0x32); // Reads the first 8 bits of X-axis acceleration
	XH = spi_receive(0x33); // Reads the last 2 bits of X-axis acceleration
	X = (XH << 8) | XL; // X is the concatenation of XL and XH
	printf("X acceleration is %d\n", X);

	YL = spi_receive(0x34);
	YH = spi_receive(0x35);
	Y = (YH << 8) | YL;
	printf("Y acceleration is %d\n", Y);

	ZL = spi_receive(0x36);
	ZH = spi_receive(0x37);
	Z = (ZH << 8) | ZL;
	printf("Z acceleration is %d\n", Z);

	while (1) {
		XL = spi_receive(0x32); // Reads the first 8 bits of X-axis acceleration
		XH = spi_receive(0x33); // Reads the last 2 bits of X-axis acceleration
		X = (XH << 8) | XL; // X is the concatenation of XL and XH
		printf("X acceleration is %d\n", X);

		YL = spi_receive(0x34);
		YH = spi_receive(0x35);
		Y = (YH << 8) | YL;
		printf("Y acceleration is %d\n", Y);

		ZL = spi_receive(0x36);
		ZH = spi_receive(0x37);
		Z = (ZH << 8) | ZL;
		printf("Z acceleration is %d\n", Z);

		for (int i=0; i<5000000; i++);
	}
	return 0 ;
}
