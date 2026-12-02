# TinyCity source and license

This is a Pebble Time 2 adaptation of [TinyCity](https://github.com/chrisdiana/TinyCity) by Chris Diana, inspired by jhhoward's MicroCity. TinyCity is released under the GNU General Public License version 3; the full license is in `LICENSE`. This port is distributed under that license as well, without warranty.

Upstream revision: `6c3a7337788655b5984c10907a7f2ffe9b3d7d94`.

Modified for Pebble on December 1, 2026. The MicroPython game has been adapted to a C simulation and a native Pebble interface. The controls and layout have been redesigned for the watch's buttons and 200 × 228 screen.

`src/c/assets.c` preserves the original packed, monochrome sprite pixels and the three 48 × 48 terrain maps from upstream `src/data.py`. The Pebble renderer can color the pixels and scale them without replacing the original art.

To regenerate those assets from an upstream checkout:

```sh
python3 tools/convert_assets.py ../tinycity-upstream
```

`tools/convert_assets.py` requires only Python 3's standard library. The generated assets use no Pebble dependencies and can also be linked into host simulation tests.
