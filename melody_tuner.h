#ifndef MELODY_TUNER_INCLUDED
#define MELODY_TUNER_INCLUDED

#define MAX_MELODY_SIZE 64
#define TICKS_PER_MS 25000
#define PWMCHANNEL 1

typedef struct {
	int duration;
	int frequency;
	float duty_cycle;
} Note;

extern Note note_schedule[MAX_MELODY_SIZE];
extern volatile int note_schedule_idx;

void TIMER1_IRQHandler(void);

void play_note(Note note);

void play_tune(Note tune[], int length);

void stop_tune(void);

int melody_tuner_main(void);
#endif
