#include "LPC17xx.h"
#include "melody_tuner.h"
#include "uart0_serial.h"
#include <stdio.h>



//int main() {
//	// Create a melody
//	Note melody[5] = {
//			{.frequency=2093, .duration=TICKS_PER_MS*1000, .duty_cycle=0.5},
//			{.frequency=164, .duration=TICKS_PER_MS*2000, .duty_cycle=0.5},
//			{.frequency=2093, .duration=TICKS_PER_MS*1000, .duty_cycle=0.5},
//			{.frequency=164, .duration=TICKS_PER_MS*2000, .duty_cycle=0.5},
//			{.frequency=2093, .duration=TICKS_PER_MS*1000, .duty_cycle=0.5},
//			{.frequency=164, .duration=TICKS_PER_MS*2000, .duty_cycle=0.5},};
//
//	play_tune(melody, 5);
//	while (1){}
//}


int main() {
	melody_tuner_main();
}


