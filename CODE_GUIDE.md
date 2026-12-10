# PicTimer code guide

Read `firmware/main.c` first. It contains the application's behaviour; the other C files handle hardware details.

At boot, `main()` initializes the board and timer interrupt, then calls `startup_signal()`. It pulses the LED and buzzer together three times, with approximately 150 ms on/off intervals, before initializing the LCD and opening the editor. The short startup delay is intentional; the countdown has not started and interrupts keep driving the buzzer. Power-up and other resets both run this sequence.

## 1. The three states

```mermaid
stateDiagram-v2
    [*] --> EDITING: Power on
    EDITING --> RUNNING: Next beyond final digit and time above zero
    RUNNING --> EDITING: Any new key press / pause only
    RUNNING --> DONE: Remaining time reaches zero
    DONE --> EDITING: Any new key press / silence and reset
```

`state` is one of three named constants. `handle_key()` first checks whether a key should pause or acknowledge the alarm. Both branches return immediately. Only keys received while already editing reach the digit-entry code.

That early return is the important protection in your example: a running timer receives `5`, changes to `EDITING`, then exits the function. It never continues into `digits[selected_digit] = value` during the same press.

## 2. Data and the editor

| Variable | Meaning |
| --- | --- |
| `digits[6]` | Hour tens, hour units, minute tens, minute units, second tens, second units |
| `selected_digit` | Position `0` through `5`, excluding the colons |
| `remaining_seconds` | Countdown duration as a 32-bit unsigned number |
| `running_ms` | Milliseconds accumulated toward the next decrement |
| `paused`, `zero_warning`, `redraw` | Small flags selecting the heading or requesting a screen update |

For `01:23:45`, the digit array is `{0, 1, 2, 3, 4, 5}`. `digits_to_seconds()` calculates:

```text
hours × 3600 + minutes × 60 + seconds
1 × 3600 + 23 × 60 + 45 = 5025 seconds
```

Using total seconds removes the need for separate minute/hour borrowing code. Subtracting one from 3600 gives 3599; `seconds_to_digits()` naturally displays `00:59:59`.

`uint32_t` gives an explicit 32-bit duration and is needed because `99:59:59` is 359999 seconds. Multiplications use `UL` constants so hour calculations use 32-bit arithmetic.

`handle_key()` processes numbers, `*` and `#` explicitly. A number replaces only the selected position. Indices `2` and `4` reject numbers greater than `5`. `start_timer()` rejects zero and resets `running_ms` whenever a valid timer starts or resumes.

`reset_editor()` clears the six digits and alarm outputs. It is used at startup and when acknowledging `DONE`.

## 3. Timekeeping and the main loop

The project frequency is 8 MHz. Timer2 uses the instruction clock (`Fosc / 4`), a 1:4 prescaler, `PR2 = 124` and a 1:1 postscaler:

```text
instruction tick = 4 / 8 MHz = 0.5 microseconds
Timer2 period    = (124 + 1) × 0.5 × 4 = 250 microseconds
four interrupts = 1 millisecond
```

`timer_interrupt()`, declared with XC8's `__interrupt()`, clears the Timer2 flag, updates the buzzer pin and advances the millisecond counter every fourth interrupt. For a passive piezo it toggles RC2 every 250 microseconds, giving a 2 kHz square wave. For an active buzzer it applies a steady high or low level. Neither mode changes the millisecond calculation.

`clock_ms()` briefly disables interrupts to copy the 16-bit counter safely, then restores the previous interrupt-enable state. This prevents reading one byte before an interrupt and the other byte afterward. The counter and buzzer flag are `volatile` because the ISR and main code share them.

The main loop has five bounded stages:

1. Read the current millisecond count and update the countdown from elapsed time.
2. Poll for one debounced keypad event.
3. Apply that key to the current state.
4. Update the alarm pulse and refresh the display if needed.
5. Stop normal operation if the LCD driver reports a communication error.

`countdown_update()` adds elapsed milliseconds only while `RUNNING`. Each accumulated 1000 ms subtracts one second. Its `while` loop catches up if a normal screen operation crosses a second boundary. It changes to `DONE` at zero and immediately requests the first alarm pulse.

The elapsed calculation uses unsigned subtraction:

```c
elapsed = (uint16_t)(now - previous);
```

When the 16-bit counter wraps, the same expression still gives the elapsed interval, provided less than one full counter period passes between reads. For example, going from 65530 to 4 gives 10 ms. There is no assumption that `now` is always numerically greater than `previous`.

After a key starts the timer, `previous` is refreshed so time spent before that start press is excluded. The remaining displayed second gets a full second after resume; pause/resume does not preserve fractional milliseconds.

## 4. Keypad scanning and one event per press

`scan_keys()` activates one row at a time by making it a low output. Other rows remain inputs. It reads the four pulled-up column pins: a pressed key pulls one low. The 16-entry array maps a standard 4×4 layout: `1 2 3 A`, `4 5 6 B`, `7 8 9 C`, `* 0 # D`. The entire keypad uses PORTB: rows R1–R4 connect to RB0–RB3 (pins 33–36), and columns C1–C4 connect to RB4–RB7 (pins 37–40). All controls use this keypad, with no separate pushbuttons. A–D do not change the editor, but still pause a running timer or acknowledge DONE. Low-voltage programming stays disabled to free RB3 from its PGM function.

