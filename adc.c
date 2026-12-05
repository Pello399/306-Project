#include "LPC17xx.h"
#include "adc.h"
#include <stdio.h>


volatile int x_adc, y_adc;
void TIMER0_IRQHandler(void) {
	LPC_TIM0 -> IR = 1; // Reset IR flag

	// Extract data from enabled channels (0.4 0.5)
	int data_status;

	data_status = LPC_ADC -> ADDR4;
	if (data_status >> 31 & 1) {
		x_adc = (data_status >> 4) & 0xFFF;
	}

	data_status = LPC_ADC -> ADDR5;
	if (data_status >> 31 & 1) {y_adc = (data_status >> 4) & 0xFFF;}
	// TODO Data processing

	LPC_TIM0 -> TCR = 2; // Manual reset timer
	LPC_TIM0 -> TCR = 1; // Start timer
	int channel = (LPC_ADC -> ADGDR >> 24) & 0x7;
	LPC_ADC -> ADCR &= ~(1 << channel);
	LPC_ADC -> ADCR |= 1 << (channel+1);
	LPC_ADC -> ADCR |= (1 << 24); // Start mode start
//	printf("channel %d\n", channel);
}

int adc_main() {
	// Configure ADC
	// Power on adc
	LPC_SC -> PCONP |= 1 << 12;
	// Enable adc, set clk div to /4, enable AD0.5 and 0.4
	LPC_ADC -> ADCR |= (1 << 21) | (3 << 8) | (1 << 4) | (1 << 5);
	LPC_ADC -> ADCR |= (1 << 24); // Start mode start

	// Enable 1.31 y 1.30 x as AD0.5 AD0.4 pins
	LPC_PINCON -> PINSEL3 |= (3 << 28) | (3 << 30);

	// Start a burst enable (sampling start) timer Timer 0
	LPC_TIM0 -> TCR = 2; // Manual reset timer
	LPC_TIM0 -> MCR = 1 | (1 << 1); // Interrupt, reset on match
	LPC_TIM0 -> MR0 = 100 * MS; // 100 ms
	LPC_TIM0 -> TCR = 1; // Start timer

	// Enable ISRs and priorities
	NVIC_SetPriority(TIMER0_IRQn, 1);
	NVIC_EnableIRQ(TIMER0_IRQn);

	while (1) {
		printf("x: %d y: %d\n", x_adc, y_adc);
		for (int i=0; i<1000000; i++);
	}
}
