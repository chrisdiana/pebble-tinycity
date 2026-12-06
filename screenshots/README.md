# Screenshots

Current images are direct, unframed 200 × 228 captures from the Emery emulator. Filenames start with `emery_` so the publisher assigns them to Pebble Time 2.

The four published store images, in order, are:

1. `emery_city.png` — the selected mixed-zone waterfront view: clustered residential, commercial and industrial zones, developed buildings, roads and a park.
2. `emery_build.png` — the build menu, with locked buildings hidden.
3. `emery_budget.png` — tax and budget controls.
4. `emery_help.png` — button controls and gameplay tips.

`banner.png` is the published 720 × 320 Emery listing banner. It is separate from the four display-size screenshots.

`emery_title.png`, `emery_loaded.png` and `emery_menu.png` are additional title/verification images, excluded from the store upload.

## Reproduce the selected first image

```sh
python3 tools/capture_showcase.py --mixed-zones --zoom 2 --x 25 --y 28 \
  --output screenshots/emery_city_mixed_zones_candidate.png
```

This builds a separate emulator-only preview app with its own UUID. The town is constructed with the real placement and simulation code, the normal starting funds, and natural zone growth. It then rezones a compact district to show the R/C/I labels next to developed buildings and a park. The capture uses the release renderer. No store upload occurs.

The preview script requires a host C compiler and the Pebble CLI/SDK. Its temporary build stays outside the release project. Review the candidate before copying it to `emery_city.png`.

`python3 tools/emulator_smoke.py` refreshes the simpler test town and the title/build/budget/help/loaded-city captures. It replaces the emulator's saved release-app city and overwrites `emery_city.png`; restore the selected showcase image after running it. No physical watch is touched.

Old development captures are retained locally in the ignored `archive/` directory. Other `*_candidate.png` files are local alternatives, excluded from the current listing.

Touch development captures are in `testing/touch/`. They verify the default-on setting, persistent off/on behavior, gesture input, menu scrolling and help layout; they are not part of the published artwork.

Background development captures are in `testing/background/`: default-off settings, enabled settings, and the city restored after background simulation. These are verification images, separate from the published artwork.
