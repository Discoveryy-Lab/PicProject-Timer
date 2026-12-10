# Native Linux: build and program PicTimer

For **x86-64 Linux**, PIC16F887 and **K150 ZIF socket**. These commands use XC8 and Python directly. No Docker, Windows, Wine or graphical IDE is involved. Run each numbered step in order; stop if a command reports an error.

## 1. Download the compiler and PIC device pack (once)

Install basic download/extraction tools on Ubuntu:

```bash
sudo apt update
sudo apt install curl ca-certificates xz-utils unzip
cd ~/Desktop/WORK/DiscoveryAcademy/PicTimer
mkdir -p "$HOME/.local/share/pictimer-tools" build
```

Download official **XC8 4.00** and **PIC16Fxxx DFP 1.9.176** into a user-owned directory. The archive needs no installer or administrator access:

```bash
tools_dir="$HOME/.local/share/pictimer-tools"
curl -fL --retry 3 https://ww1.microchip.com/downloads/aemDocuments/documents/DEV/ProductDocuments/SoftwareTools/xc8-v4.00-full-install-linux-x64.tar.xz -o "$tools_dir/xc8.tar.xz"
curl -fL --retry 3 https://packs.download.microchip.com/Microchip.PIC16Fxxx_DFP.1.9.176.atpack -o "$tools_dir/pic16.atpack"
```

Check both downloads; each must print `OK`. Do not extract a failed download:

```bash
cd "$HOME/.local/share/pictimer-tools"
echo 'a24104a8f1fa3dcd2e18d8e42c08485a6c26d5789960ed8bcc7e6bdc2c6b46c6  xc8.tar.xz' | sha256sum -c -
echo 'c5c3ce16f908635a6858fc128494b82ae9aa61b7f5ab932a12843bbdfa8f8f62  pic16.atpack' | sha256sum -c -
mkdir -p xc8 dfp
tar -xJf xc8.tar.xz -C xc8 --strip-components=1
unzip -q -o pic16.atpack -d dfp
./xc8/bin/xc8-cc --version
```

