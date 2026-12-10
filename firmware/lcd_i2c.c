#include "config.h"
#include "lcd_i2c.h"

static uint8_t online;

/* Single-master MSSP I2C, 100 kHz. Every wait is bounded so bad wiring
   cannot leave the main loop permanently blocked. No external library. */
static uint8_t i2c_wait_idle(void) {
    uint16_t attempts = 1000;

    while ((SSPCON2 & 0x1F) || (SSPSTAT & 0x04)) {
        if (!attempts--) return 0;
        __delay_us(2);
    }
    return 1;
}

static void i2c_init(void) {
    TRISCbits.TRISC3 = 1;
    TRISCbits.TRISC4 = 1;
    SSPCON = 0;
    SSPCON2 = 0;
    SSPSTAT = 0x80;            /* Standard-speed slew rate setting. */
    SSPADD = (_XTAL_FREQ / (4UL * 100000UL)) - 1;
    PIR1bits.SSPIF = 0;
    SSPCON = 0x28;            /* MSSP enabled, I2C master mode. */
}

static uint8_t i2c_start(void) {
    if (!i2c_wait_idle()) return 0;
    if ((PORTC & 0x18) != 0x18) return 0;  /* SCL and SDA must be released. */
    SSPCON2bits.SEN = 1;
    return i2c_wait_idle();
}

static uint8_t i2c_write(uint8_t value) {
    uint16_t attempts = 1000;

    if (!i2c_wait_idle()) return 0;
    SSPCONbits.WCOL = 0;
    PIR1bits.SSPIF = 0;
    SSPBUF = value;
    if (SSPCONbits.WCOL) return 0;
    while (!PIR1bits.SSPIF) {
        if (!attempts--) return 0;
        __delay_us(2);
    }
    return !SSPCON2bits.ACKSTAT;
}

static uint8_t i2c_stop(void) {
    if (!i2c_wait_idle()) return 0;
    SSPCON2bits.PEN = 1;
    return i2c_wait_idle();
}

static void expander_write(uint8_t value) {
    uint8_t failed;

    if (!online) return;
    failed = !i2c_start();
    if (!failed) {
        failed = !i2c_write((uint8_t)(LCD_ADDRESS << 1));
        if (!failed) failed = !i2c_write(value | LCD_BACKLIGHT);
        if (!i2c_stop()) failed = 1;
    }
    if (failed) {
        online = 0;           /* Stay offline until the next lcd_init() retry. */
        SSPCONbits.SSPEN = 0; /* Release the peripheral's bus drivers. */
    }
}

static void write_nibble(uint8_t nibble, uint8_t rs) {
    uint8_t value;

    value = 0;
    if (nibble & 1) value |= LCD_D4_MASK;
    if (nibble & 2) value |= LCD_D5_MASK;
    if (nibble & 4) value |= LCD_D6_MASK;
    if (nibble & 8) value |= LCD_D7_MASK;
    if (rs) value |= LCD_RS_MASK;

    expander_write(value);
    expander_write(value | LCD_ENABLE_MASK);
    __delay_us(2);
    expander_write(value);
}

static void write_byte(uint8_t value, uint8_t rs) {
    write_nibble(value >> 4, rs);
    write_nibble(value & 0x0F, rs);
    __delay_us(50);
}

void lcd_command(uint8_t value) {
    write_byte(value, 0);
    if (value == 1 || value == 2) __delay_ms(2);
}

void lcd_init(void) {
    online = 1;
    i2c_init();
    __delay_ms(50);
    /* HD44780 power-on sequence, before 4-bit operation is established. */
    write_nibble(3, 0);
    __delay_ms(5);
    write_nibble(3, 0);
    __delay_us(150);
    write_nibble(3, 0);
    __delay_us(150);
    write_nibble(2, 0);
    __delay_us(150);
    lcd_command(0x28);         /* Four-bit interface, two lines. */
    lcd_command(0x08);         /* Display off during setup. */
    lcd_command(0x01);         /* Clear once; later redraws do not clear. */
    lcd_command(0x06);         /* Increment cursor; no display shift. */
    lcd_command(0x0C);         /* Display on; cursor initially hidden. */
}

uint8_t lcd_ready(void) {
    return online;
}

void lcd_position(uint8_t row, uint8_t column) {
    uint8_t address;

    address = column;
    if (row) address += 0x40;
    lcd_command(0x80 | address);
}

void lcd_text(const char *text) {
    while (*text) write_byte(*text++, 1);
}
