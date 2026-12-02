#!/usr/bin/env python3
"""Generate store icons from the same buildings logo as the watch UI."""
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
logo = Image.open(root / 'resources/images/title_logo.png').convert('RGB')
out = root / 'resources/store'
out.mkdir(parents=True, exist_ok=True)
for size in (80, 144):
    # thumbnail() never enlarges images; explicitly scale this small pixel logo.
    margin = max(4, size // 18)
    extent = size - 2 * margin
    scale = min(extent / logo.width, extent / logo.height)
    art = logo.resize((round(logo.width * scale), round(logo.height * scale)),
                      Image.Resampling.NEAREST)
    icon = Image.new('RGB', (size, size), 'black')
    icon.paste(art, ((size - art.width) // 2, (size - art.height) // 2))
    path = out / f'icon_{size}x{size}.png'
    icon.save(path)
    print(path)
