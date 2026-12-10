#!/usr/bin/env bash
# Compile on Linux with XC8 directly; no container or IDE.
set -euo pipefail
project_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
tools_dir=${PICTIMER_TOOLS:-"$HOME/.local/share/pictimer-tools"}
compiler=${XC8_CC:-"$tools_dir/xc8/bin/xc8-cc"}
pack=${PIC16_DFP:-"$tools_dir/dfp/xc8"}
[[ -x $compiler ]] || { echo "XC8 not found: $compiler. See NATIVE_LINUX.md." >&2; exit 1; }
[[ -d $pack ]] || { echo "Device pack not found: $pack. See NATIVE_LINUX.md." >&2; exit 1; }
mkdir -p "$project_dir/build"
cd "$project_dir/build"
rm -f PicTimer.hex
if ! "$compiler" -mcpu=16F887 "-mdfp=$pack" -std=c99 -Os -Wall -Wextra \
    -o PicTimer.elf "$project_dir/firmware/main.c" \
    "$project_dir/firmware/timebase.c" "$project_dir/firmware/keypad.c" \
    "$project_dir/firmware/lcd_i2c.c"; then
    rm -f PicTimer.hex
    exit 1
fi
[[ -s PicTimer.hex ]]
printf '\nBuild complete: %s/build/PicTimer.hex\n' "$project_dir"
