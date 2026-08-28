#!/usr/bin/env python3
"""Analýza WAV – detekce úderů a návrh WINDUP / INTERVAL."""

import sys
import wave
from pathlib import Path

import numpy as np


def load_mono(path: Path) -> tuple[np.ndarray, int]:
    with wave.open(str(path), "rb") as w:
        rate = w.getframerate()
        frames = w.readframes(w.getnframes())
        data = np.frombuffer(frames, dtype=np.int16).astype(np.float32)
        if w.getnchannels() > 1:
            data = data.reshape(-1, w.getnchannels())[:, 0]
    return data, rate


def detect_onsets(data: np.ndarray, rate: int, hop: int = 256) -> list[float]:
    onsets = []
    prev = 0.0
    threshold = np.max(np.abs(data)) * 0.25 + 1e-6
    for i in range(0, len(data) - hop, hop):
        chunk = data[i : i + hop]
        energy = float(np.sqrt(np.mean(chunk * chunk)))
        if energy > threshold and prev <= threshold:
            onsets.append(i / rate)
        prev = energy
    return onsets


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: calibrate.py recording.wav")
        return 1

    path = Path(sys.argv[1])
    data, rate = load_mono(path)
    onsets = detect_onsets(data, rate)

    print(f"File: {path}")
    print(f"Detected {len(onsets)} strikes")
    if onsets:
        print(f"First strike at {onsets[0]:.2f}s")
        if len(onsets) >= 2:
            intervals = [(onsets[i + 1] - onsets[i]) * 1000 for i in range(len(onsets) - 1)]
            mean_iv = sum(intervals) / len(intervals)
            print(f"Intervals ms: {[round(x) for x in intervals]}")
            print(f"Mean interval: {mean_iv:.0f} ms")
            if mean_iv > 0:
                suggest = int(3000 * 3000 / mean_iv) if mean_iv < 2500 else int(mean_iv)
                print(f"Suggest INTERVAL {suggest} for ~3000ms target (TEST uses 1000ms)")
    else:
        print("No strikes detected – check mic gain / wind-up")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
