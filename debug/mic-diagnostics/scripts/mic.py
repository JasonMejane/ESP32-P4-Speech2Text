#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""mic.py [port]: resets the board (RTS), prints its console for 36 s and sends 'l' on a schedule, marked
"### <s> <label>": silent at 13 and 14 s, speech at 20 and 23 s, clap at 29 and 33 s. Needs pyserial (IDF python)."""
import sys
import time

import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"

port = serial.Serial(PORT, 115200, timeout=0.1)
port.dtr = False; port.rts = True; time.sleep(0.2); port.rts = False
port.close(); time.sleep(0.5)
port = serial.Serial(PORT, 115200, timeout=0.1)
schedule = [(13, "silent"), (14, "silent"), (20, "speech"), (23, "speech"), (29, "clap"), (33, "clap")]
start = time.time()
while time.time() - start < 36:
    elapsed = time.time() - start
    if schedule and elapsed > schedule[0][0]:
        label = schedule.pop(0)[1]
        print(f"\n### {elapsed:.0f}s {label}"); port.write(b"l")
    data = port.read(512)
    if data: sys.stdout.write(data.decode(errors="replace")); sys.stdout.flush()
