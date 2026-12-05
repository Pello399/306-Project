#include "uart0_serial.h"
#include "LPC17xx.h"


void uart_config() {
//	LPC_SC -> PCONP
	LPC_PINCON -> PINSEL0 = (1 << 4) | (1 << 6);

	LPC_UART0 -> LCR |= 1 << 7;  // Open access to baud rate registers
	LPC_UART0 -> DLL = 12;  // Divide pclk by 12
	LPC_UART0 -> DLM = 0; //
	LPC_UART0 -> LCR |= 1 << 7;  // Close access to baud rate registers
	LPC_UART0 -> FDR = (8<<4) | 1; // MulVal = 8, DivAddVal = 1: 25MHz / (16 * 12 * 1.125) = 115740 (about 115200

	LPC_UART0 -> FCR = 1 | (3 << 1);  // Enable and reset FIFO
	LPC_UART0 -> LCR = 3; // 8 bit characters
}

void print_serial_char(char character) {
	LPC_UART0 -> THR = character;
}

void print_serial(char string[]) {
	char *c = string;
	while (*c != '\0') {
		print_serial_char(*c);
		c++;
		while (!(LPC_UART0 -> LSR >> 5 & 1));
	}
}


int uart0_serial_main() {
	uart_config();
	while (1) {
		print_serial("Test serial.py\n");
		for (int i=0; i<5000000; i++);
	}
}
