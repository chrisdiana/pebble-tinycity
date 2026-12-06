#!/usr/bin/env python3
"""Send real touch input to an Emery emulator started with --vnc.
Uses VNC pointer events; HMP mouse_move only supplies relative axes.
"""
import argparse
import json
from pathlib import Path
import socket
import struct
import tempfile
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('gesture', choices=('tap', 'drag'))
parser.add_argument('coordinates', type=int, nargs='+')
args = parser.parse_args()
if len(args.coordinates) != (2 if args.gesture == 'tap' else 4):
    parser.error('tap needs x y; drag needs x1 y1 x2 y2')
for i, value in enumerate(args.coordinates):
    if value < 0 or value > (199 if i % 2 == 0 else 227):
        parser.error('Touch coordinates must be inside the 200x228 display')
info = json.loads((Path(tempfile.gettempdir()) / 'pb-emulator.json').read_text())
if not info['emery']['4.44']['qemu'].get('vnc'):
    parser.error('Start the emulator with pebble install --emulator emery --vnc')
with socket.create_connection(('127.0.0.1', 5901), timeout=3) as sock:
    def read(count):
        data = b''
        while len(data) < count:
            chunk = sock.recv(count - len(data))
            if not chunk:
                raise RuntimeError('Emulator VNC connection closed')
            data += chunk
        return data
    version = read(12)
    if version != b'RFB 003.008\n':
        raise RuntimeError(f'Unsupported VNC protocol: {version!r}')
    sock.sendall(version)
    types = read(read(1)[0])
    if 1 not in types:
        raise RuntimeError('Local emulator requires unsupported VNC authentication')
    sock.sendall(b'\x01')
    if read(4) != b'\x00' * 4:
        raise RuntimeError('VNC connection failed')
    sock.sendall(b'\x01')
    init = read(24)
    width, height = struct.unpack('>HH', init[:4])
    read(struct.unpack('>I', init[20:])[0])
    # Negotiate QEMU's absolute-pointer mode before sending pointer events.
    sock.sendall(struct.pack('>BBHi', 2, 0, 1, -257))
    update = read(4)
    if update[0] != 0 or struct.unpack('>H', update[2:])[0] != 1:
        raise RuntimeError('Missing VNC pointer mode acknowledgement')
    rectangle = read(12)
    if struct.unpack('>i', rectangle[8:])[0] != -257 or struct.unpack('>H', rectangle[:2])[0] != 1:
        raise RuntimeError('Emulator did not select an absolute touch pointer')
    def pointer(mask, x, y):
        sock.sendall(struct.pack('>BBHH', 5, mask,
            round(x * (width - 1) / 199), round(y * (height - 1) / 227)))
    x, y = args.coordinates[:2]
    pointer(0, x, y)
    pointer(1, x, y)
    time.sleep(.15)
    if args.gesture == 'drag':
        end_x, end_y = args.coordinates[2:]
        for step in range(1, 9):
            x_step = round(x + (end_x - x) * step / 8)
            y_step = round(y + (end_y - y) * step / 8)
            pointer(1, x_step, y_step)
            time.sleep(.06)
        x, y = end_x, end_y
    pointer(0, x, y)
    time.sleep(.15)
