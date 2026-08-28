#!/usr/bin/env python3
"""Daemon: poslouchá CDC eventy z Kaplicka a nahrává WAV sekvence."""

import json
import re
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

import serial
import yaml

SEQ_START = re.compile(
    r"EVENT SEQUENCE_START (\d+) (\d+) (\w+) (\d+)"
)
SEQ_STRIKE = re.compile(r"EVENT STRIKE (\d+) (\d+) (\d+)")
SEQ_DONE = re.compile(r"EVENT SEQUENCE_DONE (\d+) (\d+)")


def load_config(path: Path) -> dict:
    with open(path, encoding="utf-8") as f:
        return yaml.safe_load(f)


def format_filename(ts: int, pattern: str, seq_id: int) -> str:
    dt = datetime.fromtimestamp(ts)
    return dt.strftime(f"%Y%m%d_%H%M%S_{pattern}_{seq_id:04d}.wav")


def record_wav(cfg: dict, outfile: Path, duration_ms: int) -> None:
    secs = max(1, duration_ms // 1000)
    cmd = [
        "arecord",
        "-D", cfg["alsa_device"],
        "-f", "S16_LE",
        "-r", str(cfg.get("sample_rate", 16000)),
        "-c", "1",
        "-d", str(secs),
        str(outfile),
    ]
    subprocess.run(cmd, check=True)


def main() -> int:
    cfg_path = Path(__file__).with_name("config.yaml")
    cfg = load_config(cfg_path)
    record_dir = Path(cfg["record_dir"])
    record_dir.mkdir(parents=True, exist_ok=True)

    port = cfg["cdc_port"]
    print(f"Opening {port}...", flush=True)

    while True:
        try:
            ser = serial.Serial(port, 115200, timeout=1)
            break
        except serial.SerialException as e:
            print(f"Waiting for {port}: {e}", flush=True)
            time.sleep(2)

    current = None

    for line in ser:
        line = line.decode("utf-8", errors="ignore").strip()
        if not line:
            continue
        print(line, flush=True)

        m = SEQ_START.match(line)
        if m:
            ts, seq_id, pattern, duration_ms = m.groups()
            ts_i = int(ts)
            seq_i = int(seq_id)
            dur = int(duration_ms)
            wav = record_dir / format_filename(ts_i, pattern, seq_i)
            current = {
                "ts": ts_i,
                "seq_id": seq_i,
                "pattern": pattern,
                "strikes": [],
                "wav": wav,
            }
            try:
                record_wav(cfg, wav, dur)
            except subprocess.CalledProcessError as e:
                print(f"arecord failed: {e}", file=sys.stderr)
            continue

        m = SEQ_STRIKE.match(line)
        if m and current:
            current["strikes"].append({"n": int(m.group(3))})
            continue

        m = SEQ_DONE.match(line)
        if m and current:
            sidecar = current["wav"].with_suffix(current["wav"].suffix + ".json")
            with open(sidecar, "w", encoding="utf-8") as f:
                json.dump(current, f, indent=2)
            current = None


if __name__ == "__main__":
    sys.exit(main())
