# SpoolBuddy lite

[![Docs](https://img.shields.io/badge/docs-online-9558B2.svg)](https://blhackslash.github.io/spoolbuddy-lite/)
[![Build](https://github.com/blhackslash/spoolbuddy-lite/actions/workflows/build.yml/badge.svg)](https://github.com/blhackslash/spoolbuddy-lite/actions/workflows/build.yml)
[![AI generation](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/blhackslash/spoolbuddy-lite/badges/aisignoff-generation.json)](https://blhackslash.github.io/spoolbuddy-lite/signoff/)
[![Human review](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/blhackslash/spoolbuddy-lite/badges/aisignoff-human-review.json)](https://blhackslash.github.io/spoolbuddy-lite/signoff/)

A small spool station for [Bambuddy](https://github.com/maziggy/bambuddy): put a filament spool on it, and it reads
the spool's NFC tag and weighs it. It is built from an ESP32, a PN532 and an HX711 with a load cell, and comes with a
printed case. Bambuddy's own SpoolBuddy page is the display, on a phone or PC.

![The station: a round case with the NFC symbol on its platform](docs/images/station.png)

- Finds a Bambu Lab spool by the ID that both of its tags share, so either side works
- Adds new spools to the inventory, with the details from the tag
- Saves the weight once it has settled
- Optionally assigns the spool to a printer slot

**Build guide: <https://blhackslash.github.io/spoolbuddy-lite/>**

**Files to print: [releases](https://github.com/blhackslash/spoolbuddy-lite/releases)**

| Folder | |
|:--|:--|
| [`firmware/spoolbuddy-lite`](firmware/spoolbuddy-lite) | Arduino sketch for the ESP32 |
| [`case`](case) | Parametric case in [build123d](https://github.com/gumyr/build123d) |
| [`docs`](docs) | The build guide |

## Why

I always wanted to build a small spool station for my 3D printers but had none of the spoolbuddy hardware.
So I just asked Claude if I could do something with the generic Aliexpress parts I had lying around. You can
see the result here: A fully working, headless spoolbuddy station completely controlled by a single ESP32.

This is an independent project, not affiliated with Bambuddy or Bambu Lab.

## License

[MIT](LICENSE)
