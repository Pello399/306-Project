#include "LPC17xx.h"
#include "adc.h"
#include <stdio.h>


volatile int x_adc, y_adc;

int adc_x_samples[ADC_SAMPLES_BUFFER_SIZE];
int adc_y_samples[ADC_SAMPLES_BUFFER_SIZE];
int adc_x_sample_idx = 0;
int adc_y_sample_idx = 0;
int adc_x_first = 1;
int adc_y_first = 1;

void adc_handler() {

	// Extract data from enabled channels (0.4 0.5)
	int data_status, x, y;

	data_status = LPC_ADC -> ADDR4;
	if (data_status >> 31 & 1) {
		x = (data_status >> 4) & 0xFFF;
		// Process data moving average
		adc_x_sample_idx = (adc_x_sample_idx + 1 ) % ADC_SAMPLES_BUFFER_SIZE;
		adc_x_samples[adc_x_sample_idx] = x;

		// Fill buffer with all x for the first reading only
		if (adc_x_first) {
			adc_x_first = 0;
			for (int i=0; i<ADC_SAMPLES_BUFFER_SIZE; i++) {
				adc_x_samples[i] = x;
			}
			x_adc = x;
		} else {
			// Otherwise, calculate average
			int sum=0;
			for (int i=0; i<ADC_SAMPLES_BUFFER_SIZE; i++) {
				sum += adc_x_samples[i];
			}
			x_adc = sum / ADC_SAMPLES_BUFFER_SIZE;
		}
	}

	data_status = LPC_ADC -> ADDR5;
	if (data_status >> 31 & 1) {
		y = (data_status >> 4) & 0xFFF;
		// Process data moving average
		adc_y_sample_idx = (adc_y_sample_idx + 1 ) % ADC_SAMPLES_BUFFER_SIZE;
		adc_y_samples[adc_y_sample_idx] = y;

		// Fill buffer with all y for the first reading only
		if (adc_y_first) {
			adc_y_first = 0;
			for (int i=0; i<ADC_SAMPLES_BUFFER_SIZE; i++) {
				adc_y_samples[i] = y;
			}
			y_adc = y;
		} else {
			// Otherwise, calculate average
			int sum=0;
			for (int i=0; i<ADC_SAMPLES_BUFFER_SIZE; i++) {
				sum += adc_y_samples[i];
			}
			y_adc = sum / ADC_SAMPLES_BUFFER_SIZE;
		}
	}

	LPC_TIM0 -> TCR = 2; // Manual reset timer
	LPC_TIM0 -> TCR = 1; // Start timer
	int channel = (LPC_ADC -> ADGDR >> 24) & 0x7;
	LPC_ADC -> ADCR &= ~(1 << channel);
	// Switch channels
	channel = (channel==5) ? 4:5;
	LPC_ADC -> ADCR |= 1 << (channel);
	LPC_ADC -> ADCR |= (1 << 24); // Start mode start
}

void TIMER0_IRQHandler(void) {
	LPC_TIM0 -> IR = 1; // Reset IR flag
	adc_handler();
}

void adc_config() {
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
	LPC_TIM0 -> MR0 = 8 * MS; // 8 ms
	LPC_TIM0 -> TCR = 1; // Start timer

	// Enable ISRs and priorities
	NVIC_SetPriority(TIMER0_IRQn, 1);
	NVIC_EnableIRQ(TIMER0_IRQn);
}

int adc_main() {
	adc_config();

	while (1) {
		printf("x: %d y: %d\n", x_adc, y_adc);
		for (int i=0; i<1000000; i++);
	}
}
