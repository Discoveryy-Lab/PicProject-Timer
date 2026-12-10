# Local validation record

## Successful native K150 programming

On 10 December 2026, after reconnection, the K150 identified the PIC16F887 as **0x2082** using model code **3**, protocol **P18A**. The Linux `pl2303` driver was loaded. The adapter programmed `build/PicTimer.hex` through `/dev/serial/by-id/usb-Prolific_Technology_Inc._USB-Serial_Controller-if00-port0`, verified ROM and EEPROM, and successfully compared configuration readback: **CONFIG1 0x23E4, CONFIG2 0x3FFF**. It exited successfully with `SUCCESS: program memory, EEPROM and configuration words verified.` Earlier invalid chip-ID readings were resolved on the later connection; their exact cause was not established. Actual LED, buzzer, keypad and LCD operation in the timer circuit remains unverified.

## Latest change: key feedback, LCD retries and native instructions

The latest firmware build completed with XC8 4.00: **2176 / 8192 program words, 92 / 368 RAM bytes**, no compiler warnings in the captured build log. It adds 30 ms key chirps, retains three synchronized startup pulses on buzzer/LED RD4 (pin 27), and retries failed LCD initialization while scanning keys. This compilation used the existing compiler container before the request to use native commands; **the native compiler was subsequently installed and `./build-native.sh` completed successfully**, also using 2176 program words and 92 RAM bytes without compiler warnings. The cached official compiler and pack archives matched both pinned SHA-256 values before extraction into `~/.local/share/pictimer-tools`. The native uploader is now installed in `.venv-k150` with Python 3.12.13 and PicPro 0.5.0. A native `read-config` run identified K150 model 3 / P18A, then refused chip ID `0x0000`; no erase/write occurred. The guide now downloads PicPro to a `.tar.gz` file first because uv rejected the extensionless archive URL. No automated tests were run for these changes.

Current `build/PicTimer.hex` SHA-256: `87ff541d22ec29a45278cbe53946805a482a2b718dce5ea896a92fd0020f132d`.

K150 PicPro revision `4b835b409983481c8c3dd2e0c813ba3303f02c41` successfully read programmer model code **3**, protocol **P18A**. A read-only chip identification attempt returned **0x0000**; the adapter rejected it. **No erase or programming was performed.** Successful programming, configuration readback and operation of the current firmware on the physical circuit remain unverified. The native guide uses the same PicPro revision in a Python 3.12 environment.

The results below describe earlier builds and the original PICkit 2 tooling; their memory counts and HEX hash are historical.

Recorded **10 December 2026**, on Ubuntu 22.04.5 LTS, x86-64, using native Docker Engine 29.1.3. Current firmware uses a **4×4 keypad with no separate pushbuttons**; all eight wires use **PORTB**: rows RB0–RB3 (pins 33–36), columns RB4–RB7 (pins 37–40).

## XC8 firmware build

| Check | Result |
| --- | --- |
| `./build.sh` | Passed: XC8 4.00 compiled all four C files and generated `build/PicTimer.hex`; no firmware warnings or errors with `-Wall -Wextra` |
| Compiler/device pack | Official Linux XC8 4.00 archive and PIC16Fxxx_DFP 1.9.176, each checked against the Dockerfile's pinned SHA-256 hash |
| Default active-buzzer build | 2083 / 8192 program words (25.4%); 92 / 368 RAM bytes (25.0%); both configuration words emitted |
| Passive-buzzer configuration | Separate temporary source copy compiled successfully with `BUZZER_PASSIVE = 1`: 2095 program words and 93 RAM bytes; project default remains active buzzer |
| HEX integrity/configuration inspection | Every Intel HEX record checksum valid; configuration word 0x2007 = `0x23E4`, word 0x2008 = `0x3FFF` |
| Internal oscillator | Source selects `FOSC = INTRC_NOCLKOUT`, runtime `OSCCON = 0x71`, and `_XTAL_FREQ = 8000000UL`; generated configuration word has the required oscillator selection |
| `./build.sh --version` | Passed: reports Microchip MPLAB XC8 C Compiler V4.00 |
| `bash -n build.sh upload.sh` | Passed: both scripts accepted |
| Manual source and diff review | Reviewed the XC8 port, fixed-width types, state transitions, timer calculation, bounded I2C waits, PORTB-only scan, upper-nibble input mask and pull-ups, A–D handling, three-pulse startup sequence before LCD initialization, wiring tables and regenerated PNG (visually inspected) |

The second default build succeeded using the cached compiler image with networking disabled during compilation. The supplied `build/PicTimer.hex` is the **active-buzzer** build. Rebuild after changing hardware settings in `firmware/config.h`.

Compiler image: `discovery-pictimer-xc8:4.00`

```text
Image ID:
sha256:e3a4650c3a6500ba8baad6af098f6d2a0f333f8cb0595c04524dc91cfa54136d

Default HEX SHA-256:
c02ca668f2f8ff35d178f280ca42f5be6dbcdcac257adcac7a6a831bd1545622
```

The Docker setup emitted legacy-builder and package manual-page notices. The firmware compiler itself emitted no warnings. No compiler or programmer libraries were installed natively on the host. No automated firmware test suite was added or run.

## Docker programmer checks

These checks were completed earlier on the same date; the programmer implementation remains in place.

| Check | Result |
| --- | --- |
| `./upload.sh --build` | Passed: upstream programmer compiled and image created |
| `./upload.sh --help` / `--tool-help` | Passed: wrapper usage and containerized programmer help shown |
| Device database query | PIC16F887 listed under Midrange/Standard; database version 2.63.229 |
| `./upload.sh --detect` without connected hardware | Expected refusal: exit 1 with `No USB PICkit 2 found`; no target operation attempted |

Programmer version: **PICkit 2 minus v1.23.04**. Image tag: `discovery-pictimer-pk2cmd:1`.

```text
sha256:9a1571bbcb419d2c9285ea2c8d045e7511fad42203c1ba4938eb972851641169
```

## Still required on the real circuit

1. **Confirm hardware details**: LCD address/mapping, active or passive buzzer, keypad connector order and the documented 5 V power/ICSP wiring. Disconnect the keypad before ICSP operations because RB6/RB7 are shared. No external crystal is used.
2. **Connect PICkit 2 and the powered PIC16F887** to confirm real USB access and detection. No PICkit 2 was connected during these local checks.
3. **Program and verify the real PIC**, then follow the README first-board checklist, including three synchronized LED/buzzer startup pulses, pause/edit/resume, held keys, alarm acknowledgment, timer wraparound and timing accuracy.

A successful XC8 build validates compiler acceptance, device fit and HEX generation. It does not establish actual LCD/keypad operation, successful physical programming or measured countdown accuracy.
