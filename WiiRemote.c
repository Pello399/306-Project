#include "LPC17xx.h"
#include "melody_tuner.h"
#include "uart0_serial.h"
#include "accelerometer.h"
#include <stdio.h>

Note pause[1] = {
	{700 * TICKS_PER_MS, 0, 0.0} // 700ms gap between melodies
};

Note wii_boot[7] = {
	{140 * TICKS_PER_MS, 330, 0.15}, // E4
	{20  * TICKS_PER_MS, 0,   0.0},
	{140 * TICKS_PER_MS, 415, 0.15}, // G#4
	{20  * TICKS_PER_MS, 0,   0.0},
	{140 * TICKS_PER_MS, 494, 0.15}, // B4
	{20  * TICKS_PER_MS, 0,   0.0},
	{400 * TICKS_PER_MS, 659, 0.15}  // E5
};

Note mario_coin[2] = {
	{110 * TICKS_PER_MS, 494, 0.15}, // B4
	{450 * TICKS_PER_MS, 659, 0.15}  // E5
};

Note mario_1up[11] = {
	{130 * TICKS_PER_MS, 330, 0.15}, // E4
	{20  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 392, 0.15}, // G4
	{20  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 659, 0.15}, // E5
	{20  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 523, 0.15}, // C5
	{20  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 587, 0.15}, // D5
	{20  * TICKS_PER_MS, 0,   0.0},
	{280 * TICKS_PER_MS, 784, 0.15}  // G5
};

Note mario_intro[13] = {
	{130 * TICKS_PER_MS, 330, 0.15}, // E4
	{30  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 330, 0.15}, // E4
	{190 * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 330, 0.15}, // E4
	{190 * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 262, 0.15}, // C4
	{30  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 330, 0.15}, // E4
	{190 * TICKS_PER_MS, 0,   0.0},
	{250 * TICKS_PER_MS, 392, 0.15}, // G4
	{390 * TICKS_PER_MS, 0,   0.0},
	{250 * TICKS_PER_MS, 196, 0.15}  // G3
};

Note mii_channel[35] = {
	{160 * TICKS_PER_MS, 370, 0.15}, // F#4
	{280 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 440, 0.15}, // A4
	{60  * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 554, 0.15}, // C#5
	{280 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 440, 0.15}, // A4
	{280 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 370, 0.15}, // F#4
	{60  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 294, 0.15}, // D4
	{90  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 294, 0.15}, // D4
	{90  * TICKS_PER_MS, 0,   0.0},
	{130 * TICKS_PER_MS, 294, 0.15}, // D4
	{530 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 277, 0.15}, // C#4
	{60  * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 294, 0.15}, // D4
	{60  * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 370, 0.15}, // F#4
	{60  * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 440, 0.15}, // A4
	{60  * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 554, 0.15}, // C#5
	{280 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 440, 0.15}, // A4
	{280 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 370, 0.15}, // F#4
	{60  * TICKS_PER_MS, 0,   0.0},
	{380 * TICKS_PER_MS, 659, 0.15}, // E5
	{280 * TICKS_PER_MS, 0,   0.0},
	{160 * TICKS_PER_MS, 622, 0.15}, // D#5
	{60  * TICKS_PER_MS, 0,   0.0},
	{380 * TICKS_PER_MS, 587, 0.15}  // D5
};

int melody_test(void) {
	// Plays all 5 melodies in order with a short pause between each
	printf("Playing: wii_boot\n");
	play_tune(wii_boot, 7);
	while (note_schedule_idx != -1) {}

	play_tune(pause, 1);
	while (note_schedule_idx != -1) {}

	printf("Playing: mario_coin\n");
	play_tune(mario_coin, 2);
	while (note_schedule_idx != -1) {}

	play_tune(pause, 1);
	while (note_schedule_idx != -1) {}

	printf("Playing: mario_1up\n");
	play_tune(mario_1up, 11);
	while (note_schedule_idx != -1) {}

	play_tune(pause, 1);
	while (note_schedule_idx != -1) {}

	printf("Playing: mario_intro\n");
	play_tune(mario_intro, 13);
	while (note_schedule_idx != -1) {}

	play_tune(pause, 1);
	while (note_schedule_idx != -1) {}

	printf("Playing: mii_channel\n");
	play_tune(mii_channel, 35);
	while (note_schedule_idx != -1) {}

	printf("All melodies finished\n");
	stop_tune();
	return 0;
}

int main() {
//	melody_test();
	// SETUP
	uart_config();
	accel_config();

	// SEND
	while (1) {
		if (accel_done) {
			char buf[64];
			sprintf(buf, "%d %d %d\n", x, y, z);
			print_serial(buf);
			accel_done = 0;
		}
	}
	return 0;
}



