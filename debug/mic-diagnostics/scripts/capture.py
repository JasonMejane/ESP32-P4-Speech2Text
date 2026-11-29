#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""capture.py [port]: resets the board (RTS), prints its console for 40 s, sends 'l' at 30 s and 'f' at 34 s.
Needs pyserial (IDF python)."""
import sys
import time

import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"

port = serial.Serial(PORT, 115200, timeout=0.1)
port.dtr = False; port.rts = True; time.sleep(0.2); port.rts = False
start = time.time()
sent = set()
while time.time() - start < 40:
    elapsed = time.time() - start
    if elapsed > 30 and "l" not in sent:
        port.write(b"l"); sent.add("l")
    if elapsed > 34 and "f" not in sent:
        port.write(b"f"); sent.add("f")
    data = port.read(512)
    if data:
        sys.stdout.write(data.decode(errors="replace")); sys.stdout.flush()
