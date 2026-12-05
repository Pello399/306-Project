#ifndef ADC_INCLUDED
#define ADC_INCLUDED

#define MS 25000

extern volatile int x_adc, y_adc;

void TIMER0_IRQHandler(void);

int adc_main(void);
#endif
