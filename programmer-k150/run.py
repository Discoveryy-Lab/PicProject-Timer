"""Fixed PIC16F887/K150 ZIF adapter with strict chip ID and fuse checks."""
import argparse
from pathlib import Path

from picpro.PicPro import ChipConfigEvent, PicPro, StageEvent, Target


def report(event):
    if isinstance(event, ChipConfigEvent):
        if event.device_id_mismatch:
            raise RuntimeError(
                f"Expected PIC16F887 (ID 0x2080), read 0x{event.config.chip_id:04X}. "
                "Check the chip and ZIF placement. No erase/write is allowed on a mismatched ID."
            )
        print(f"PIC16F887 identified: 0x{event.config.chip_id:04X}")
    elif isinstance(event, StageEvent):
        print(event.stage.value.replace("_", " "))


def show_config(config):
    print(f"Device ID: 0x{config.chip_id:04X}")
    print(f"CONFIG1: 0x{config.fuses[0]:04X}")
    print(f"CONFIG2: 0x{config.fuses[1]:04X}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["info", "read-config", "hex-info", "program", "verify"])
    parser.add_argument("--port", default="/dev/k150")
    parser.add_argument("--hex", type=Path, default=Path("/work/firmware.hex"))
    args = parser.parse_args()
    service = PicPro(on_event=report)
    target = Target(args.port, "16f887", False)  # ZIF socket; never ICSP.
    firmware = args.hex

    if args.command == "hex-info":
        data = service.inspect_hex("16f887", firmware)
        if data.unwritable_config_words():
            raise RuntimeError("K150 requires this PIC's CONFIG2 to be 0x3FFF; HEX is incompatible.")
        print(f"PIC16F887 HEX accepted; CONFIG1: 0x{data.fuse_data[0]:04X}; CONFIG2 must be 0x3FFF.")
        return

    info = service.programmer_info(args.port)
    print(f"Programmer model code: {info.firmware_version}; protocol: {info.protocol}")
    if info.firmware_version != 3:
        raise RuntimeError("Connected programmer did not identify as K150 (model code 3).")
    if args.command == "info":
        return
    if args.command == "read-config":
        show_config(service.read_config(target))
        return

    data = service.inspect_hex("16f887", firmware)
    if data.unwritable_config_words():
        raise RuntimeError("K150 cannot write the requested CONFIG2. No erase/write attempted.")
    if args.command == "program":
        result = service.program(target, firmware)
    else:
        result = service.verify(target, firmware)
    if not result.success:
        raise RuntimeError("Program/EEPROM verification failed. Do not treat this upload as successful.")

    config = service.read_config(target)
    show_config(config)
    if (config.fuses[0] & 0x3FFF) != (data.fuse_data[0] & 0x3FFF):
        raise RuntimeError("CONFIG1 readback does not match the HEX.")
    if (config.fuses[1] & 0x3FFF) != 0x3FFF:
        raise RuntimeError("CONFIG2 readback is not 0x3FFF, as required by this HEX.")
    print("SUCCESS: program memory, EEPROM and configuration words verified.")


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        raise SystemExit(f"K150 error: {error}") from None
