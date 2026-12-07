// COE 306 - Introduction to Embedded Systems (Term 261)
// Course Project - Controller (9 buttons with Timer3 debounce)
// Ahmed Shabana - s202432520
// Omar Almutairi - 202350730

#include "LPC17xx.h"
#include "buttons.h"
#include <stdio.h>

// Bit positions: 0=Z(p30), 1=UP(p29), 2=LEFT(p28), 3=RIGHT(p27),
//                4=DOWN(p26), 5=A(p25), 6=B(p24), 7=1/+(p23), 8=2/-(p22)
volatile unsigned int button_state = 0;
volatile unsigned int button_pressed = 0;
volatile unsigned int last_edge[9] = {0};

void EINT3_IRQHandler(void) {
	// Handles Port 0 and Port 2 button interrupts with 20ms debounce
	unsigned int now = LPC_TIM3 -> TC; // Current time from free-running Timer3
	unsigned int f0 = LPC_GPIOINT -> IO0IntStatF;
	unsigned int r0 = LPC_GPIOINT -> IO0IntStatR;
	unsigned int f2 = LPC_GPIOINT -> IO2IntStatF;
	unsigned int r2 = LPC_GPIOINT -> IO2IntStatR;

	LPC_GPIOINT -> IO0IntClr = (1<<4) | (1<<5) | (1<<10) | (1<<11); // Clear Port 0 flags
	LPC_GPIOINT -> IO2IntClr = (1<<0) | (1<<1) | (1<<2) | (1<<3) | (1<<4); // Clear Port 2 flags

	// Port 0 pins: p30 (P0.4), p29 (P0.5), p28 (P0.10), p27 (P0.11)
	int p0_pins[4] = {4, 5, 10, 11};
	for (int i = 0; i < 4; i++) {
		unsigned int mask = (1u << p0_pins[i]);
		if ((f0 | r0) & mask) {
			if (now - last_edge[i] > 500000) { // 20ms at 25MHz
				if (f0 & mask) {
					button_state |= (1u << i);
					button_pressed |= (1u << i);
				} else if (r0 & mask) {
					button_state &= ~(1u << i);
				}
			}
			last_edge[i] = now;
		}
	}

	// Port 2 pins: p26 (P2.0), p25 (P2.1), p24 (P2.2), p23 (P2.3), p22 (P2.4)
	for (int i = 0; i < 5; i++) {
		unsigned int mask = (1u << i);
		int idx = i + 4;
		if ((f2 | r2) & mask) {
			if (now - last_edge[idx] > 500000) { // 20ms at 25MHz
				if (f2 & mask) {
					button_state |= (1u << idx);
					button_pressed |= (1u << idx);
				} else if (r2 & mask) {
					button_state &= ~(1u << idx);
				}
			}
			last_edge[idx] = now;
		}
	}
}

void buttons_config(void) {
	// Configures p30..p22 as GPIO inputs with pull-ups and both-edge interrupts
	// Port 0: P0.4 (p30), P0.5 (p29), P0.10 (p28), P0.11 (p27)
	LPC_PINCON -> PINSEL0 &= ~((3<<8) | (3<<10) | (3<<20) | (3<<22)); // GPIO mode
	LPC_PINCON -> PINMODE0 &= ~((3<<8) | (3<<10) | (3<<20) | (3<<22)); // Internal pull-up
	LPC_GPIO0 -> FIODIR &= ~((1<<4) | (1<<5) | (1<<10) | (1<<11)); // Inputs
	LPC_GPIOINT -> IO0IntEnF |= (1<<4) | (1<<5) | (1<<10) | (1<<11); // Falling edge IRQ
	LPC_GPIOINT -> IO0IntEnR |= (1<<4) | (1<<5) | (1<<10) | (1<<11); // Rising edge IRQ

	// Port 2: P2.0 (p26) through P2.4 (p22) — leaves P2.5 (buzzer) untouched
	LPC_PINCON -> PINSEL4 &= ~0x3FF; // GPIO mode on P2.0..P2.4
	LPC_PINCON -> PINMODE4 &= ~0x3FF; // Internal pull-up on P2.0..P2.4
	LPC_GPIO2 -> FIODIR &= ~((1<<0) | (1<<1) | (1<<2) | (1<<3) | (1<<4)); // Inputs
	LPC_GPIOINT -> IO2IntEnF |= (1<<0) | (1<<1) | (1<<2) | (1<<3) | (1<<4); // Falling edge IRQ
	LPC_GPIOINT -> IO2IntEnR |= (1<<0) | (1<<1) | (1<<2) | (1<<3) | (1<<4); // Rising edge IRQ

	// Timer3 free-running for debounce
	LPC_SC -> PCONP |= (1<<23); // Power on Timer3
	LPC_TIM3 -> TCR = 2; // Manual reset timer
	LPC_TIM3 -> TCR = 1; // Start free-running timer

	NVIC_SetPriority(EINT3_IRQn, 3);
	NVIC_EnableIRQ(EINT3_IRQn);
}

int buttons_main(void) {
	// Standalone test: prints the name of each button when pressed
	const char *names[9] = {
		"Z (Joystick SW)", "D-UP", "D-LEFT", "D-RIGHT",
		"D-DOWN", "A", "B", "1 (+)", "2 (-)"
	};

	buttons_config();
	printf("Button test ready - press any button\n");

	while (1) {
		if (button_pressed) {
			unsigned int pressed = button_pressed;
			button_pressed = 0; // Clear handled flags

			for (int i = 0; i < 9; i++) {
				if (pressed & (1u << i)) {
					printf("Pressed: %s\n", names[i]);
				}
			}
		}
	}
	return 0;
}