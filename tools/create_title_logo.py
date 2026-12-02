#!/usr/bin/env python3
"""Pack the supplied black/white buildings logo for the title-screen renderer."""
from pathlib import Path
from PIL import Image
root = Path(__file__).resolve().parents[1]
im = Image.open(root / 'resources/images/title_logo.png').convert('RGB')
w, h = im.size
bits = [0] * (w * ((h + 7) // 8))
for y in range(h):
    for x in range(w):
        if im.getpixel((x, y))[0] >= 128:
            bits[x + (y // 8) * w] |= 1 << (y % 8)
(root / 'src/c/title_logo.h').write_text(
    '// Generated from the supplied buildings logo by tools/create_title_logo.py.\n'
    '#pragma once\n#include "assets.h"\n'
    'static const uint8_t title_logo_bits[] = {' + ','.join(map(str, bits)) + '};\n'
    f'static const TcSprite title_logo = {{{w}, {h}, title_logo_bits}};\n')
