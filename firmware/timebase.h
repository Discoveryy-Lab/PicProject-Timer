#ifndef PICTIMER_TIMEBASE_H
#define PICTIMER_TIMEBASE_H

#include <stdint.h>

extern volatile uint8_t buzzer_enabled;
void timebase_init(void);
uint16_t clock_ms(void);

#endif
