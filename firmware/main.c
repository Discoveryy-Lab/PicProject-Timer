/* PIC16F887 countdown timer -- MPLAB XC8.
   Configuration words below select the internal oscillator; no crystal needed. */
#include "config.h"
#include "timebase.h"
#include "keypad.h"
#include "lcd_i2c.h"

/* Included in the generated HEX; no IDE project configuration is required. */
#pragma config FOSC = INTRC_NOCLKOUT
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config MCLRE = ON
#pragma config CP = OFF
#pragma config CPD = OFF
#pragma config BOREN = ON
#pragma config IESO = OFF
#pragma config FCMEN = OFF
#pragma config LVP = OFF
#pragma config BOR4V = BOR40V
#pragma config WRT = OFF

#define EDITING  0
#define RUNNING  1
#define DONE     2

static uint8_t state;
static uint8_t digits[6];
static uint8_t selected_digit;
static uint8_t paused;
static uint8_t zero_warning;
static uint8_t redraw;
static uint8_t alarm_on;
static uint16_t alarm_changed;
static uint32_t remaining_seconds;
static uint32_t running_ms;

static void board_init(void) {
    INTCON = 0;
    PIE1 = 0;
    PIE2 = 0;
    OSCCON = 0x71;            /* Internal 8 MHz oscillator, SCS internal. */
    ANSEL = 0;
    ANSELH = 0;
    ADCON0 = 0;
    CM1CON0 = 0;
    CM2CON0 = 0;
    CCP1CON = 0;
    CCP2CON = 0;
    PORTC = 0;
    TRISC = 0xFB;             /* RC2 buzzer driver output; I2C pins inputs. */
    keypad_init();
}

static void outputs_set(uint8_t on) {
    led_set(on);
    buzzer_enabled = on;      /* ISR applies active level or passive tone. */
}

static void startup_signal(void) {
    uint8_t pulse;

    /* Timer interrupts stay enabled to drive either buzzer type. */
    for (pulse = 0; pulse < 3; pulse++) {
        outputs_set(1);
        __delay_ms(150);
        outputs_set(0);
        __delay_ms(150);
    }
}

static void key_click(void) {
    /* Brief audible feedback; no LED flash for ordinary key presses. */
    buzzer_enabled = 1;
    __delay_ms(30);
    buzzer_enabled = 0;
}

static void reset_editor(void) {
    uint8_t i;

    for (i = 0; i < 6; i++) digits[i] = 0;
    selected_digit = 0;
    remaining_seconds = 0;
    running_ms = 0;
    paused = 0;
    zero_warning = 0;
    state = EDITING;
    outputs_set(0);
    redraw = 1;
}

static uint32_t digits_to_seconds(void) {
    uint32_t hours;
    uint32_t minutes;
    uint32_t seconds;

    hours = digits[0] * 10 + digits[1];
    minutes = digits[2] * 10 + digits[3];
    seconds = digits[4] * 10 + digits[5];
    return hours * 3600UL + minutes * 60UL + seconds;
}

static void seconds_to_digits(void) {
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;

    hours = (uint8_t)(remaining_seconds / 3600UL);
    minutes = (uint8_t)((remaining_seconds / 60UL) % 60UL);
    seconds = (uint8_t)(remaining_seconds % 60UL);
    digits[0] = hours / 10;
    digits[1] = hours % 10;
    digits[2] = minutes / 10;
    digits[3] = minutes % 10;
    digits[4] = seconds / 10;
    digits[5] = seconds % 10;
}

static void start_timer(void) {
    remaining_seconds = digits_to_seconds();
    if (!remaining_seconds) {
        zero_warning = 1;
        redraw = 1;
        return;
    }
    running_ms = 0;           /* Start/resume with a full displayed second. */
    state = RUNNING;
    zero_warning = 0;
    redraw = 1;
}

static void handle_key(char key) {
    uint8_t value;

    if (!key) return;
    if (state == RUNNING) {
        seconds_to_digits();
        selected_digit = 0;
        paused = 1;
        state = EDITING;
        redraw = 1;
        return;              /* This press pauses ONLY; it cannot edit. */
    }
    if (state == DONE) {
        reset_editor();
        return;              /* This press acknowledges ONLY. */
    }

    if (key >= '0' && key <= '9') {
        value = key - '0';
        if ((selected_digit == 2 || selected_digit == 4) && value > 5)
            return;
        digits[selected_digit] = value;
        zero_warning = 0;
    }
    else if (key == '*') {
        if (selected_digit) selected_digit--;
    }
    else if (key == '#') {
        if (selected_digit == 5) start_timer();
        else selected_digit++;
    }
    else return;             /* A-D have no editing action. */
    redraw = 1;
}