`keypad_get_key()` runs a scan approximately every 5 ms. A new candidate must remain unchanged for at least 25 ms before it becomes the stable value. `armed` becomes true only after a stable all-keys-released condition.

On a valid press, the function returns the key once and clears `armed`. Further scans while held return no event. A stable release re-arms it. A multi-key result disarms input until release. The same mechanism prevents a held pause key or acknowledgment key from typing into the editor.

`scan_keys()` leaves the PORTB output latches low and changes `TRISB` to drive one row at a time. `WPUB = 0xF0` enables only the upper four column pull-ups, and the input is inverted and shifted right four bits to form the column mask. After each scan all eight pins return to inputs. `led_set()` controls RD4 on PORTD independently; RD0–RD3 are unused. Disconnect the keypad during ICSP detection/programming/verification because RB6/RB7 are shared with PICkit.

## 5. Screen and alarm

`display_update()` runs only when `redraw` is set. It writes both lines at fixed widths so old characters are overwritten. It does not clear the LCD every loop, which reduces flicker. The editor restores the blinking cursor after writing the time.

LCD columns are zero-based. Time starts at column 4; the expression `4 + i + i / 2` places digit indices at columns `4, 5, 7, 8, 10, 11`, leaving columns `6` and `9` for the colons.

`alarm_update()` uses elapsed time to switch the LED and buzzer gate every 250 ms. It never waits in a delay loop, so keypad scanning continues throughout the alarm.

`lcd_i2c.c` sends each LCD byte as two four-bit nibbles through the PCF8574. It pulses Enable for each nibble and uses short hardware delays where required. The address in `config.h` is seven-bit; the driver shifts it left once for the I²C write address. An address NACK or reported start error marks the LCD offline. `lcd_fault()` silences the alarm, pauses a running timer, flashes the LED quickly and retries LCD initialization about once per second. It scans keys for chirp feedback without editing during the fault. The driver uses the PIC's MSSP registers directly. `i2c_wait_idle()` and `i2c_write()` have bounded polling loops, so a stuck bus or incomplete transfer reports an error rather than blocking indefinitely. On error it disables MSSP to release the bus, then the application retries initialization; this does not implement clock-pulse bus clearing.

## 6. What to change, and where

| Change | Location |
| --- | --- |
| Active or passive buzzer | `BUZZER_PASSIVE` in `config.h` |
| LCD I²C address or backpack pin mapping | LCD settings in `config.h` |
| Debounce interval or alarm pulse length | Timing constants in `config.h` |
| Key layout or row/column pins | `keypad.c`, plus the wiring table |
| User behaviour or screen messages | `main.c` |

The internal oscillator is selected by configuration pragmas in `main.c`. Changing its frequency requires coordinated changes to `OSCCON`, `_XTAL_FREQ` and Timer2 values. Changing one alone will produce incorrect timing. Do not add LCD writes or long delays inside the interrupt handler.

## 7. How the Linux uploader works

`upload.sh` builds one image when requested and reuses it. For hardware operations it finds the PICkit 2's current USB node from Linux sysfs and exposes only that node to Docker. It does not need a fixed bus number or a host installation of `pk2cmd`.

Before programming, the script runs auto-detection and requires the reported part to be PIC16F887. It mounts the supplied HEX read-only at `/work/firmware.hex` and invokes programming plus verification with external target power. A failed command stops the script. The `--verify` path compares memory without programming it; `--detect` stops after detection.

The compiler is deliberately separate: `build.sh` runs Linux XC8 in its own Docker image and creates the HEX plus configuration words; `upload.sh` uses the existing programmer image. `uint8_t`, `uint16_t` and `uint32_t` make data widths explicit across compilers. There is no external firmware library or IDE project to configure. An upload script cannot turn an uncompiled C file into runnable PIC firmware.

## 8. The Linux build and configuration

`build.sh` invokes `xc8-cc` with `-mcpu=16F887`, the bundled device-pack path and all four C files. `config.h` includes the device header `<xc.h>` and standard fixed-width integer types. `_XTAL_FREQ` tells XC8 how to generate `__delay_us()` and `__delay_ms()` calls; it does not set the oscillator by itself.

The `#pragma config` lines in `main.c` select the internal oscillator and other configuration words. `board_init()` then sets `OSCCON = 0x71` for 8 MHz. XC8's named bit fields, such as `INTCONbits.GIE` and `PIR1bits.TMR2IF`, access the same hardware used by the earlier implementation.

The LCD driver configures MSSP for 100 kHz with `SSPADD = 19`. It starts a transfer, writes the shifted address and data byte, checks ACK, then issues STOP. Both the bus-control wait and transmit-completion wait have finite retry counts. The short polling delays run with interrupts enabled, so the hardware timebase continues.

## Native Linux and K150

See [NATIVE_LINUX.md](NATIVE_LINUX.md) for direct XC8 compilation and the K150 ZIF workflow. `build-native.sh` compiles the same four C files with the same device pack settings. `programmer-k150/run.py` uses PicPro, requires a matching PIC16F887 ID before erase, and checks program/EEPROM plus configuration readback. It accepts `--port` and `--hex` for native paths. `key_click()` enables the ISR-driven buzzer for 30 ms after each debounced key event; startup still pulses RD4/pin 27 and the buzzer together three times.
