#ifndef BUTTONS_INCLUDED
#define BUTTONS_INCLUDED

extern volatile unsigned int button_state; // Bitmask of currently held buttons (bits 0..8)
extern volatile unsigned int button_pressed; // Bitmask of newly pressed buttons (cleared in main)

void EINT3_IRQHandler(void);

void buttons_config(void);

int buttons_main(void);

#endif
