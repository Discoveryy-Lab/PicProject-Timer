# PicTimer

A keypad-controlled countdown timer built around the **PIC16F887**, a **4×4 matrix keypad**, a **16×2 I²C LCD**, an LED and a buzzer.

**Current hardware: K150 with the PIC in its ZIF socket.** Follow [Native Linux build and upload](NATIVE_LINUX.md) for the complete terminal workflow without Docker. `build-native.sh` uses XC8 directly; the Python adapter in `programmer-k150/run.py` programs and verifies the PIC. The older Docker/PICkit 2 workflow below remains available for that programmer only.

Firmware is written for **Microchip MPLAB XC8 on Linux**, using the **internal 8 MHz oscillator**. The current programming route uses **K150 in its ZIF socket**; the original PICkit 2 scripts are an alternative for that hardware.

**Delivery status:** native XC8 compilation and K150 programming succeeded. Program memory, EEPROM and both configuration words were verified on a PIC16F887 (ID `0x2082`). `./build-native.sh` creates the firmware HEX, including oscillator/configuration words. See [Validation status](#validation-status) for recorded results. Timer-circuit operation remains unverified.

## 1. User operation

On power-up or reset, the LED and buzzer pulse together **three times** (approximately 150 ms on and 150 ms off per pulse). This startup signal runs before LCD initialization, so it also works if the LCD is disconnected. Both outputs then turn off and the display shows a blinking cursor over the first digit:

```text
SET HH:MM:SS
    00:00:00
```

| Key | While editing |
| --- | --- |
| `0`–`9` | Replace the selected digit without moving the cursor |
| `*` | Move to the previous digit; stop at the first digit |
| `#` | Move to the next digit |
| `#` at the last digit | Start or resume the timer |
| `A`–`D` | No editing action; like any key, pause a running timer or acknowledge DONE |

All user controls are on the keypad; no separate pushbuttons are connected.

Each debounced key press produces a brief buzzer chirp. If the LCD reports a communication error, the LED flashes quickly, a running timer pauses and LCD initialization retries about once per second. Keys still chirp during that fault, but do not edit until the LCD recovers.

Hours range from `00` to `99`; minutes and seconds range from `00` to `59`. The tens digits for minutes and seconds reject `6`–`9`. Starting `00:00:00` shows `SET TIME > ZERO` and keeps the editor open.

### Running and pausing

During the countdown, the display shows `TIME LEFT` and the remaining time. **Any single key press pauses the timer without entering that key.** The remaining value opens for editing at its first digit. Release the key before pressing again to edit.

Example: while running, pressing `5` pauses only. After releasing it, pressing `5` again changes the selected digit to `5`. Navigate with `*` and `#`; press `#` beyond the last digit to resume. The displayed second gets a full second on each resume; subsecond progress is intentionally discarded.

### Completion

At zero, the LCD shows:

```text
DONE
Press any key
```

The LED and buzzer repeat **250 ms on, 250 ms off** until any key is pressed. That press silences the alarm and opens a new `00:00:00` entry; it does not type a digit. Holding a key never repeats. Multiple simultaneous keys are rejected until a stable release. Power loss resets the timer; no countdown is saved to EEPROM.

### Example: start a ten-second timer

1. From the first digit, press `#` four times to reach the seconds tens digit.
2. Press `1`, then `#`, to set ten seconds and select the seconds units digit.
3. Press `#` again to start `00:00:10`.

## 2. Hardware and wiring

**All physical pin numbers below are for the 40-pin DIP PIC16F887.** Use a regulated **5 V** supply and a common ground. Identify keypad rows/columns electrically: the order on a membrane connector is not standardized.

| Connection | PIC signal | DIP pin |
| --- | --- | --- |
| Keypad R1 / R2 / R3 / R4 | RB0 / RB1 / RB2 / RB3 | 33 / 34 / 35 / 36 |
| Keypad C1 / C2 / C3 / C4 | RB4 / RB5 / RB6 / RB7 | 37 / 38 / 39 / 40 |
| LCD SCL | RC3/SCL | 18 |
| LCD SDA | RC4/SDA | 23 |
| LED output | RD4 | 27 |
| Buzzer driver output | RC2 | 17 |
| VDD, both connected | VDD | 11 and 32 |
| Ground, both connected | VSS | 12 and 31 |
| Reset / programming voltage | MCLR/VPP | 1 |

The firmware enables internal pull-ups on the four keypad column inputs. It drives only the selected row low and leaves the others as inputs, avoiding competing row outputs when several buttons are pressed.

### Wiring diagram

![PIC16F887 standalone timer connections with regulated 5 V power](wiring.png)

[Open the full-resolution PNG](wiring.png). The editable drawing generator is `docs/generate_wiring.py` (requires Pillow).

This diagram shows **normal standalone operation**, with PICkit disconnected and power supplied by regulated 5 V and ground. Keep the keypad, LCD, LED, buzzer driver and 10 kΩ MCLR pull-up connected. All eight keypad wires use PORTB. Pins 39 and 40 are keypad columns during operation and programming pins only while loading firmware. The firmware already stored in the PIC runs without the programmer. This is a connection diagram, viewed by signal name rather than breadboard position. The pin table above and the ICSP table below give the individual physical pins. **The PIC uses its internal 8 MHz oscillator: pins 13 and 14 stay unconnected.**

```mermaid
flowchart LR
    SUPPLY["Regulated 5 V supply"]
    V5["+5 V rail"]
    GND["Common ground rail"]
    PIC["PIC16F887 · 40-pin DIP<br/>Internal 8 MHz oscillator<br/>VDD: 11 + 32 · VSS: 12 + 31<br/>No crystal on pins 13 / 14"]
    KEYS["4×4 keypad<br/>R1 R2 R3 R4 / C1 C2 C3 C4"]
    LCD["16×2 LCD + PCF8574 backpack<br/>VCC · GND · SCL · SDA"]
    LED["330 Ω → LED anode<br/>LED cathode → ground"]
    BASE["1 kΩ base resistor"]
    Q["NPN transistor<br/>Base / Collector / Emitter"]
    BUZ["Buzzer<br/>+ to 5 V / − to collector"]
    RESET["10 kΩ MCLR pull-up"]

    SUPPLY --- V5
    SUPPLY --- GND
    V5 ---|"PIC pins 11 and 32"| PIC
    GND ---|"PIC pins 12 and 31"| PIC
    KEYS ---|"R1→33, R2→34, R3→35, R4→36"| PIC
    KEYS ---|"C1→37, C2→38, C3→39, C4→40"| PIC
    PIC ---|"18→SCL, 23→SDA"| LCD
    V5 ---|"VCC"| LCD
    GND ---|"GND"| LCD
    PIC ---|"RD4 pin 27"| LED
    LED --- GND
    PIC ---|"RC2 pin 17"| BASE
    BASE ---|"base"| Q
    Q ---|"emitter"| GND
    Q ---|"collector"| BUZ
    BUZ --- V5
    V5 --- RESET
    RESET ---|"MCLR pin 1"| PIC
```

Add one **100 nF capacitor between pins 11 and 12** and another **between pins 32 and 31**, close to the PIC. Add the transistor base-to-emitter pull-down described below. If the LCD backpack has no pull-ups, fit **4.7 kΩ from SCL to 5 V** and **4.7 kΩ from SDA to 5 V**. Neither keypad rows nor keypad columns connect directly to the supply rails.

### Wire the keypad by its key layout

| Matrix line | Keys on that line | Connect to PIC |
| --- | --- | --- |
| R1 | `1`, `2`, `3`, `A` | RB0, pin 33 |
| R2 | `4`, `5`, `6`, `B` | RB1, pin 34 |
| R3 | `7`, `8`, `9`, `C` | RB2, pin 35 |
| R4 | `*`, `0`, `#`, `D` | RB3, pin 36 |
| C1 | `1`, `4`, `7`, `*` | RB4, pin 37 |
| C2 | `2`, `5`, `8`, `0` | RB5, pin 38 |
| C3 | `3`, `6`, `9`, `#` | RB6, pin 39 |
| C4 | `A`, `B`, `C`, `D` | RB7, pin 40 |

Use continuity mode on the disconnected keypad to identify its eight wires if the connector is unlabeled. Do not assume the connector order matches this table. Rows R1–R4 use RB0–RB3 and columns C1–C4 use RB4–RB7. Low-voltage programming is disabled so RB3 can drive a row. Internal pull-ups are enabled only on RB4–RB7. RD0–RD3 are now unused.

### Supply, LED and buzzer

- Fit a **100 nF ceramic capacitor at each VDD/VSS pair**, close to the PIC, plus suitable bulk decoupling on the supply rail.
- Pull MCLR up to 5 V through **10 kΩ**. Keep it available for PICkit programming voltage; do not tie it directly to 5 V or place a large capacitor on it.
- Connect RD4 → **330 Ω resistor** → LED anode; connect LED cathode to ground.
- Drive the buzzer through an NPN transistor: RC2 → **1 kΩ** → base; emitter → ground; collector → buzzer negative; buzzer positive → 5 V. A **10 kΩ base-to-emitter resistor** keeps it off during reset. Check the transistor pinout. A magnetic/inductive buzzer needs a suitable flyback diode across it, cathode toward 5 V.

The supplied setting is for an **active buzzer**, which sounds from steady DC. For a **passive piezo**, set `BUZZER_PASSIVE` to `1` in [firmware/config.h](firmware/config.h); the firmware generates a 2 kHz square wave during each alarm pulse. This output is not intended to drive a low-impedance speaker directly.

### LCD backpack

Use an HD44780-compatible 16×2 LCD with a **PCF8574/PCF8574A I²C backpack**. Default settings are:

| Setting | Default |
| --- | --- |
| Seven-bit I²C address | `0x27` |
| PCF8574 P0 / P1 / P2 / P3 | RS / RW / Enable / active-high backlight |
| PCF8574 P4–P7 | LCD D4–D7 |
| Bus speed | 100 kHz |

`0x3F` is another common address, not a guaranteed alternative. Confirm the chip marking, address straps and backpack wiring. Adjust the address and masks in `firmware/config.h` if needed. RW is always driven low by this driver. Each I²C line needs a pull-up to 5 V; many backpacks already include these. If absent, start with **4.7 kΩ** per line. Adjust the LCD contrast trimmer before diagnosing blank text as a software problem.

### PICkit 2 ICSP connector — programming only

**Disconnect all eight keypad wires before ICSP detection, programming or verification**, because columns C3/C4 share RB6/RB7 with the programmer. Connect the programmer only when loading or changing firmware, then disconnect it and reconnect the keypad for standalone operation. Programming through ICSP requires the connections below; power and ground alone do not carry programming data. If programming the loose PIC in a suitable socket adapter instead, return it to the circuit afterward.

| PICkit 2 pin | Signal | Circuit connection |
| --- | --- | --- |
| 1 | VPP/MCLR | PIC pin 1 |
| 2 | VDD target sense | 5 V rail feeding PIC pins 11 and 32 |
| 3 | VSS | Ground rail feeding PIC pins 12 and 31 |
| 4 | PGD/ICSPDAT | RB7, PIC pin 40 |
| 5 | PGC/ICSPCLK | RB6, PIC pin 39 |
| 6 | AUX | Unconnected |

Check the programmer's pin-1 marker; do not infer its direction from the USB cable. Keep ICSP wires short and RB6/RB7 free from other loads. The wrapper uses **external-power mode (`-W`)** for every hardware operation. Power the circuit from a regulated 5 V source; PICkit pin 2 still connects to sense that voltage. Do not enable PICkit target power alongside it.

References: [Microchip device datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/41291F.pdf#page=8), [PICkit 2 user guide](https://ww1.microchip.com/downloads/en/DeviceDoc/51553E.pdf).

## 3. Build the firmware on Linux

The entire workflow runs on **x86-64 Linux with native Docker Engine**. No Windows, Wine, mikroC or MPLAB graphical IDE is required. The compiler and uploader use separate local Docker images; their libraries stay inside those images.

```text
firmware/*.c + configuration pragmas in main.c
                  ↓ ./build.sh (Linux XC8 in Docker)
            build/PicTimer.hex
                  ↓ ./upload.sh → Docker → PICkit 2
               PIC16F887
```

### From a fresh checkout

1. **Open Terminal in this project**:

   ```bash
   cd /home/saif/Desktop/WORK/DiscoveryAcademy/PicTimer
   ```

2. **Confirm Docker Engine is running**:

   ```bash
   docker info
   ```

   Docker is already installed on this computer. On a different Ubuntu computer, use [Docker's official installation instructions](https://docs.docker.com/engine/install/ubuntu/).

3. **Review the hardware settings** in `firmware/config.h`. The defaults are a PCF8574 LCD at seven-bit address `0x27` with the common mapping, and an active buzzer. Set `BUZZER_PASSIVE` to `1` for a passive piezo. Keep `_XTAL_FREQ` at `8000000UL` for this internal-oscillator design.

4. **Build the firmware**:

   ```bash
   ./build.sh
   ```

   The first run automatically downloads and builds the compiler image, then compiles all firmware sources. Allow a few minutes and keep internet available. Later builds reuse the image offline. Successful compilation prints the program/data memory usage and creates `build/PicTimer.hex`, together with ELF/assembly/debug build products. A failed compile removes the HEX at that known path to prevent accidental use of stale or partial firmware.

5. **Prepare the programmer image**:

   ```bash
   ./upload.sh --build
   ```

   This is a separate one-time download/build. On this computer the programmer image is already available, so the command normally uses cached layers. Continue with the wiring and upload steps in section 5.

### Build commands

| Command | Result |
| --- | --- |
| `./build.sh` | Compile the firmware; build the compiler image automatically if missing |
| `./build.sh --setup` | Prepare the compiler image without compiling firmware |
| `./build.sh --version` | Display the compiler version |
| `./build.sh --help` | Show the short reference |

The compiler image uses **XC8 4.00** and **PIC16Fxxx_DFP 1.9.176**, downloaded directly from Microchip and checked against pinned SHA-256 hashes. The device pack supplies the PIC16F887 header, configuration definitions and linker/device data. XC8 4.00 provides its optimizations without a compiler license key; there is no mikroC trial-size limit in this workflow. The compiler and device-pack license files remain in their extracted directories inside the local image. The Ubuntu base/package layer may change on a fresh rebuild, so this is a version-pinned toolchain rather than a claim of bit-for-bit image reproducibility.

The build container mounts `firmware` read-only and `build` writable, runs as your user, and has networking disabled during compilation. It does not receive USB access. This setup targets native rootful Docker Engine on x86-64 Linux; Docker Desktop/remote daemons, rootless mappings and ARM hosts are outside the checked setup.

### Internal oscillator and configuration words

**No external crystal or oscillator capacitors are needed.** Leave OSC1/RA7 (pin 13) and OSC2/RA6 (pin 14) unconnected in this project. `main.c` includes the following configuration settings in the generated HEX:

| Setting | Value |
| --- | --- |
| Device | PIC16F887, selected by `build.sh` |
| Oscillator | `FOSC = INTRC_NOCLKOUT` |
| Runtime oscillator selection | `OSCCON = 0x71`: internal 8 MHz |
| XC8 delay frequency | `_XTAL_FREQ = 8000000UL` |
| Watchdog | Off |
| Power-up timer | On |
| MCLR | External reset enabled |
| Low-voltage programming | Off |
| Code/data/write protection | Off |
| Brown-out reset | On, 4.0 V threshold for the 5 V circuit |
| IESO and fail-safe clock monitor | Off |

Configuration words are part of the source, so no IDE project or manual fuse editor is needed. The `#pragma config` lines, `OSCCON` and `_XTAL_FREQ` serve different purposes and must remain consistent with the Timer2 calculation.

To move both prepared tools to another x86-64 Linux computer without repeating the downloads, save them together:

```bash
docker save -o pictimer-tools.tar discovery-pictimer-xc8:4.00 discovery-pictimer-pk2cmd:1
```

Copy the archive and project folder to the other computer, then use `docker load -i pictimer-tools.tar`. That computer still needs native Docker Engine and access to its own PICkit 2. Keep the archive local; upstream compiler/pack terms apply to any redistribution.

References: [official XC8 downloads](https://www.microchip.com/en-us/tools-resources/develop/mplab-xc-compilers/xc8), [XC8 4.00 release notes](https://ww1.microchip.com/downloads/aemDocuments/documents/DEV/ProductDocuments/UserGuides/xc8-v4.00-full-install-release-notes-PIC.pdf), [Microchip device packs](https://packs.download.microchip.com/).

## 4. Prepare the Linux command-line programmer

These instructions target **Ubuntu 22.04 with native, rootful Docker Engine**. This computer already has a working Docker Engine. You do not need to install `pk2cmd`, `libusb-dev`, a GUI, or Wine on Ubuntu for uploading.

If preparing another computer, first install Docker Engine using the [official Ubuntu instructions](https://docs.docker.com/engine/install/ubuntu/). The launcher expects access to the local Linux USB device nodes. Docker Desktop's VM, remote Docker daemons and rootless Docker need different USB/access arrangements and are outside this setup.

### One-time image build

1. Open Terminal in this project:

   ```bash
   cd /home/saif/Desktop/WORK/DiscoveryAcademy/PicTimer
   ```

2. Check that Docker is available:

   ```bash
   docker info
   ```

3. Build the local programmer image:

   ```bash
   ./upload.sh --build
   ```

4. Display its command-line help without connecting hardware:

   ```bash
   ./upload.sh --tool-help
   ```

The first build needs internet access. Later uploads use the cached image offline. The Dockerfile pins the upstream programmer source to commit `eed1967aaf62d80697ebc263044f770259b5f3a2`; Ubuntu package updates may still change a fresh image build. It does not install anything from the image into the host OS.

To reuse the built image on another Linux computer without downloading/building the programmer again, export it with `docker save -o pictimer-programmer.tar discovery-pictimer-pk2cmd:1`. Copy that archive and this project folder to the other computer, then run `docker load -i pictimer-programmer.tar`. The other computer still needs native Docker Engine and access to its own connected PICkit 2.

The native rootful Docker daemon passes only the selected PICkit USB node into the container. This route does not require the host `plugdev`/udev changes described for a native `pk2cmd` install. The wrapper refuses zero or multiple connected PICkit 2 devices. Containers run with networking disabled, a read-only filesystem and no added capabilities; the selected HEX is mounted read-only.

If `docker info` reports a permission error, follow [Docker's access instructions](https://docs.docker.com/engine/install/linux-postinstall/) or run this project's commands with `sudo`. Membership in the Docker group grants root-equivalent access. Do not apply blanket permission changes to all USB devices.

Upstream: [pk2cmd-minus](https://github.com/cjacker/pk2cmd-minus). This is community-maintained software derived from Microchip's programmer, not a new official Microchip release. Its upstream license notices remain in the image under `/usr/share/doc/pk2cmd/`; use it subject to those terms.

## 5. Upload to the PIC

1. **Disconnect the keypad**, then wire the unpowered circuit using the ICSP table and connect PICkit 2 to USB.
2. **Apply external regulated 5 V** to the circuit, including both PIC supply pairs and a shared ground.
3. **Detect the target** before writing:

   ```bash
   ./upload.sh --detect
   ```

   Expect `Auto-Detect: Found part PIC16F887.` Detection does not erase or write memory, but it uses programming voltage on MCLR and can reset the running PIC.

4. **Program the generated HEX**:

   ```bash
   ./upload.sh build/PicTimer.hex
   ```

   Uploading replaces the current firmware and may replace EEPROM, ID and configuration contents. The wrapper first confirms PIC16F887, then programs and verifies it. On success it releases MCLR; the externally powered board starts running. If programming or verification fails, treat the installed firmware as incomplete until a successful retry.

5. **Disconnect power and PICkit, reconnect the keypad, then restore 5 V** and check the visible behaviour using the first-board checklist below.

To compare memory with the same HEX later, without erasing or writing:

```bash
./upload.sh --verify build/PicTimer.hex
```

Use `./upload.sh --help` for the short command reference. You can pass a HEX elsewhere, including a path with spaces if quoted. Paths containing commas are rejected because of Docker's mount syntax.

### What the script runs

| Programmer argument | Purpose |
| --- | --- |
| `-B/usr/share/pk2` | Locate the bundled device database |
| `-W` | Use external target power |
| `-P` | Detect the connected part before programming |
| `-PPIC16F887` | Select the intended device for write/verify |
| `-F/work/firmware.hex` | Read the HEX mounted inside the container |
| `-M` | Program device memories, including configuration |
| `-Y` | Verify against the HEX |
| `-R` | Release MCLR after the operation |

The script does not update PICkit firmware, expose an erase-only command, or install compiler tools on the host. [Upstream command usage](https://github.com/cjacker/pk2cmd-minus#usage).

## 6. Code map and design

| File | Responsibility |
| --- | --- |
| `firmware/main.c` | Three-state timer, digit editing, countdown, alarm and screen content |
| `firmware/config.h` | Internal-oscillator frequency, LCD settings, buzzer type and interaction timings |
| `firmware/keypad.c` | Matrix scan, debounce, one event per press, LED port writes |
| `firmware/timebase.c` | Timer2 interrupt, milliseconds and buzzer signal |
| `firmware/lcd_i2c.c` | PCF8574-to-HD44780 LCD driver |
| `build.sh` / `compiler/Dockerfile` | Linux XC8 compiler container and firmware build |
| `upload.sh` | Local Docker build and PICkit detection/programming commands |
| `programmer/Dockerfile` | Containerized `pk2cmd` and its device database |

The timer uses a 32-bit remaining-seconds value while running and six individual digits while editing. A hardware timebase advances independently of LCD refreshes. There is no one-second blocking delay in the countdown loop. Short delays remain where hardware needs them: keypad settling, LCD initialization and LCD command timing.

For a guided explanation of each function and the interrupt/main-loop relationship, read [CODE_GUIDE.md](CODE_GUIDE.md).

### Timing limits

The internal oscillator keeps the circuit simple, but this is a practical hobby timer rather than a precision clock. Oscillator error accumulates over long intervals and varies with conditions. Accurate multi-hour operation would justify a suitable external crystal and corresponding firmware/project timing changes. Resuming also intentionally restarts the fractional second.

The 16-bit millisecond counter wraps about every 65.5 seconds. All elapsed-time comparisons use unsigned subtraction, so normal wraparound is handled. The main loop must continue servicing work within one full wrap. I²C waits are bounded: a NACK, bus held low or transfer timeout latches the display fault and releases the MSSP drivers. The fault handler silences the alarm, pauses a running timer, flashes the LED quickly and retries LCD initialization about once per second. Keys still chirp but do not edit until recovery. This does not repair physical wiring or implement clock-pulse bus clearing.

## 7. First-board checklist

These checks require the real circuit and a successfully compiled HEX.

| Check | Expected result |
| --- | --- |
| Power-up and zero start | Three LED/buzzer pulses, then zeroed editor; `#` beyond zero refuses to start |
| Entry, navigation and limits | `*` stops at first digit; `#` advances; minute/second tens reject `6`–`9` |
| Short run and borrowing | `00:00:03` lasts three seconds; `00:01:00` becomes `00:00:59` after one second |
| Pause/edit/resume and held keys | First press only pauses (including A–D); release and next number press edits; hold produces no repeat; resume retains edited value |
| Completion and acknowledgment | LED/buzzer pulse at zero; any new press silences them and returns to a zeroed editor |

Also observe several minutes of countdown across the millisecond wrap, verify the correct buzzer mode, and compare a longer run with a reference clock if timing accuracy matters.

## 8. Troubleshooting

| Symptom | Likely cause and action |
| --- | --- |
| `Docker Engine is unavailable` | Start Docker/check daemon access with `docker info`; do not install native programmer dependencies |
| `No USB PICkit 2 found` | Check USB cable and connection; this wrapper expects VID:PID `04d8:0033` |
| PICkit visible but PIC detection fails | Check external 5 V, both supply pairs, MCLR, PGD/PGC orientation, ground and short ICSP leads |
| Blank LCD or fast LED flash | Adjust contrast; check address, PCF8574 mapping, SDA/SCL and pull-ups; initialization retries automatically |
| Wrong keypad characters or held-key symptoms | Confirm physical row/column wiring and a full release between presses; check supply stability |
| Buzzer clicks or stays quiet | Confirm active/passive setting, transistor polarity/pinout, rated voltage and buzzer wiring |
| Countdown runs at the wrong speed | Match project clock, runtime oscillator and Timer2 settings; use the required 8 MHz setup |
| Compiler download or hash check fails | Check internet access and the official download links; the pinned hash must match before extraction |
| Compiler says device/header is missing | Run `./build.sh --setup`; the required device pack belongs in the compiler image |
| Verify reports a mismatch | Check supply/ICSP quality, correct device and HEX, and disabled code protection; retry only after fixing the cause |

## Validation status

See [VALIDATION.md](VALIDATION.md) for the recorded local build/check results and remaining hardware/compiler checks. Do not treat source review or successful container compilation as a compiled, hardware-validated timer firmware.
