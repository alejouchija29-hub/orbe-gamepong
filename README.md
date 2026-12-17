<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/imagenes/logo_oscuro.svg">
    <img alt="Orbe" src="docs/imagenes/logo.svg" height="80">
  </picture>
</p>

[![License: GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)
[![Version 0.85.0](https://img.shields.io/badge/version-0.85.0-B48CFF)](firmware/orbe/src/app/version.h)

Orbe is a tabletop game assistant with a dial and a round screen, built on the Waveshare
ESP32-S3-Knob-Touch-LCD-1.8. Turn the dial to change a number, swipe to change page, tap to go
forward and hold to go back. It was made for *Magic: The Gathering*; any game that is counters
and numbers can be described in a small JSON file. More at [orbe.fardel.es](https://orbe.fardel.es/en/).

<p align="center"><img src="docs/imagenes/placa.png" alt="Orbe showing four players" width="260"></p>

## Features

- Life, poison and commander damage for 2 to 4 players, one color per player, red when a lethal value
  is reached. Five ways to see the game, including one to leave in the middle of a square table.
- Turns with a clock, who-starts roulette, dice (D4 to D20, up to four at once) and a coin.
- Game history with a summary and a chart; the last 20 games are kept on the board and can be read
  over USB or Bluetooth.
- Bluetooth LE as a second cable (DEVICE › BLUETOOTH, off by default): send games, read the history
  and show the live feed from a desktop browser; the board asks to accept each connection on its own
  screen. Installing and updating the board are still USB only.
- Scrolls: 1-bit images of each game (tokens, markers, secret notes) that the board keeps and prints
  on a pocket thermal printer over Bluetooth (TOOLS › SCROLLS, 1 to 9 copies; tested with an X6h).
- Games are JSON files. Six are ready, each in Spanish and English: Magic, Lorcana, Pokemon, Catan,
  Flesh and Blood and Riftbound. Build your own in the [web editor](https://orbe.fardel.es/en/editor/).
- Game and settings survive a power-off; the screen dims and turns off to save battery.

## Install from the web

Open [orbe.fardel.es/en/instalar/](https://orbe.fardel.es/en/instalar/)
([en español](https://orbe.fardel.es/instalar/)) with Chrome, Edge or Opera on a desktop
computer, or Firefox 151 or later, and a USB-C data cable. It checks the board, says what it will do
and updates without erasing settings or the saved game.

## Install with esptool

Each release on [Codeberg](https://codeberg.org/deimian86/orbe_app/releases) (one per 0.X.0) has a full
image for each board, written at its own offset (0x0 on the S3, 0x2000 on the P4). With
[esptool](https://github.com/espressif/esptool):

```bash
esptool --chip esp32s3 write-flash 0x0 orbe_<version>_s3-knob-lcd-1.8_full.bin
esptool --chip esp32p4 write-flash 0x2000 orbe_<version>_p4-knob-amoled-1.75_full.bin
```

The full image erases the settings and the saved game: to keep them, use the web installer. The firmware
has no game inside: send one with the [web editor](https://orbe.fardel.es/en/editor/) or
`enviar_juego.py` (below).

## Build it

With [arduino-cli](https://arduino.github.io/arduino-cli/) 1.5.1; the profile in
`firmware/orbe/sketch.yaml` pins the board options and the library versions.

```bash
arduino-cli compile firmware/orbe --build-path build/orbe
arduino-cli board list                                              # find the board's port
arduino-cli upload  firmware/orbe --build-path build/orbe -p <port>
python3 herramientas/juegos/enviar_juego.py ../orbe_games/official/en/magic/magic.json   # the firmware has no game inside
```

The port is usually `/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on macOS and `COMn` on Windows.
More (Arduino IDE 2, LVGL, tests) in [docs/development.md](docs/development.md).

## Documentation

- [Manual](https://orbe.fardel.es/en/manual/): menus and gestures
- [Reference](https://orbe.fardel.es/en/referencia/): the USB protocol and the game format
- [Contributing](CONTRIBUTING.md) and the [development guide](docs/development.md)
- [Changelog](CHANGELOG.md)
- [Hardware](docs/hardware.md)
- [Games](https://codeberg.org/deimian86/orbe_games) (their own repository), the [game format](juegos/README.md) and the [USB protocol](docs/protocol.md)

## License

Orbe is free software: GNU General Public License version 3 or later
([GPL-3.0-or-later](LICENSE)), with no warranty. Third-party code and fonts keep their own licenses
(Apache-2.0, MIT, SIL OFL 1.1); see [THIRD_PARTY.md](THIRD_PARTY.md).

Additional permission (GPL-3.0 section 7): you may combine Orbe with Waveshare's display init table
(`firmware/orbe/src/terceros/waveshare/st77916_init.c`, which has no declared license) and distribute
the result without that table having to be under the GPL. It grants no permission over the table,
which stays Waveshare's.

Game names (*Magic: The Gathering*, *Disney Lorcana*, *Pokemon*, *CATAN*, *Flesh and Blood*,
*Riftbound*) are trademarks of their owners. Orbe is a personal, unofficial project, not affiliated
with or endorsed by any of them: see [the notice](https://codeberg.org/deimian86/orbe_games#trademarks).

The Bluetooth word mark and logo are registered trademarks owned by Bluetooth SIG, Inc. Orbe is not
affiliated with or endorsed by it. The Bluetooth symbol on the board comes from FontAwesome (SIL OFL 1.1).
