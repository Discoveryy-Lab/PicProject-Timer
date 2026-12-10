#include "config.h"
#include "keypad.h"

#define NO_KEY       0
#define MANY_KEYS    0xFF

static const char keys[16] = {'1', '2', '3', 'A',
                              '4', '5', '6', 'B',
                              '7', '8', '9', 'C',
                              '*', '0', '#', 'D'};
static uint8_t candidate;
static uint8_t stable;
static uint8_t armed;
static uint16_t candidate_since;
static uint16_t last_scan;

void led_set(uint8_t on) {
    /* RD4 is the LED output. The keypad uses PORTB exclusively. */
    if (on) PORTD = 0x10;
    else PORTD = 0;
}

void keypad_init(void) {
    PORTD = 0;
    TRISD = 0xEF;              /* RD4 LED output; all other PORTD pins inputs. */
    PORTB = 0;                /* Row output latches stay low. */
    TRISB = 0xFF;             /* All keypad pins initially high impedance. */
    WPUB = 0xF0;              /* RB4..RB7 column pull-ups; LVP is disabled. */
    OPTION_REGbits.nRBPU = 0;  /* Global PORTB pull-up enable (active low). */
    candidate = MANY_KEYS;
    stable = MANY_KEYS;
    armed = 0;                /* Require a stable release, including at boot. */
    candidate_since = 0;
    last_scan = 0;
}

static uint8_t scan_keys(void) {
    uint8_t row;
    uint8_t column;
    uint8_t columns;
    uint8_t count;
    uint8_t found;

    count = 0;
    found = NO_KEY;
    for (row = 0; row < 4; row++) {
        /* Inactive rows float, preventing output shorts with multiple keys. */
        TRISB = (uint8_t)(0xFF & ~(1U << row));
        __delay_us(10);
        columns = (uint8_t)((PORTB ^ 0xFFU) >> 4);
        for (column = 0; column < 4; column++) {
            if (columns & (1 << column)) {
                count++;
                found = keys[row * 4 + column];
            }
        }
    }
    TRISB = 0xFF;
    if (count > 1) return MANY_KEYS;
    return found;
}

char keypad_get_key(uint16_t now) {
    uint8_t raw;

    if ((uint16_t)(now - last_scan) < KEY_SCAN_MS) return NO_KEY;
    last_scan = now;
    raw = scan_keys();

    if (raw != candidate) {
        candidate = raw;
        candidate_since = now;
    }
    if ((uint16_t)(now - candidate_since) < KEY_DEBOUNCE_MS)
        return NO_KEY;
    if (stable == candidate) return NO_KEY;

    stable = candidate;
    if (stable == NO_KEY) armed = 1;
    else if (stable == MANY_KEYS) armed = 0;
    else if (armed) {
        armed = 0;
        return stable;
    }
    return NO_KEY;
}