static void countdown_update(uint16_t elapsed, uint16_t now) {
    if (state != RUNNING) return;
    running_ms += elapsed;
    while (running_ms >= 1000UL && remaining_seconds) {
        running_ms -= 1000UL;
        remaining_seconds--;
        redraw = 1;
    }
    if (!remaining_seconds) {
        state = DONE;
        alarm_on = 1;
        alarm_changed = now;
        outputs_set(1);
    }
}

static void alarm_update(uint16_t now) {
    uint16_t elapsed;
    uint16_t halves;

    if (state != DONE) return;
    elapsed = (uint16_t)(now - alarm_changed);
    halves = elapsed / ALARM_HALF_MS;
    if (halves) {
        alarm_changed += halves * ALARM_HALF_MS;
        if (halves & 1) alarm_on = !alarm_on;
        outputs_set(alarm_on);
    }
}

static void display_update(void) {
    char line[17];
    uint8_t i;
    uint8_t column;

    if (!redraw) return;
    redraw = 0;
    lcd_command(0x0C);         /* Hide cursor while rewriting fixed-width lines. */
    lcd_position(0, 0);
    if (state == DONE) {
        lcd_text("DONE            ");
        lcd_position(1, 0);
        lcd_text("Press any key   ");
        return;
    }
    if (state == RUNNING) {
        lcd_text("TIME LEFT       ");
        seconds_to_digits();
    }
    else if (zero_warning) lcd_text("SET TIME > ZERO ");
    else if (paused) lcd_text("EDIT HH:MM:SS   ");
    else lcd_text("SET HH:MM:SS    ");

    for (i = 0; i < 16; i++) line[i] = ' ';
    line[16] = 0;
    for (i = 0; i < 6; i++) {
        column = 4 + i + i / 2;
        line[column] = '0' + digits[i];
    }
    line[6] = ':';
    line[9] = ':';
    lcd_position(1, 0);
    lcd_text(line);

    if (state == EDITING) {
        column = 4 + selected_digit + selected_digit / 2;
        lcd_position(1, column);
        lcd_command(0x0F);     /* Cursor and blink identify the selected digit. */
    }
}

static void lcd_fault(void) {
    uint16_t now;
    uint16_t blink_changed;
    uint16_t retry_started;
    uint8_t fault_led;

    /* The last LCD text may remain visible after a communication error.
       Pause a running timer; retry the display without disabling the keypad. */
    if (state == RUNNING) {
        seconds_to_digits();
        state = EDITING;
        paused = 1;
        selected_digit = 0;
    }
    outputs_set(0);
    fault_led = 0;
    blink_changed = clock_ms();
    retry_started = blink_changed;
    while (!lcd_ready()) {
        now = clock_ms();
        if ((uint16_t)(now - blink_changed) >= 100) {
            blink_changed = now;
            fault_led = !fault_led;
            led_set(fault_led);
        }
        if (keypad_get_key(now)) key_click();
        if ((uint16_t)(now - retry_started) >= 1000) {
            retry_started = now;
            lcd_init();
        }
    }
    outputs_set(0);
    redraw = 1;
}

void main(void) {
    uint16_t now;
    uint16_t previous;
    uint16_t elapsed;
    uint16_t before_key;
    char key;

    board_init();
    timebase_init();
    startup_signal();
    lcd_init();
    if (!lcd_ready()) lcd_fault();
    reset_editor();
    display_update();
    previous = clock_ms();

    while (1) {
        now = clock_ms();
        elapsed = (uint16_t)(now - previous);
        previous = now;
        countdown_update(elapsed, now);

        key = keypad_get_key(now);
        before_key = state;
        handle_key(key);
        if (key) key_click();
        if (before_key == EDITING && state == RUNNING)
            previous = clock_ms();  /* Exclude time before the start press. */

        alarm_update(now);
        display_update();
        if (!lcd_ready()) lcd_fault();
    }
}
