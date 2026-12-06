#include "melody_tuner.h"
#include "LPC17xx.h"
#include <stdio.h>

volatile int note_schedule_idx = -1;
Note note_schedule[MAX_MELODY_SIZE];

void TIMER1_IRQHandler(void) {
	// Advances to the next note when Timer1 finishes
	if (LPC_TIM1 -> IR & 1) {
		LPC_TIM1 -> IR = 1; // Reset IR flag
		if (note_schedule_idx != -1) {
			note_schedule_idx++;
			if (note_schedule_idx >= MAX_MELODY_SIZE) {
				stop_tune();
			} else {
				play_note(note_schedule[note_schedule_idx]);
			}
		}
	}
}

void play_note(Note note) {
	// Plays one note on PWM1.6 (P2.5) and starts Timer1 for its duration
	if (note.frequency <= 0 || note.duty_cycle <= 0) {
		LPC_PWM1 -> PCR &= ~(1<<14); // Mute: disable PWM1.6 output
		LPC_PWM1 -> TCR = 0; // Stop PWM
	} else {
		LPC_PINCON -> PINSEL4 = (LPC_PINCON -> PINSEL4 & ~(3<<10)) | (1<<10); // P2.5 = PWM1.6
		LPC_PWM1 -> PCR |= (1<<14); // Enable PWM channel 1.6 output
		LPC_PWM1 -> MCR = (1<<1); // Reset on MR0 only

		int period = 25000000 / note.frequency; // Assuming 25MHz PCLK
		LPC_PWM1 -> TCR = 2; // Reset PWM counter
		LPC_PWM1 -> MR0 = period; // Note frequency
		LPC_PWM1 -> MR6 = (int) (period * note.duty_cycle); // Note duty cycle
		LPC_PWM1 -> LER = (1<<0) | (1<<6); // Latch new MR0 and MR6 values
		LPC_PWM1 -> TCR = (1<<0) | (1<<3); // Enable counter and PWM mode
	}

	// Setup one-off timer Timer1 for note duration
	NVIC_DisableIRQ(TIMER1_IRQn); // Pause Timer1 IRQ during setup
	LPC_TIM1 -> TCR = 2; // Manual reset timer
	LPC_TIM1 -> IR = 1; // Reset IR flag
	LPC_TIM1 -> MCR = 1 | (1<<1) | (1<<2); // Interrupt, reset and stop on match
	LPC_TIM1 -> MR0 = note.duration; // Duration in ticks
	NVIC_ClearPendingIRQ(TIMER1_IRQn);
	NVIC_EnableIRQ(TIMER1_IRQn);
	LPC_TIM1 -> TCR = 1; // Start timer
}

void play_tune(Note tune[], int length) {
	// Loads a tune into the schedule and starts playing from the first note
	if (length <= 0) return;
	if (length > MAX_MELODY_SIZE) length = MAX_MELODY_SIZE;

	stop_tune(); // Stop any tune currently playing

	note_schedule_idx = MAX_MELODY_SIZE;
	for (int i = length - 1; i >= 0; i--) {
		note_schedule_idx--;
		note_schedule[note_schedule_idx] = tune[i];
	}

	play_note(tune[0]); // Play first note (ISR advances from here)
}

void stop_tune(void) {
	// Stops playback and silences the buzzer
	note_schedule_idx = -1;
	LPC_PWM1 -> PCR &= ~(1<<14); // Mute: disable PWM1.6 output
	LPC_PWM1 -> TCR = 0; // Stop PWM
	LPC_TIM1 -> TCR = 0; // Stop Timer1
}

int melody_tuner_main(void) {
	// Tests playing notes, a silent rest, and clean stop on PWM1.6 (p21)

	//	// Create a melody
	Note melody[5] = {
			{.frequency=2093, .duration=TICKS_PER_MS*1000, .duty_cycle=0.5},
			{.frequency=164, .duration=TICKS_PER_MS*2000, .duty_cycle=0.5},
			{.frequency=2093, .duration=TICKS_PER_MS*1000, .duty_cycle=0.5},
			{.frequency=164, .duration=TICKS_PER_MS*2000, .duty_cycle=0.5},
			{.frequency=2093, .duration=TICKS_PER_MS*1000, .duty_cycle=0.5},
			{.frequency=164, .duration=TICKS_PER_MS*2000, .duty_cycle=0.5},};

	play_tune(melody, 5);

	Note test_tune[5] = {
		{250 * TICKS_PER_MS, 523, 0.5},  // C5
		{250 * TICKS_PER_MS, 659, 0.5},  // E5
		{200 * TICKS_PER_MS, 0,   0.0},  // Rest (silence)
		{250 * TICKS_PER_MS, 784, 0.5},  // G5
		{500 * TICKS_PER_MS, 1047, 0.5}  // C6
	};

	printf("Starting melody test\n");
	play_tune(test_tune, 5);

	while (note_schedule_idx != -1) {} // Wait until tune finishes
	printf("Melody finished\n");

	while (1) {}
	return 0;
}
