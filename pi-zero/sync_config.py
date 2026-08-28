#!/usr/bin/env python3
"""Synchronizace času a rozvrhu z YAML do RP2350 přes CDC."""

import sys
import time
from pathlib import Path

import serial
import yaml


def send_line(ser: serial.Serial, line: str) -> None:
    ser.write((line + "\n").encode("utf-8"))
    ser.flush()
    deadline = time.time() + 2
    while time.time() < deadline:
        resp = ser.readline().decode("utf-8", errors="ignore").strip()
        if resp:
            print(resp)
            if resp.startswith("ERR"):
                raise RuntimeError(resp)


def main() -> int:
    cfg_path = Path(__file__).with_name("schedule.yaml")
    with open(cfg_path, encoding="utf-8") as f:
        sched = yaml.safe_load(f)

    port = sched.get("cdc_port", "/dev/ttyACM0")
    ser = serial.Serial(port, 115200, timeout=2)

    send_line(ser, f"TIME {int(time.time())}")

    cal = sched.get("calibration", {})
    if "wind_up_count" in cal:
        send_line(ser, f"WINDUP {cal['wind_up_count']}")
    if "strike_interval_ms" in cal:
        send_line(ser, f"INTERVAL {cal['strike_interval_ms']}")
    if "pulse_ms" in cal:
        send_line(ser, f"PULSE {cal['pulse_ms']}")
    if "record_duration_ms" in cal:
        send_line(ser, f"RECORD {cal['record_duration_ms']}")

    send_line(ser, "CLEAR")
    for entry in sched.get("schedule", []):
        send_line(ser, f"ADD {entry['time']} {entry['pattern']}")

    send_line(ser, "SAVE")
    send_line(ser, "STATUS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
