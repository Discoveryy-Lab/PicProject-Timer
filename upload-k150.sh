#!/usr/bin/env bash
# PIC16F887 in the K150 ZIF socket; Docker keeps dependencies off the host.
set -euo pipefail
project_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
image='discovery-pictimer-k150:1'
port=${K150_PORT:-/dev/ttyUSB0}
die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

mode=program
hex_file=''
case "${1:---help}" in
    --help|-h)
        cat <<'HELP'
PicTimer K150 uploader -- PIC16F887 in ZIF socket only

  ./upload-k150.sh --setup             Build/download the local programmer image
  ./upload-k150.sh --info              Identify K150/protocol; no target write
  ./upload-k150.sh --read-config       Read chip ID/configuration; no erase/write
  ./upload-k150.sh --hex-info file.hex  Check HEX compatibility without hardware
  ./upload-k150.sh file.hex            Erase, program and verify PIC16F887
  ./upload-k150.sh --verify file.hex    Verify ROM/EEPROM/configuration, no write

Default serial port: /dev/ttyUSB0. Override with K150_PORT=/dev/ttyUSB1.
Place the loose PIC in the ZIF socket, aligned with the K150's 40-pin marking.
Disconnect the application circuit and its external supply. K150 powers the PIC.
Insert/remove the PIC only with K150 unplugged from USB.
Programming replaces the PIC's current program, EEPROM and CONFIG1.
The original upload.sh remains the PICkit 2 uploader.
HELP
        exit 0 ;;
    --setup) mode=setup ;;
    --info) mode=info ;;
    --read-config) mode=read-config ;;
    --hex-info|--verify)
        [[ $# == 2 ]] || die "Use: $1 file.hex"
        mode=${1#--}; hex_file=$2 ;;
    -*) die 'Unknown option; use --help.' ;;
    *) [[ $# == 1 ]] || die 'Pass one HEX file.'; hex_file=$1 ;;
esac
if [[ -z $hex_file && $# != 1 ]]; then die 'This option takes no extra arguments.'; fi
command -v docker >/dev/null || die 'Docker is required; see README.md.'
docker info >/dev/null 2>&1 || die 'Docker Engine is unavailable or access is denied.'
if [[ $mode == setup ]] || ! docker image inspect "$image" >/dev/null 2>&1; then
    docker build --tag "$image" "$project_dir/programmer-k150"
fi
[[ $mode != setup ]] || exit 0
container_args=(run --rm --network none --read-only --cap-drop ALL
    --security-opt no-new-privileges --tmpfs /tmp:rw,nosuid,nodev,size=16m)
if [[ -n $hex_file ]]; then
    [[ -f $hex_file && -r $hex_file && -s $hex_file ]] || die "Missing/empty HEX: $hex_file"
    hex_file=$(realpath -- "$hex_file")
    [[ ${hex_file,,} == *.hex && $hex_file != *,* ]] || die 'Use a .hex path without commas.'
    container_args+=(--mount "type=bind,source=$hex_file,target=/work/firmware.hex,readonly")
fi
if [[ $mode == hex-info ]]; then
    exec docker "${container_args[@]}" "$image" hex-info
fi
[[ -c $port ]] || die "No serial device at $port. Connect K150; check lsusb."
container_args+=(--device "$port:/dev/k150")
exec docker "${container_args[@]}" "$image" "$mode"
