#!/usr/bin/env bash
# Build PIC16F887 firmware with the official Linux XC8 toolchain in Docker.
set -euo pipefail

project_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
image='discovery-pictimer-xc8:4.00'

die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

case "${1:-build}" in
    --help|-h)
        cat <<'HELP'
PicTimer Linux firmware build

  ./build.sh             Compile firmware -> build/PicTimer.hex
  ./build.sh --setup     Download/build the local XC8 compiler image only
  ./build.sh --version   Display the compiler version

Requires native Docker Engine on x86-64 Linux. The first build downloads
XC8 4.00 and the PIC16Fxxx device pack from Microchip; later builds work offline.
No Windows, mikroC, MPLAB IDE or compiler installation on the host is needed.
HELP
        exit 0
        ;;
    build|--setup|--version) mode=${1:-build} ;;
    *) die 'Unknown option. Use ./build.sh --help.' ;;
esac
[[ $# -le 1 ]] || die 'Use ./build.sh --help.'
[[ $(uname -m) == x86_64 ]] || die 'The pinned XC8 archive requires x86-64 Linux.'
command -v docker >/dev/null || die 'Install Docker Engine first; see README.md.'
docker info >/dev/null 2>&1 || die 'Docker Engine is unavailable or access is denied.'

if [[ $mode == --setup ]] || ! docker image inspect "$image" >/dev/null 2>&1; then
    docker build --tag "$image" "$project_dir/compiler"
fi
[[ $mode != --setup ]] || exit 0

container_args=(run --rm --network none --read-only --cap-drop ALL
    --security-opt no-new-privileges --tmpfs /tmp:rw,nosuid,nodev,size=64m
    --user "$(id -u):$(id -g)")
if [[ $mode == --version ]]; then
    exec docker "${container_args[@]}" "$image" --version
fi
[[ $project_dir != *,* ]] || die 'Move the project to a path without commas (Docker mount syntax).'
mkdir -p "$project_dir/build"
# Remove only the known generated HEX; a failed build must not leave stale
# firmware at the path the upload instructions use.
rm -f -- "$project_dir/build/PicTimer.hex"
if ! docker "${container_args[@]}" \
    --mount "type=bind,source=$project_dir/firmware,target=/source,readonly" \
    --mount "type=bind,source=$project_dir/build,target=/build" \
    "$image" -mcpu=16F887 -mdfp=/opt/dfp/xc8 -std=c99 -Os -Wall -Wextra \
    -o PicTimer.elf \
    /source/main.c /source/timebase.c /source/keypad.c /source/lcd_i2c.c; then
    rm -f -- "$project_dir/build/PicTimer.hex"
    die 'Compilation failed. No firmware HEX was kept; fix the error above and rebuild.'
fi
[[ -s "$project_dir/build/PicTimer.hex" ]] || die 'Compiler did not create build/PicTimer.hex.'
printf '\nBuild complete: %s/build/PicTimer.hex\n' "$project_dir"
