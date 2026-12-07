#ifndef ADC_INCLUDED
#define ADC_INCLUDED

#define MS 25000
#define ADC_SAMPLES_BUFFER_SIZE 15

extern volatile int x_adc, y_adc;

void adc_handler();

void TIMER0_IRQHandler(void);
void adc_config();
int adc_main(void);
#endif
