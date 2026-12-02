# Screenshots

Current images are direct, unframed 200 × 228 captures from the Emery emulator. Filenames start with `emery_` so `pebble publish` assigns them to Pebble Time 2.

The five store images are:

1. `emery_title.png` — current buildings logo, TinyCity title and tagline.
2. `emery_city.png` — a playable town with power, zones and roads.
3. `emery_build.png` — the build menu, with locked buildings hidden.
4. `emery_budget.png` — tax and budget controls.
5. `emery_help.png` — button controls and gameplay tips.

`emery_loaded.png` and `emery_menu.png` are additional verification images, not part of the five-image store upload.

Run `python3 tools/emulator_smoke.py` from the project root to refresh the title, city, build menu, budget, help and loaded-city captures. It creates a new emulator town and replaces the emulator's saved city. No physical watch is touched.

Old development captures are retained locally in the ignored `archive/` directory.
