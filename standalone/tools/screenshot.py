#!/usr/bin/env python3
"""Save the meter's screen as a PNG: screenshot.py PORT OUT.png [KEY]

KEY is sent first (the demo build switches scenes on 1..9). Needs pyserial and pillow.
"""
import sys
import time

import serial
from PIL import Image

port, out, *key = sys.argv[1:]
with serial.Serial(port, 115200, timeout=5) as s:
    if key:
        s.write(key[0].encode())
        time.sleep(0.6)
    s.reset_input_buffer()
    s.write(b"s")
    while not (line := s.readline()).startswith(b"SHOT "):
        if not line:
            sys.exit("no answer")
    w, h = map(int, line.split()[1:3])
    raw = s.read(w * h * 2)
    if len(raw) != w * h * 2:
        sys.exit("incomplete picture, try again")
img = Image.new("RGB", (w, h))
img.putdata([((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)
             for v in (raw[i] | raw[i + 1] << 8 for i in range(0, len(raw), 2))])
img.save(out)
