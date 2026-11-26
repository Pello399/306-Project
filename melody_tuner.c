#include "melody_tuner.h"
#include "LPC17xx.h"

int note_schedule_idx = -1;
Note note_schedule[MAX_MELODY_SIZE];
void TIMER1_IRQHandler(void) {
	// Only run if note schedule is ongoing
	if (note_schedule_idx != -1) {
		// Advance schedule
		note_schedule_idx++;
		if (note_schedule_idx >= MAX_MELODY_SIZE) {
			// Schedule end
			stop_tune();
		} else {
			// Play next note
			play_note(note_schedule[note_schedule_idx]);
		}
	}
}

void play_note(Note note) {
	// Setup PWM
	// Setup pin 2.5 as PWM output
	// 2.5 channel 1.6
	LPC_PINCON -> PINSEL4 |= (1<<10);

	// Enable PWM channel 1.6
	LPC_PWM1 -> PCR |= (1<<14);

	// Setup MR0 to match note frequency
	int period = 25e6 / note.frequency;
	LPC_PWM1 -> MR0 = period; // assuming 25MHZ PCLK

	// Setup MR6 to match note duty cycle
	LPC_PWM1 -> MR6 = (int) (period * note.duty_cycle);

	// Enable an interrupt and reset each period match
	LPC_PWM1 -> MCR |= 3;

	// Reset PWM
	LPC_PWM1 -> TCR = 2;

	// Start PWM
	LPC_PWM1 -> TCR = 1;

	// Setup one-off timer Timer1
	// Starts Timer1 to time out once after duration, then stop
	NVIC_DisableIRQ(TIMER1_IRQn); // Timer1 interrupt can not run while the timer is being set up
	LPC_TIM1 -> TCR = 2; // Manual reset timer
	LPC_TIM1 -> IR = 1; // Reset IR flag
	LPC_TIM1 -> MCR = 1 | (1 << 1) | (1 << 2); // Interrupt, reset and stop on match
	LPC_TIM1 -> MR0 = note.duration;
	NVIC_ClearPendingIRQ(TIMER1_IRQn);
	NVIC_EnableIRQ(TIMER1_IRQn);
	LPC_TIM1 -> TCR = 1; // Start timer
}

void play_tune(Note tune[], int length) {
	// Setup note schedule by copying elements into schedule starting from last
	note_schedule_idx = MAX_MELODY_SIZE;
	for (int i=length - 1; i >= 0 ; i--) {
		note_schedule_idx--;
		note_schedule[note_schedule_idx] = tune[i];
	}

	// Play first note
	play_note(tune[0]);
	note_schedule_idx++;
}


void stop_tune() {
	note_schedule_idx = -1;
}
