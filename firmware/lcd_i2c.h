#ifndef PICTIMER_LCD_I2C_H
#define PICTIMER_LCD_I2C_H

#include <stdint.h>

void lcd_init(void);
uint8_t lcd_ready(void);
void lcd_command(uint8_t value);
void lcd_position(uint8_t row, uint8_t column);
void lcd_text(const char *text);

#endif
