# TIGA

TIGA is a wrist-worn health tracker for older adults, built first for one person: my mother. It reads heart rate, blood oxygen, steps, falls, pressure and location, and sends them to a phone app that family can watch. It is not a medical device and does not measure glucose.

This repo is the working notebook for the build. Everything is open.

## How to read this repo

Start with the docs. Then look at the newest folder of each kind.

| Read | What it is |
|---|---|
| [`docs/architecture/breadboard-architecture.md`](docs/architecture/breadboard-architecture.md) | How the prototype is built, from scratch. Start here. |
| [`docs/design.md`](docs/design.md) | Who it is for, how it should feel, and the watch face spec. |
| [`docs/brand.md`](docs/brand.md) | Colours, fonts, logo (draft). |
| [`docs/architecture/proto3-schematic.svg`](docs/architecture/proto3-schematic.svg) | The wiring diagram. |

## Folders

| Folder | What is inside |
|---|---|
| `proto1` to `proto4` | Earlier firmware attempts. Kept for history. |
| `proto5` to `proto7` | Earlier firmware builds (v8, v9, v10). Kept for history. |
| `proto8` | Current firmware (v11). |
| `app-pwa/v01` to `v08` | Earlier phone app versions, one folder per version. |
| `app-pwa/v09` | Current phone app (v09). |

Folders are never edited after a newer one replaces them, so you can see how it grew.

## Running it

The step-by-step build is section 10 of the architecture paper. In short: wire the parts, upload `proto8/tiga_main_v11/tiga_main_v11.ino` with the Arduino IDE, then open the app (https://christinepamela.com/tiga/v09/) in Chrome or Edge (or Bluefy on iPhone) and connect.

WiFi details go in `proto8/tiga_main_v11/tiga_secrets.h`, which is not in this repo. Copy `proto8/tiga_secrets.example.h` and fill it in.

## Status

Breadboard prototype, pre-PCB. Next: tidy the app, test hardware and software, then design a first board.