The compiler turns C into PIC machine code. The device pack supplies PIC16F887 register definitions, memory layout and configuration settings. Source: [Microchip XC8 downloads](https://www.microchip.com/en-us/tools-resources/develop/mplab-xc-compilers/xc8).

## 2. Compile the firmware

```bash
cd ~/Desktop/WORK/DiscoveryAcademy/PicTimer
./build-native.sh
```

Output: **`build/PicTimer.hex`**, including both configuration words. This is the file to upload, not the `.c` or `.elf` file. Rebuild after changing code or `firmware/config.h`.

The script invokes:

```text
xc8-cc -mcpu=16F887 -mdfp=<device-pack>/xc8 -std=c99 -Os -Wall -Wextra
       -o PicTimer.elf main.c timebase.c keypad.c lcd_i2c.c
```

The configuration selects the internal oscillator, and `OSCCON = 0x71` selects 8 MHz at runtime. No crystal is needed. Defaults: LED RD4/pin 27, active buzzer RC2/pin 17, LCD 0x27, keypad PORTB.

If XC8 is installed elsewhere, set `XC8_CC` to its executable and `PIC16_DFP` to the device pack's `xc8` directory when running the script.

## 3. Install the K150 uploader (once)

The pinned PicPro revision requires **Python 3.12 or newer**. This laptop has system Python 3.10 and already has `uv`; use it to create an isolated Python 3.12 environment without replacing system Python. On another machine, [install uv first](https://docs.astral.sh/uv/getting-started/installation/).

```bash
cd ~/Desktop/WORK/DiscoveryAcademy/PicTimer
uv venv --python 3.12 .venv-k150
curl -fL --retry 3 https://codeload.github.com/Salamek/picpro/tar.gz/4b835b409983481c8c3dd2e0c813ba3303f02c41 -o /tmp/pictimer-picpro-native.tar.gz
uv pip install --python .venv-k150/bin/python /tmp/pictimer-picpro-native.tar.gz
```

Use this pinned revision for its PIC16F887 erase procedure; do not substitute PIC16F877A. The project adapter refuses mismatched chip IDs before erasing and checks configuration readback after programming. K150 cannot write arbitrary CONFIG2 values for this chip: this firmware's `0x3FFF` is compatible. See [upstream PIC16F887 notes](https://github.com/Salamek/picpro/blob/4b835b409983481c8c3dd2e0c813ba3303f02c41/doc/chip-notes/16f887.md).

## 4. Connect and identify the chip

Turn off the application circuit. Unplug K150 USB, remove the PIC from the circuit and put it in the K150 socket using the board's **40-pin alignment and pin-1 marking**. Close the lever, then reconnect USB. K150 supplies the chip's programming power; no external supply or peripheral wires connect to the loose PIC.

```bash
ls /dev/ttyUSB*
.venv-k150/bin/python programmer-k150/run.py info --port /dev/ttyUSB0
.venv-k150/bin/python programmer-k150/run.py read-config --port /dev/ttyUSB0
```

Expected: model code **3**, then identification as **PIC16F887**, chip ID `0x2080` with possible silicon-revision bits (`0x2082`, for example). `0x0000` or `0x3FFF` is not valid identification: stop and check seating, orientation and socket contact. The earlier local K150 handshake succeeded, but the chip read returned `0x0000`; no programming was performed.

If the port number changes, replace `/dev/ttyUSB0`. The Linux `pl2303` driver was already loaded on this laptop. For a permission error, check `id -nG`; if `dialout` is missing, run `sudo usermod -aG dialout "$USER"`, then log out and back in.

## 5. Upload, verify and run

This replaces the PIC's program, EEPROM, user IDs and configuration. Run only after correct identification:

```bash
.venv-k150/bin/python programmer-k150/run.py program --port /dev/ttyUSB0 --hex build/PicTimer.hex
```

The adapter programs and verifies program memory/EEPROM, reads back configuration and prints `SUCCESS` only when those checks pass. A separate read-only comparison is available:

```bash
.venv-k150/bin/python programmer-k150/run.py verify --port /dev/ttyUSB0 --hex build/PicTimer.hex
```

Unplug K150 USB before removing the PIC. Return it to the unpowered application circuit, then apply regulated 5 V. Expect **three simultaneous LED/buzzer pulses**, followed by the timer editor. Every accepted debounced key press produces a 30 ms chirp. While the LCD is offline, keys chirp but do not edit; the LED flashes quickly and LCD initialization retries about once per second. A running countdown pauses on display failure.

For later edits, repeat step 2 and step 5, with safe chip transfer and identification from step 4 each time.

## Blank display and no LED: what the source tells us

Startup drives the LED and buzzer together, before any LCD communication. If the buzzer sounds three times but the LED never lights, an LCD error alone cannot explain the missing startup LED. Check `pin 27 → 330 Ω → LED anode`, LED cathode to ground; verify pin numbering from the package notch. A different HEX in the PIC is another possibility.

The earlier firmware entered a permanent LED-flashing loop after an I²C failure, never processing keys again. It also had no per-key beep. Those two facts can make a powered PIC appear frozen. Current source retries the display and scans keys during that error state. Successful compilation does not prove that this version is on the chip.

Check LCD 5 V/common ground, SCL pin 18, SDA pin 23, pull-ups, contrast adjustment and the actual backpack address/mapping. Default address is `0x27`; some backpacks use `0x3F`. An I²C ACK cannot confirm the LCD contrast or backpack-to-LCD wiring. Keypad connector order also varies: establish rows/columns with a continuity meter.

Three beeps once means startup was reached; it does not prove later execution. Repeated groups of three indicate repeated startup/reset. Both VDD pins (11, 32), both VSS pins (12, 31), local decoupling and MCLR pin 1 pulled up through 10 kΩ must be connected. With the configured 4 V brownout threshold, supply dips can reset the PIC. No hardware cause has yet been confirmed.
