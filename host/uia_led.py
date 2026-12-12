#!/usr/bin/env python3
"""UIAPduino エージェント状態 LED を HID feature report で制御する CLI。

使い方:
    uia-led working | done | attention | error | off
    uia-led status
"""
import argparse
import sys

import hid

VID = 0x1209
PID = 0xD003
REPORT_ID = 0xAA
REPORT_LEN = 8  # ID 1 byte + payload 7 bytes。firmware/usb_config.h と一致させる

STATES = {"off": 0, "working": 1, "done": 2, "attention": 3, "error": 4}
NAMES = {v: k for k, v in STATES.items()}


def open_device() -> "hid.device":
    dev = hid.device()
    dev.open(VID, PID)
    return dev


def set_state(state: int) -> None:
    dev = open_device()
    try:
        payload = bytearray(REPORT_LEN)
        payload[0] = REPORT_ID
        payload[1] = state
        if dev.send_feature_report(bytes(payload)) < 0:
            raise OSError("send_feature_report failed")
    finally:
        dev.close()


def get_state() -> int:
    dev = open_device()
    try:
        data = dev.get_feature_report(REPORT_ID, REPORT_LEN)
    finally:
        dev.close()
    if len(data) < 2:
        raise OSError("get_feature_report returned too little data")
    return data[1]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("command", choices=[*STATES, "status"])
    parser.add_argument("--quiet", action="store_true", help="デバイス未接続でもエラー終了しない（フック用）")
    args = parser.parse_args()

    try:
        if args.command == "status":
            print(NAMES.get(get_state(), "unknown"))
        else:
            set_state(STATES[args.command])
    except (OSError, ValueError) as e:
        if args.quiet:
            return 0
        print(f"uia_led: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
