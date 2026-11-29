#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""dump_capture.py <label> <delay_s> [--port PORT] [--out DIR] [--decoder PYTHON]
Waits delay_s, sends 'r', saves the log until DUMP END to DIR/dump_<label>.log, then decodes it into DIR/<label>/
with dump_to_wav.py (next to this script) run by PYTHON (numpy, matplotlib). Run with the IDF python env (pyserial).
Never toggles DTR/RTS, so the board is not reset."""
import argparse
import subprocess
import sys
import time
from pathlib import Path

import serial

DECODER = Path(__file__).resolve().parent / "dump_to_wav.py"
TIMEOUT_S = 30


def parse_args():
    parser = argparse.ArgumentParser(usage=__doc__)
    parser.add_argument("label")
    parser.add_argument("delay", type=float)
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--out", default="out")
    parser.add_argument("--decoder", default="/usr/bin/python3", help="a python with numpy and matplotlib")
    return parser.parse_args()


def open_port(name):
    port = serial.Serial()
    port.port, port.baudrate, port.timeout = name, 115200, 0.2
    port.dsrdtr = port.rtscts = False
    port.dtr = port.rts = False  # set before open(): pyserial applies them on open, so no toggle
    port.open()
    return port


def read_until_end(port, log):
    deadline = time.monotonic() + TIMEOUT_S
    pending = b""
    while time.monotonic() < deadline:
        pending += port.read(4096)
        lines = pending.split(b"\n")
        pending = lines.pop()
        for line in lines:
            log.write(line + b"\n")
            text = line.decode(errors="replace")
            if "DUMP" in text and not text.lstrip().startswith(("DUMP R", "DUMP P")):
                print(text.strip())
            if "DUMP END" in text:
                return True
    return False


def main():
    args = parse_args()
    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    log_path = out_dir / f"dump_{args.label}.log"
    port = open_port(args.port)
    print(f"speak in {args.delay:.0f} s ... (capture 3 s after 'r')")
    time.sleep(args.delay)
    port.reset_input_buffer()
    port.write(b"r")
    print("sent 'r'")
    with open(log_path, "wb") as log:
        done = read_until_end(port, log)
    port.close()
    print("saved", log_path)
    if not done:
        sys.exit("timeout: no DUMP END")
    subprocess.run([args.decoder, "-I", str(DECODER), str(log_path), str(out_dir / args.label)], check=True)


if __name__ == "__main__":
    main()
