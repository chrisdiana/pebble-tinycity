#!/usr/bin/env python3
"""Create the Pebble launcher icon from the title screen's buildings logo."""
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
logo = Image.open(root / 'resources/images/title_logo.png').convert('L')
# Preserve the complete silhouette and its aspect ratio in the launcher slot.
logo.thumbnail((25, 25), Image.Resampling.NEAREST)
logo = logo.point(lambda value: 255 if value >= 128 else 0, mode='1')
icon = Image.new('1', (25, 25), 0)
icon.paste(logo, ((25 - logo.width) // 2, (25 - logo.height) // 2))
output = root / 'resources/images/launcher_icon.png'
output.parent.mkdir(parents=True, exist_ok=True)
icon.save(output)
print(output)
