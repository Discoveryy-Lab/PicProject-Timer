#!/usr/bin/env bash
# PICkit 2 / PIC16F887 only. Target must have an external regulated 5 V supply.
set -euo pipefail

project_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
image='discovery-pictimer-pk2cmd:1'

die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

usage() {
    cat <<'HELP'
PicTimer -- Docker-based PICkit 2 programmer for PIC16F887

  ./upload.sh --build             Build the local programmer image (internet needed)
  ./upload.sh --tool-help         Show the underlying pk2cmd help (no USB needed)
  ./upload.sh --detect            Detect the connected PIC; do not erase/write it
  ./upload.sh path/to/timer.hex   Program, verify, then release reset
  ./upload.sh --verify file.hex   Compare PIC memory with HEX; do not erase/write
  ./upload.sh --help              Show this help

Requires native Linux Docker Engine and one USB PICkit 2 (04d8:0033).
Use an external regulated 5 V target supply, with common ground and ICSP VDD
connected for voltage sensing. This wrapper always uses external-power mode.
Uploading replaces the PIC's current program, EEPROM, ID and configuration data.
Detection/verification can reset the target. See README.md before wiring.
HELP
}

mode=upload
hex_file=''
case "${1:---help}" in
    --help|-h) usage; exit 0 ;;
    --build) mode=build ;;
    --tool-help) mode=tool-help ;;
    --detect) mode=detect ;;
    --verify)
        [[ $# == 2 ]] || die 'Use: ./upload.sh --verify file.hex'
        mode=verify
        hex_file=$2
        ;;
    -*) die "Unknown option: $1. Use --help." ;;
    *) [[ $# == 1 ]] || die 'Pass one HEX file. Use --help.'; hex_file=$1 ;;
esac
if [[ $mode != upload && $mode != verify && $# != 1 ]]; then
    die 'This option takes no additional arguments.'
fi

command -v docker >/dev/null || die 'Docker is missing. See README.md.'
docker info >/dev/null 2>&1 || die 'Docker Engine is unavailable or access is denied. See README.md.'
if [[ $mode == build ]]; then
    exec docker build --tag "$image" "$project_dir/programmer"
fi
docker image inspect "$image" >/dev/null 2>&1 || die 'Run ./upload.sh --build first.'

container_args=(run --rm --network none --read-only --cap-drop ALL
    --security-opt no-new-privileges --tmpfs /tmp:rw,nosuid,nodev,size=8m)
if [[ $mode == tool-help ]]; then
    exec docker "${container_args[@]}" "$image" '-?'
fi

if [[ -n $hex_file ]]; then
    [[ -f $hex_file && -r $hex_file && -s $hex_file ]] || die "HEX file is missing, empty or unreadable: $hex_file"
    [[ ${hex_file,,} == *.hex ]] || die 'Expected a .hex file from ./build.sh.'
    hex_file=$(realpath -- "$hex_file")
    [[ $hex_file != *,* ]] || die 'Move the HEX file to a path without commas (Docker mount syntax).'
fi

# Find the current USB node each time, so reconnecting does not require editing
# a bus/device number. Expose only this programmer, not the entire USB bus.
usb_nodes=()
for usb_dir in /sys/bus/usb/devices/*; do
    [[ -r "$usb_dir/idVendor" && -r "$usb_dir/idProduct" ]] || continue
    read -r vendor < "$usb_dir/idVendor"
    read -r product < "$usb_dir/idProduct"
    [[ $vendor == 04d8 && $product == 0033 ]] || continue
    read -r bus < "$usb_dir/busnum"
    read -r device < "$usb_dir/devnum"
    printf -v usb_node '/dev/bus/usb/%03d/%03d' "$((10#$bus))" "$((10#$device))"
    [[ -c $usb_node ]] && usb_nodes+=("$usb_node")
done
[[ ${#usb_nodes[@]} != 0 ]] || die 'No USB PICkit 2 found (04d8:0033). Connect it, then retry.'
[[ ${#usb_nodes[@]} == 1 ]] || die 'More than one PICkit 2 found. Leave only the intended programmer connected.'
container_args+=(--device "${usb_nodes[0]}")

# -W forbids powering the board from PICkit 2. -R releases MCLR afterwards.
printf 'Detecting target using external power...\n'
if probe_output=$(docker "${container_args[@]}" "$image" -W -P -R 2>&1); then
    printf '%s\n' "$probe_output"
else
    printf '%s\n' "$probe_output" >&2
    die 'Detection failed. Check external 5 V power, ICSP wiring and USB access.'
fi
[[ $probe_output == *'Auto-Detect: Found part PIC16F887.'* ]] || die 'Target is not PIC16F887. No programming attempted.'
[[ $mode != detect ]] || exit 0

container_args+=(--mount "type=bind,source=$hex_file,target=/work/firmware.hex,readonly")
if [[ $mode == verify ]]; then
    exec docker "${container_args[@]}" "$image" -W -PPIC16F887 -F/work/firmware.hex -Y -R
fi
printf 'Programming and verifying PIC16F887 from: %s\n' "$hex_file"
exec docker "${container_args[@]}" "$image" -W -PPIC16F887 -F/work/firmware.hex -M -Y -R
