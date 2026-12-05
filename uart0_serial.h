#ifndef UART0_SERIAL_INCLUDED
#define UART0_SERIAL_INCLUDED

void uart_config();

void print_serial_char(char character);

void print_serial(char string[]);

int uart0_serial_main();
#endif
