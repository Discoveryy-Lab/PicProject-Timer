#ifndef PICTIMER_KEYPAD_H
#define PICTIMER_KEYPAD_H

#include <stdint.h>

void keypad_init(void);
void led_set(uint8_t on);
char keypad_get_key(uint16_t now);

#endif
