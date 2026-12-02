/*
 * adc.c
 *
 *  Created on: Dec 2, 2026
 *      Author: Omar
 */
#include "LPC17xx.h"
#include <stdio.h>

#define MS 25000

int x, y;

//// Extra data and status
//	int data_status = LPC_ADC -> ADGDR;
//	int data = (data_status >> 4) & 0xFFF;
//	int channel = (data_status >> 24) & 0x7;
//	switch (channel) {
//		case 4: {
//			x = data;
//			break;}
//		case 5: {
//			y = data;
//			break;}
//		default: break;
//	}

void ADC_IRQHandler(void) {
	LPC_ADC -> ADCR &= ~(1 << 16); // Burst mode stop
//	printf("yoadc\n");
	// Extract data from enabled channels (0.4 0.5)
	int data_status;

	data_status = LPC_ADC -> ADDR4;
	if (data_status >> 31 & 1) x = (data_status >> 4) & 0xFFF;
	data_status = LPC_ADC -> ADDR5;
	if (data_status >> 31 & 1) {y = (data_status >> 4) & 0xFFF;}
	// TODO Data processing
}


void TIMER0_IRQHandler(void) {
	LPC_ADC -> ADCR |= (1 << 16); // Burst mode start
	LPC_TIM0 -> IR = 1; // Reset IR flag
	// Extract data from enabled channels (0.4 0.5)
	int data_status;

	data_status = LPC_ADC -> ADDR4;
	if (data_status >> 31 & 1) x = (data_status >> 4) & 0xFFF;
	data_status = LPC_ADC -> ADDR5;
	if (data_status >> 31 & 1) {y = (data_status >> 4) & 0xFFF;}
	// TODO Data processing
	LPC_TIM0 -> TCR = 2; // Manual reset timer
	LPC_TIM0 -> TCR = 1; // Start timer
}

int main() {
	// Configure ADC
	// Power on adc
	LPC_SC -> PCONP |= 1 << 12;
	// Enable adc, set clk div to /2, enable AD0.5 and 0.4
	LPC_ADC -> ADCR |= (1 << 21) | (3 << 8) | (1 << 4) | (1 << 5);

	// Enable ADC interrupt on last channel only (0.5) since burst mode samples all before
//	LPC_ADC -> ADINTEN |= (1 << 5);

	// Enable 1.31 y 1.30 x as AD0.5 AD0.4 pins, and disconnect internal pin resistors
	LPC_PINCON -> PINSEL3 |= (3 << 28) | (3 << 30);
//	LPC_PINCON -> PINMODE3 |= (2 << 28) | (2 << 30);

	// Start a burst enable (sampling start) timer Timer 0
	LPC_TIM0 -> TCR = 2; // Manual reset timer
	LPC_TIM0 -> MCR = 1 | (1 << 1); // Interrupt, reset on match
	LPC_TIM0 -> MR0 = 100 * MS; // 100 ms
	LPC_TIM0 -> TCR = 1; // Start timer

	// Enable ISRs and priorities
	NVIC_SetPriority(ADC_IRQn, 0);
	NVIC_SetPriority(TIMER0_IRQn, 1);
	NVIC_EnableIRQ(TIMER0_IRQn);
//	NVIC_EnableIRQ(ADC_IRQn);;

	while (1) {
		printf("x: %d y: %d\n", x, y);
		for (int i=0; i<1000000; i++);
	}
}
