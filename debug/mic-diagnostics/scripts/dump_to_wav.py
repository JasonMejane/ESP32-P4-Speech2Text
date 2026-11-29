#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Decode a 'DUMP' serial log (R = raw 32-bit I2S slots, P = pipeline int16 PCM) to WAVs, a plot and stats.
Usage: dump_to_wav.py <log> [out_dir, default ./out]   (needs numpy; matplotlib optional)"""
import base64
import os
import sys
import wave

import numpy as np

BIG = 1 << 22


def parse_log(path):
    raw, pcm, rate, count = bytearray(), bytearray(), 16000, None
    with open(path, errors="replace") as log:
        for line in log:
            at = line.find("DUMP ")
            if at < 0:
                continue
            fields = line[at:].split()
            if fields[1] == "BEGIN":
                raw.clear(); pcm.clear()
                info = dict(field.split("=") for field in fields[2:])
                rate, count = int(info["rate"]), int(info["n"])
            elif fields[1] == "R" and len(fields) > 2:
                raw += base64.b64decode(fields[2])
            elif fields[1] == "P" and len(fields) > 2:
                pcm += base64.b64decode(fields[2])
    if count is None:
        sys.exit("no DUMP BEGIN in " + path)
    slots = np.frombuffer(bytes(raw), dtype="<i4")
    samples = np.frombuffer(bytes(pcm), dtype="<i2")
    if len(slots) != count or len(samples) != count:
        print(f"WARNING: n={count} but got raw={len(slots)} pcm={len(samples)} (lost lines?)")
    return rate, slots, samples


def write_wav(path, rate, samples):
    with wave.open(path, "wb") as out:
        out.setnchannels(1); out.setsampwidth(2); out.setframerate(rate)
        out.writeframes(samples.astype("<i2").tobytes())


def print_stats(slots, raw, pcm):
    jumps = np.abs(np.diff(raw.astype(np.int64)))
    low = slots & 0xFF
    print(f"raw n={len(raw)} mean={raw.mean():.1f} min={raw.min()} max={raw.max()} std={raw.std():.1f}")
    print(f"raw |x|>2^22: {np.count_nonzero(np.abs(raw) > BIG)}  at full scale (>=2^23-1 or -2^23): "
          f"{np.count_nonzero((raw >= (1 << 23) - 1) | (raw <= -(1 << 23)))}")
    print(f"raw jumps |x[i+1]-x[i]|>2^22: {np.count_nonzero(jumps > BIG)}  max jump={jumps.max() if len(jumps) else 0}")
    print(f"slot low byte !=0: {np.count_nonzero(low)}  distinct low bytes: {sorted(set(low.tolist()))[:8]}")
    print(f"raw LSB set fraction: {np.mean(raw & 1):.3f}  bit-hist (bits 0..23 set fraction): "
          + " ".join(f"{np.mean((raw >> bit) & 1):.2f}" for bit in range(24)))
    print(f"pcm n={len(pcm)} mean={pcm.mean():.1f} min={pcm.min()} max={pcm.max()} "
          f"clipped={np.count_nonzero(np.abs(pcm.astype(np.int32)) >= 32767)}")


def plot(path, rate, raw, pcm):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib missing: plot skipped")
        return
    time = np.arange(len(raw)) / rate
    big = np.abs(raw) > BIG
    peak = int(np.argmax(np.abs(raw)))
    window = slice(max(0, peak - rate // 50), min(len(raw), peak + rate // 50))  # +-20 ms
    figure, axes = plt.subplots(4, 1, figsize=(14, 14))
    axes[0].plot(time, raw, lw=0.4); axes[0].plot(time[big], raw[big], "r.", ms=2)
    axes[0].set_title(f"raw 24-bit ({np.count_nonzero(big)} samples |x|>2^22 in red)"); axes[0].set_xlabel("s")
    axes[1].plot(time[window], raw[window], ".-", lw=0.6, ms=3)
    axes[1].plot(time[window][big[window]], raw[window][big[window]], "r.", ms=5)
    axes[1].set_title(f"zoom +-20 ms around the largest |sample| (index {peak}, {raw[peak]})"); axes[1].set_xlabel("s")
    axes[2].hist(raw, bins=256, log=True); axes[2].set_title("raw value histogram (log)")
    axes[3].plot(np.arange(len(pcm)) / rate, pcm, lw=0.4); axes[3].set_title("pipeline PCM int16")
    figure.tight_layout(); figure.savefig(path, dpi=100)
    print("wrote", path)


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    out_dir = sys.argv[2] if len(sys.argv) == 3 else "out"
    os.makedirs(out_dir, exist_ok=True)
    rate, slots, pcm = parse_log(sys.argv[1])
    raw = slots >> 8
    print_stats(slots, raw, pcm)
    write_wav(os.path.join(out_dir, "raw.wav"), rate, raw >> 8)
    write_wav(os.path.join(out_dir, "pcm.wav"), rate, pcm)
    print("wrote", os.path.join(out_dir, "raw.wav"), os.path.join(out_dir, "pcm.wav"))
    plot(os.path.join(out_dir, "plot.png"), rate, raw, pcm)


if __name__ == "__main__":
    main()
