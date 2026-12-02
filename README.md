# TinyCity for Pebble Time 2

A playable C port of [Chris Diana’s TinyCity](https://github.com/chrisdiana/TinyCity), targeting Pebble Time 2 (`emery`, 200 × 228). Runs entirely on the watch; no phone connection or JavaScript service is required.

![TinyCity title](screenshots/emery_title.png) ![TinyCity gameplay](screenshots/emery_city.png)

Get TinyCity from the [Pebble App Store](https://apps.repebble.com/7a8f58080cf540eabfa59e9f).

## Play

Select **New city**, then River, Island, Lake, or Random. You start in January 1900 with $10,000. Build a power plant and connect residential, commercial, and industrial zones. Adjacent buildings conduct power; power lines bridge gaps. Surround zones with roads: three perimeter road contacts enable road-dependent growth bonuses. Parks, schools, police, and fire stations help your town. The annual budget collects taxes and deducts maintenance each January.

- **Up / Down:** move left/right on the X axis, or up/down on the Y axis. Hold to repeat.
- **Hold Select:** switch movement axis; the bottom bar shows X or Y.
- **Select:** place the selected building or tool at the yellow cursor.
- **Back:** open the city menu for tools, budget/taxes, pause, advance one month, zoom, save, new city, help, or save and quit.
- **Back in a submenu:** return to the main city menu; press Back again to return to the city. The menu reopens on the last page and highlighted item (for example, Build / tools). Hold Back to exit; the city is saved on normal app exit.

A red mark on a building indicates missing power. Zones visibly develop as density increases. Fires can spread and leave rubble. Bulldozing a building leaves rubble; bulldoze again to clear it. Theme parks appear in the build menu starting in 1970 and skyscrapers starting in 2000; locked items are hidden. Milestones award bonuses in 1950, 1970, and 2000.

One simulation month passes every six seconds while the city is visible and running. Menus pause the simulation. There is no offline time progression. Zoom switches between original 1× pixels and readable 2× pixels, with a scrolling viewport over the full 48 × 48 map.

**Save city** or **Save and quit** writes a versioned, checksummed save on the watch. Choose **Load city** from the title menu on the next launch. Starting another city first saves the active one, but only one city save is retained. Saves use a Pebble-specific format and cannot import Thumby save files.

## Build and install

Requires the Pebble CLI and SDK (verified with pebble-tool 5.3.0 and SDK 4.44).

```sh
pebble build
pebble install --emulator emery
mkdir -p screenshots
pebble screenshot --no-open --emulator emery screenshots/emery_city.png
```

If `pebble` is not on PATH, use `~/.local/bin/pebble`.

- Installable package: `build/pebble-tinycity.pbw`
- Game UI: `src/c/main.c`
- Platform-independent simulation: `src/c/sim.c` and `sim.h`
- Converted original art and terrain: `src/c/assets.c` and `assets.h`

## Verification

Simulation tests exercise terrain, placement and funds, map edges, rubble, power connectivity and disconnection, growth, road influence, taxes, services, milestones, fires, deterministic RNG, and save-state validation. Run with AddressSanitizer and UndefinedBehaviorSanitizer:

```sh
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -g \
  tests/test_sim.c src/c/sim.c src/c/assets.c -o /tmp/tinycity-sim-test
/tmp/tinycity-sim-test
```

The real-button emulator playtest builds a power plant, three zones, and eleven road tiles; opens the budget; saves and quits; relaunches and loads the same town; opens help; and leaves the town paused. It overwrites the emulator’s city save:

```sh
python3 tools/emulator_smoke.py
```

The initial construction sequence costs $3,000 for power, $300 for zoning, and $110 for roads. The captured town may have advanced further during manual screenshot checks. Fresh screenshots are in [`screenshots/`](screenshots/). The latest build has also been installed on a physical Pebble Time 2; the automated playtest runs in the emulator.

The power flood-fill workspace is static rather than stack-allocated to fit Pebble’s small stack. The simulation’s largest audited stack frame is 344 bytes.

## Port differences and license

The original MicroPython game has been translated to C. The simulation rules, all building types, original sprites, terrain maps, disasters, services, milestones, and unlock years are retained. Controls, color rendering, menus, zoom, and persistent storage are adapted for Pebble. A deterministic xorshift RNG replaces MicroPython’s random generator, so runs are not seed-compatible. The budget intentionally fixes the upstream typo that counted residential population twice and omitted industrial population; taxes here include all three populations.

GPL version 3. See [LICENSE](LICENSE) and [UPSTREAM.md](UPSTREAM.md) for the original attribution and exact source revision. This port is not affiliated with the original author and comes without warranty.

The watch launcher icon is bundled in `resources/images/launcher_icon.png`, derived from the same buildings logo used on the title screen. Regenerate it with the Pebble tool’s Python environment (Pillow required):

```sh
~/.local/share/uv/tools/pebble-tool/bin/python tools/create_launcher_icon.py
```

## Publishing

See [PUBLISHING.md](PUBLISHING.md) for the prepared store assets, public source repository setup, and the exact Pebble App Store submission command. Version 1.1.1 is published. Future submissions update the existing listing using the same UUID.
