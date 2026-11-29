#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""boot.py [port]: resets the board (RTS) and prints its console for 15 s. Needs pyserial (IDF python)."""
import sys
import time

import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
CAPTURE_S = 15

port = serial.Serial(PORT, 115200, timeout=0.1)
port.dtr = False; port.rts = True; time.sleep(0.2); port.rts = False
port.close(); time.sleep(0.5)
port = serial.Serial(PORT, 115200, timeout=0.1)
start = time.time()
while time.time() - start < CAPTURE_S:
    data = port.read(512)
    if data: sys.stdout.write(data.decode(errors="replace")); sys.stdout.flush()
