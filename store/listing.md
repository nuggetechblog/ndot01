# Pebble appstore listing — NDOT-01

Copy-paste fields for the Developer Dashboard or `pebble publish`.

- **App name:** NDOT-01
- **Version:** 1.4.1
- **Category:** Faces (automatic for watchfaces)
- **Website URL:** https://technugget.tw
- **Source URL:** (fill in after the GitHub repo is pushed)
- **Banner:** `store/banner.png` (720x320, optional)
- **Icons:** optional for watchfaces; `store/icon-small.png` (80x80) and
  `store/icon-large.png` (144x144) are ready if the form asks.
- **Screenshots:** `store/screenshots/` — exact 144x168, filenames prefixed
  with the platform (`flint_`, `basalt_`, `diorite_`).

## Description

A Nothing-inspired watchface for the Pebble 2 Duo: stacked dot-matrix time
in the manner of Nothing's NDot typeface, with a 12-zone Glyph strip down
the right side quoting the Phone (1)/(2) back panel — diagonal essential
dash, segmented strip, exclamation dot.

The strip is configurable in settings. It can indicate minute progress, day
progress, week progress, year progress, or progress toward your steps,
active-minutes or sleep goals (targets adjustable in settings). Completed
zones are solid, the current zone fills in proportion, and a tiny label
above the strip names the mode.

Also: date and today's steps in the footer, battery as four coarse dots
(deliberately no exact percentage), connection state in the diagonal dash,
Quiet Time indicator, black or white dial, 12/24-hour aware, updates once a
minute. Builds for flint (Pebble 2 Duo), diorite and basalt.

Unofficial fan project, not affiliated with or endorsed by Nothing
Technology Limited. No Nothing fonts, logos or other assets are included;
the numerals are hand-drawn dot patterns. Open source under the MIT license.

## Release notes (v1.4.1)

First public release. NDot-style dot-matrix time, configurable Glyph strip
(minute/day/week/year progress, steps, active-minutes and sleep goals),
coarse four-dot battery, date/steps footer, black or white dial.

## Publish command

```sh
pebble login
pebble publish --no-gif-all-platforms \
  --screenshots store/screenshots/flint_year.png \
                store/screenshots/flint_day-white.png \
                store/screenshots/flint_steps.png \
                store/screenshots/flint_minute.png \
                store/screenshots/basalt_year.png \
store/screenshots/diorite_year.png
```

`pebble publish` builds, then prompts for name, description and source URL
on first submission. Uploaded releases are published immediately; use the
Developer Dashboard afterwards to edit the listing or toggle visibility.
