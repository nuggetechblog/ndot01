# NDOT-01

![NDOT-01 preview](preview.png)

Disclaimer: This watchface was developed entirely by Muse. The user is solely responsible for providing direction and guidance.

A Nothing-inspired watchface for the Pebble 2 Duo (`flint`, 144x168, black &
white): NDot-style dot-matrix numerals and a configurable Glyph strip. It
also builds for the other 144x168 rectangular Pebbles with health
tracking: basalt and diorite. (Aplite is not supported: it has no health
service, which the steps/activity/sleep modes need.)

> Unofficial fan project, not affiliated with or endorsed by Nothing
> Technology Limited. No Nothing fonts, logos or other assets are included;
> the numerals are hand-drawn dot patterns in the NDot manner.

Download the ready-made `ndot-01.pbw` from the GitHub Releases page, or build
it yourself below.

## Design

- Stacked `HH` over `MM` mimicking Nothing's NDot typeface: a tight 5x7
  dot grid with large, near-touching dots, cut corners, and no unlit dots.
- The right column quotes the Phone (1)/(2) back panel: the diagonal
  essential-notification dash on top (lit when the phone is connected,
  hairline when it is not), a segmented strip of 12 zones, and the
  exclamation dot below. Completed zones are solid, the current zone fills
  in proportion, and future zones are hairline dashes. A tiny label above
  the strip (`MIN` / `DAY` / `WEEK` / `YEAR` / `STEP` / `ACT` / `SLEEP`)
  says what it indicates; the exclamation dot is solid while charging or
  when a goal is complete.
- Transparent-case details instead of colour: an outer seam, exposed screws,
  a circuit jog in the top hairline, and technical microcopy (`NDOT-01`,
  `DATE` / `STEPS` spec labels).
- Header shows `QT` during Quiet Time and battery as
  four coarse quartile dots — deliberately no exact percentage. A `+` appears
  while charging; all four dots are hollow at 10% or below.
  Footer shows date and today's steps.
- Updates once a minute. Time follows the watch's 12/24-hour setting.

Settings (gear icon beside the watchface in the Pebble phone app):

- **Strip indicates** — minute progress (default), day progress, week
  progress, year progress, steps goal, active-minutes goal, or sleep goal
  (last 24 hours). Each zone is 1/12 of the whole, so in year mode a zone
  is roughly a month and the current zone fills through the month.
- **Daily step goal** (2,000-20,000, default 8,000), **daily active minutes
  goal** (10-120, default 30) and **sleep goal** (5-10 hours, default 8).
- **White dial (black dots)** — invert the black dial.
- **Show today's steps** — otherwise the footer shows `144x168`.

## Install the ready-made `.pbw` from iOS

1. Make sure the current Pebble app is installed and your Pebble 2 Duo shows
   as connected in it.
2. Save `ndot-01.pbw` to the iPhone (Files, Mail, AirDrop or a share sheet).
3. Open the `.pbw` file and choose the Pebble app if iOS asks which app to
   use. The watchface is added to your locker marked *(sideloaded)* and
   installed to the connected watch.
4. If it does not become active immediately, open it in the Pebble app's
   locker/watchfaces and start it there.

No developer mode is needed for this route. The charging cable does not carry
data; installation always goes through the phone over Bluetooth.

## Install or rebuild from a Windows PC

The Pebble SDK does not run natively on Windows; use WSL with Ubuntu 24.04 or
newer.

One-time setup inside Ubuntu/WSL:

```sh
sudo apt update
sudo apt install build-essential nodejs npm libsdl2-2.0-0 libglib2.0-0 libpixman-1-0 zlib1g libsndio7.0
# Install uv from https://docs.astral.sh/uv/getting-started/installation/
uv tool install pebble-tool
pebble sdk install latest
```

Build and test:

```sh
cd ndot-01
pebble build
pebble install --emulator flint
```

Install to the real watch through the iPhone:

1. In the Pebble app on iOS, sign in with your Pebble account.
2. Open **Devices**, tap the three-dot menu on the Pebble 2 Duo, and enable
   **Dev Connection**. The watch must be connected for the toggle to appear.
3. In WSL, sign in with the same account and install:

```sh
pebble login
pebble install --cloudpebble
```

The CloudPebble connection works even when the PC and phone are on different
networks. Alternatively, with the phone and PC on the same Wi-Fi and the LAN
developer connection enabled in the app, use the Server IP shown there:

```sh
pebble install --phone <PHONE_IP>
```

If you only have the built `.pbw` on Windows and do not want the SDK, copy it
to the iPhone (for example through iCloud Drive, email or a file-transfer app)
and use the iOS sideload steps above. CloudPebble in a browser is another
no-local-install route for editing/building.

## Project layout

```
src/c/ndot-01.c   Watchface drawing and services
src/pkjs/         Clay settings page (phone-side JavaScript)
package.json      Metadata, target platforms, message keys
build/ndot-01.pbw Built watchface package
```

See [CHANGELOG.md](CHANGELOG.md) for version history.
Docs: <https://developer.repebble.com>

## License

MIT — see [LICENSE](LICENSE). Copyright (c) 2026 Mike (Tech Nugget).
