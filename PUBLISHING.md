# Publishing TinyCity

TinyCity **1.2.0** was published on December 5, 2026: [view the Pebble App Store listing](https://apps.repebble.com/7a8f58080cf540eabfa59e9f). The category is **Games** and the target is **Pebble Time 2** (`emery`). Its UUID is `fa4da88d-9adf-439f-8365-3aa4f8ad52fb`; keep that UUID for future updates so existing installs and saves continue to belong to the same app.

The listing artwork was updated on December 2, 2026 with the selected mixed-zone waterfront screenshot first and enlarged 80 × 80 / 144 × 144 buildings icons. The public developer name is **Chris Diana**. The expanded description and `screenshots/banner.png` were also published to this listing. This was a listing-only update; release 1.1.1 was retained.

## Version 1.2.0

Adds touch controls (on by default), a persistent touch toggle, and optional
background city simulation (off by default) at one game month per real minute.
Paused cities stay paused. Existing city saves migrate to checksummed save banks,
and reopening restores background progress safely. Pebble permits one background
app at a time. The store description was updated to explain both settings and background behavior.
The release was built and tested in Emery QEMU, and installed
successfully on a physical Pebble Time 2 for testing. Simulation, touch, power
connectivity, and save migration/failure tests passed with sanitizers enabled.

## Source repository

The public source repository is [chrisdiana/pebble-tinycity](https://github.com/chrisdiana/pebble-tinycity). Use this URL as the store listing's source link.

Push later source updates with:

```sh
git push origin main
```

The repository includes the original GPLv3 license and upstream attribution. `build/` and old development screenshots are ignored; source, current screenshots and store assets are committed.

## Prepared files

- App: `build/pebble-tinycity.pbw` (published version 1.2.0 with touch controls and optional background simulation).
- Description: `store/description.txt`.
- Release notes: `store/release-notes.txt`.
- Small icon: `resources/store/icon_80x80.png`.
- Large icon: `resources/store/icon_144x144.png`.
- Emery banner: `screenshots/banner.png` (720 × 320).
- Screenshots: the four `emery_` files listed in the upload command below (gameplay, build, budget and help; the title screen is excluded).

Screenshots have the exact 200 × 228 display size. The store permits up to five per platform. Icons use the same buildings artwork as the title and watch launcher.

## Submit using the CLI

Build and sign in from this directory:

```sh
pebble build
pebble login
```

The installed CLI also works through `~/.local/bin/pebble` if it is not on PATH. Review the description, icons and screenshots, then run the command below:

```sh
pebble publish --pbw build/pebble-tinycity.pbw \
  --non-interactive \
  --name TinyCity \
  --description "$(cat store/description.txt)" \
  --release-notes "$(cat store/release-notes.txt)" \
  --category games \
  --source https://github.com/chrisdiana/pebble-tinycity \
  --icon-small resources/store/icon_80x80.png \
  --icon-large resources/store/icon_144x144.png \
  --no-gif-all-platforms \
  --screenshots screenshots/emery_city.png \
    screenshots/emery_build.png screenshots/emery_budget.png screenshots/emery_help.png
```

This is a live upload: the current CLI creates a listed app with a published release immediately. There is no review queue. Omitting `--is-published` does not make this CLI version create a draft. Version 1.2.0 has already been published; use a new version for the next release.

## Submit using the Dashboard

For a new app, open the [Pebble Developer Dashboard](https://developer.repebble.com/dashboard), choose **New**, and upload the prepared PBW. TinyCity already has a listing, so use its existing dashboard entry and **New Release** for future versions. Use TinyCity as the name, Games as the category, the prepared description and notes, both icons, the four selected screenshots, and your public repository URL. Select the listing visibility and submit.

Use the Dashboard to edit listing text, icons and screenshots after creation. It can also change visibility to Unlisted or Hidden.

## Future releases

Keep the UUID, increment `version` in `package.json`, rebuild, test, update the release notes and commit the source. The CLI matches the UUID to the existing listing and uploads a new release. Each release version must be new. Refresh listing text and icons in the Dashboard; the CLI's creation flags do not edit those fields on an existing listing.

## Official references

- [Preparing a Submission](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/)
- [Publishing an App](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/)
