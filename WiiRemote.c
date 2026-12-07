#include "LPC17xx.h"
#include "buttons.h"
#include "melody_tuner.h"
#include "uart0_serial.h"
#include "accelerometer.h"
#include "adc.h"
#include "imu.h"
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
//	imu_main();
//	buttons_main();
//	adc_main();
//	melody_test();
	// SETUP
	uart_config();
	adc_config();
	imu_config();
	buttons_config();

	// SEND
	while (1) {
		char buf[64];
		int offset = 0;

		// ADC TODO flag
		offset = sprintf(buf, "D%d %d\n", x_adc, y_adc);
		print_serial(buf);

		// Buttons
		char bits[9];
		for (int i = 8; i >= 0; i--) {
			bits[i] = ((button_state >> i) & 1) ? '1': '0';
		}
//		offset += sprintf(buf + offset, ",B%s", bits);
		sprintf(buf, "B%s\n", bits);
		print_serial(buf);
		if (button_pressed) {
			button_pressed = 0; // Clear handled flag

		}
		if (imu_done) {
			sprintf(buf, "A%d %d %d,G%d %d %d\n", ax, ay, az, gx, gy, gz);
			print_serial(buf);
//			printf(buf);
//			offset += sprintf(buf + offset, ",A%d %d %d,G%d %d %d", ax, ay, az, gx, gy, gz);
			imu_done = 0;
		}

		// Send data
//		offset += sprintf(buf + offset, "\n");
//		print_serial(buf);
	}
	return 0;
}



