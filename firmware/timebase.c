#include "config.h"
#include "timebase.h"

static volatile uint16_t milliseconds;
static uint8_t quarter_ticks;
volatile uint8_t buzzer_enabled;

/* Timer2 repeats every 250 us at 8 MHz. No LCD or keypad work in the ISR. */
void __interrupt() timer_interrupt(void) {
    if (PIE1bits.TMR2IE && PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;

#if BUZZER_PASSIVE
        /* Toggle every 250 us: 500 us period, giving a 2 kHz tone. */
        if (buzzer_enabled) PORTCbits.RC2 = !PORTCbits.RC2;
        else PORTCbits.RC2 = 0;
#else
        PORTCbits.RC2 = (buzzer_enabled != 0);
#endif

        quarter_ticks++;
        if (quarter_ticks == 4) {
            quarter_ticks = 0;
            milliseconds++;
        }
    }
}

void timebase_init(void) {
    milliseconds = 0;
    quarter_ticks = 0;
    buzzer_enabled = 0;
    T2CON = 0;                 /* Stop before configuring. */
    TMR2 = 0;
    PR2 = 124;
    /* (PR2 + 1) * (4 / 8 MHz) * prescaler 4 = 250 us; postscale 1. */
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    T2CON = 0x05;              /* Prescale 1:4, timer on, postscale 1:1. */
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

uint16_t clock_ms(void) {
    uint16_t result;
    uint8_t was_enabled;

    /* A 16-bit read needs protection on this 8-bit processor. */
    was_enabled = INTCONbits.GIE;
    INTCONbits.GIE = 0;
    result = milliseconds;
    INTCONbits.GIE = (was_enabled != 0);
    return result;
}
