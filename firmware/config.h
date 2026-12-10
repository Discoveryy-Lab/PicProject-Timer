#ifndef PICTIMER_CONFIG_H
#define PICTIMER_CONFIG_H

#include <xc.h>
#include <stdint.h>

/* PIC16F887 internal 8 MHz oscillator. XC8 uses this for delay calculations. */
#define _XTAL_FREQ        8000000UL
#define LCD_ADDRESS       0x27   /* 7-bit address; common alternative: 0x3F. */
#define LCD_RS_MASK       0x01
#define LCD_ENABLE_MASK   0x04
#define LCD_BACKLIGHT     0x08
#define LCD_D4_MASK       0x10
#define LCD_D5_MASK       0x20
#define LCD_D6_MASK       0x40
#define LCD_D7_MASK       0x80
/* RW is held low. These masks describe the common PCF8574 backpack. */

#define BUZZER_PASSIVE    0      /* 0: active DC buzzer; 1: passive piezo. */
#define KEY_SCAN_MS       5
#define KEY_DEBOUNCE_MS   25
#define ALARM_HALF_MS     250

#endif
