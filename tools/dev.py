#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Momentum-Felucca: drives a teensymm_dev build over USB serial (main.cpp devSerial).
    python tools/dev.py COM7 t1 h3 e0:4 p0 shot:screen.png cpu w500
  tN / hN   tap / hold button N (1..8 B1..B8, 9 VOL UP, 10 VOL DOWN)
  eE:C      turn encoder E (0 TL 1 TR 2 BL 3 BR) by C counts (4 a detent)
  pE / PE   push / hold-push encoder E          wMS   wait
  shot:F    the screen to F (PNG)               cpu   the render's load
  nor       the flash store's self-test         leds  the LED bytes (bit n = B(n+1))
  reboot    restart, wait for the port again"""
import sys, time, serial
from PIL import Image

def shot(s, name):
    s.reset_input_buffer()
    s.write(b'S')
    hdr = s.read(2)
    data = b''
    while len(data) < 320 * 240 * 2:
        chunk = s.read(320 * 240 * 2 - len(data))
        if not chunk:
            break
        data += chunk
    if hdr != b'FB' or len(data) != 320 * 240 * 2:
        print('no frame', hdr, len(data)); return
    im = Image.new('RGB', (320, 240))
    px = im.load()
    for i in range(320 * 240):
        c = data[2 * i] | data[2 * i + 1] << 8
        px[i % 320, i // 320] = (((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31)
    im.save(name)

def main():
    s = serial.Serial(sys.argv[1], 115200, timeout=3)
    try:
        s.set_buffer_size(rx_size=1 << 20, tx_size=4096)
    except Exception:
        pass
    time.sleep(0.2)
    for a in sys.argv[2:]:
        if a[0] in 'th':
            s.write(bytes([ord('T' if a[0] == 't' else 'H'), int(a[1:]) - 1])); time.sleep(0.25 if a[0] == 't' else 0.9)
        elif a[0] == 'e':
            e, c = a[1:].split(':'); c = int(c)
            while c:
                k = max(-127, min(127, c)); s.write(bytes([ord('E'), int(e), k & 0xFF])); c -= k; time.sleep(0.05)
            time.sleep(0.1)
        elif a[0] in 'pP':
            s.write(bytes([ord('P' if a[0] == 'p' else 'Q'), int(a[1:])])); time.sleep(0.2)
        elif a[0] == 'w':
            time.sleep(int(a[1:]) / 1000)
        elif a.startswith('shot:'):
            time.sleep(0.1); shot(s, a[5:])
        elif a in ('cpu', 'nor', 'leds'):
            s.reset_input_buffer(); s.write({'cpu': b'C', 'nor': b'N', 'leds': b'L'}[a]); print(s.readline().decode().strip())
        elif a == 'reboot':
            s.write(b'R'); s.close(); time.sleep(2)
            for _ in range(40):
                try:
                    s = serial.Serial(sys.argv[1], 115200, timeout=3); break
                except serial.SerialException:
                    time.sleep(0.5)
            try:
                s.set_buffer_size(rx_size=1 << 20, tx_size=4096)
            except Exception:
                pass
            time.sleep(2)

main()
