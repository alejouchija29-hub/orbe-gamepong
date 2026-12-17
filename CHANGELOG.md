# Changelog

All notable changes to the firmware. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and versions are `MAJOR.STEP.FIX` (the number in the middle is the development step: see
`firmware/orbe/src/app/version.h`). The detailed history up to 0.75.0, in Spanish, is in the
[development diary](https://codeberg.org/deimian86/orbe_app/src/tag/v0.76.0/docs/history.md) (no longer in the repository).

## [Unreleased]

### Changed
- The website moved to [orbe.fardel.es](https://orbe.fardel.es/en/); the `$id` of the protocol schema
  changes with it.

## [0.85.0] - 2026-12-15

### Added
- One-player games: a game can allow a single player (`players.min` 1, game format 9). With one player
  the game uses the new SOLO layout (the player full screen, the ring measures the life), PASS adds a
  round, and there is no WHO STARTS, RANDOM or per-opponent counter.
- A one-player game ends when the goal is reached (`win`) or when the player falls (`loss`, new in the
  history and the live state: "YOU LOST").

### Changed
- Each layout has its range of players, set by the firmware: SOLO 1, FRONT 2–4, TABLE, LIST and FOCUS
  2–6 (4 for now), TWO BY TWO 4. A layout that no longer fits falls back to TABLE (SOLO with one player).
- Game format 9. Games of format 8 still load.

## [0.84.1] - 2026-12-14

### Changed
- NEW GAME: no page dots. Everywhere else they mean you can swipe, and here you move on by tapping.

## [0.84.0] - 2026-12-12

### Changed
- Page dots show at most five: the chosen one stays in the middle while it can, and a smaller,
  dimmer dot at either end says there are more. With five or fewer, nothing changes.
- SCROLLS: the list has its dots, like every other menu.
- NEW GAME in the menu shows the game and, below it, the mode (the players-and-life summary is gone).
- NEW GAME: tapping goes from MODE to PLAYERS ("TAP: NEXT") and starts the game on the last page
  ("TAP: START"); swiping does nothing there. With nothing to choose, a tap starts right away.

## [0.83.0] - 2026-12-11

### Added
- Scrolls with fields: numbers or words that change from copy to copy. The board keeps the fields
  and the lines that name them, and writes the values on the paper itself when it prints, with its
  own Montserrat fonts (sizes 20, 28, 40 and 60, Medium and SemiBold).
- Opening a scroll shows COPIES and one more page for each field chosen on the board: swipe between
  them, turn the dial to change the value and tap to print from any of them. The board remembers the
  chosen value until it is turned off; it starts at the value set on the web.
- Fields set to random draw a new value for every copy; PRINTING shows it ("2 OF 3 · 700").
- `orbe.version` says `"fields": true`; `scrolls.send` takes `fields` and `scrolls.list` gives it.
  A board before 0.83 lists a scroll with fields as not valid.

## [0.82.0] - 2026-12-11

### Added
- VIBRATION in DEVICE (YES by default): with NO, nothing vibrates except the critical battery alert.
  The display settings are saved in a new format (v6); going back to an older firmware resets them
  to the defaults.

### Changed
- NEW GAME opens two pages, MODE (when the game has modes) and PLAYERS: turn the wheel to change
  them, swipe between them, tap to start and hold to go back keeping the change. They edit the same
  settings as FORMAT. The main menu shows the mode under NEW GAME (CUSTOM if none matches; games
  without modes still show "4 PLAYERS / 40 LIFE").
- The scroll list shows only the length ("28 MM"), without "2 / 4".

## [0.81.0] - 2026-12-07

### Added
- Early support for the Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75, next to the S3 board (a second build
  profile, `p4`): its AMOLED shows the same 360×360 interface scaled to 466×466 and clipped round, with the touch panel,
  the wheel, the vibration motor and the battery reading through its power chip. No Bluetooth on it
  yet, so DEVICE has no BLUETOOTH or PRINTER there, and it does not light-sleep yet (with the screen
  off, the CPU drops to 100 MHz).
- `orbe.version` says which board it is: `"board": "s3-knob-lcd-1.8"` or `"p4-knob-amoled-1.75"`.

## [0.80.1] - 2026-12-06

### Changed
- The published games moved to their own repository, [orbe_games](https://codeberg.org/deimian86/orbe_games) (CC0). This one keeps
  the format (`juegos/esquema.json`, `juegos/esquema_scrolls.json`). The tests use their own test games
  in `pruebas/juegos/`; the published games' checks run on `ORBE_JUEGOS` or `../orbe_games/official` (each game
  in its folder, `<language>/<id>/<id>.json`, or loose, `<language>/<id>.json`), and are skipped without them.

## [0.80.0] - 2026-12-05

### Added
- SCROLLS in the radial menu, between RANDOM and MENU, when the active game has scrolls and the board
  remembers a printer: it opens the game's scroll list, and holding there goes back to the game. The
  radial now holds up to 13 options, with its icons a little further out (r 138 instead of 128).

## [0.79.0] - 2026-12-05

### Added
- 28 more counter icons (52 in all): the numbers 0 to 9 (the 2 is `pip`), a diamond, a tree, a fist,
  a spiral, a gear, a sparkle, a claw, a brick, a sheep, wheat, a mountain, a card, a hand, a trophy, a
  snowflake, up and down arrows, plus and minus. A game that uses one needs 0.79.0 or later; the
  game format stays at 8.

## [0.78.1] - 2026-12-04

### Fixed
- The screen stays on while printing (it used to dim and turn off after the idle time).

## [0.78.0] - 2026-12-04

### Added
- Scrolls: 1-bit images of a game for the thermal printer. The board keeps them in
  `/scrolls/<game>/` (up to 16 and 96 KB per game, never eating the room the history needs) with
  `scrolls.list`, `scrolls.send`, `scrolls.chunk` and `scrolls.delete`; `orbe.version` says
  `"print": true`. Deleting a game deletes its scrolls. `herramientas/scrolls/enviar_scroll.py`
  turns any image into one and sends, lists or deletes them.
- TOOLS › SCROLLS prints the active game's scrolls on a pocket thermal printer (tested with an
  X6h): turn to choose one, tap to open it, turn to choose 1 to 9 copies and tap to print. PRINTING
  shows the progress on the ring and the copy; hold to stop. A failure (no paper, printer not
  found, link cut, live feed over Bluetooth, web connected…) can be retried with a tap.
- DEVICE › PRINTER shows the remembered printer; tap to search for 5 s and remember the one with the
  best signal (it replaces the previous one; holding never forgets it). Printing with none
  remembered searches first. The printer is kept in its own NVS key.
- While printing, the board drops the web's Bluetooth link, does not advertise and does not sleep;
  with the live feed over Bluetooth it does not print. Printing starts the Bluetooth stack even
  with DEVICE › BLUETOOTH off (its RAM comes back at the next start).

### Changed
- The CONNECT page says what to do (tap to connect, hold for no) and the ring empties over the 30 s
  the board waits for an answer.

## [0.77.1] - 2026-12-02

### Fixed
- Turning BLUETOOTH off while a computer was linked corrupted memory and the board could crash
  later, when a computer disconnected. Off now stops advertising and drops the link; the BLE stack
  stays up and its RAM comes back at the next start.
- The start-up `memoria` log no longer warns that big numbers may not show: the check still asked
  for room for the old 150 px digits; the largest digit now needs about 4 KB, so it asks for 8 KB.

### Changed
- Once BLUETOOTH has been on, its RAM (about 75 KB of internal RAM) does not come back until the
  board restarts, even after setting it to off. Turning it on again is instant (only the first time
  takes ~250 ms).

## [0.77.0] - 2026-12-01

### Added
- The protocol also goes over Bluetooth LE: the board advertises as `ORBE-XXXX` with a service of
  two characteristics (write and notify), and the same JSON-RPC lines travel over it. Neither the
  protocol, the game format, the history nor the live feed change version. See
  [docs/protocol.md](docs/protocol.md), "Bluetooth LE".
- DEVICE › BLUETOOTH (off by default): turns the radio on and off at run time. The page shows the
  name to pick in the computer and CONNECTED when one has been accepted.
- Accepting on the board: when a computer links, the board lights up, vibrates and asks CONNECT?
  (tap = yes, hold = no, 30 s without an answer = no). Nothing is served until yes; the link is cut
  after 10 minutes without requests (not while the live feed runs). After a no, the board does not
  advertise for 10 s.
- `ble` in `orbe.version`: the board can speak Bluetooth (the capability, not the setting).
- The Bluetooth symbol in the radial menu while a computer is accepted.
- The `memoria` and `ble` log lines (free internal RAM, largest block, minimum).

### Changed
- Settings are saved in version 5: byte 6 is now BLUETOOTH. Going back to 0.76 or earlier resets
  all the settings (brightness, language...) to their defaults.
- A sleeping board does not advertise (the precompiled core has no BLE modem sleep), and a board
  with a computer linked does not sleep.
- With the BLE library linked, about 35 KB of internal RAM stay reserved even with BLUETOOTH off.

## [0.76.0] - 2026-11-30

### Added
- Game format 8: every game carries `"format": N` (the lowest format its keys need). A board rejects
  a game with a newer format saying which one it asks for and which it reads (rule `Format`, with
  `format` and `supported`). Older games are converted by the web.
- `games.read`: reads the JSON of a game on the board, in pieces (the installer uses it to convert
  the games of an old board; the editor, to download them).
- Logs: the board's debug lines go through one function (`log_info`, `log_warn`, `log_error`) and come
  out as `log.event` notifications only after `log.start` (and until `log.stop`), the last 4 KB first,
  start-up included. `terminal.py --logs` shows them.
- `format` in each entry of `history.list`.
- `ORBE_PARTIDA_DESDE` in `version.h` (and `partida_desde` in the installer manifest): the oldest
  version whose game in progress this one keeps, so the installer can warn.

### Changed
- The board no longer writes debug text on the USB port: only the protocol goes out. Clients still
  ignore lines that do not start with `{`.
- Game history files of another format are no longer deleted on start-up: they are listed with their
  `format` and leave with the limit of 20.
- The configuration saved by FORMATO is read through a table of versions (migrated, not discarded).
- The hash of every published game changes (it now covers `format`): a saved config and game of a
  game that is replaced are dropped.
- Documentation reorganized: the public docs are in English (README, CONTRIBUTING, this changelog,
  `docs/development.md`, `docs/hardware.md`, `docs/protocol.md`, `juegos/README.md`). The Manual and the
  Reference of the web replace the old user guide and protocol text. The development diary is frozen as
  `docs/history.md`.
- JSON Schemas with descriptions and examples in English, the protocol described in OpenRPC
  (`protocolo/openrpc.json`), and `battery.get` in the reference conversations.

## [0.75.0] - 2026-11-30

### Added
- `colors.set` and `colors` in `names.get`: player names and colors can be set from the web editor
  (Export > Send to the board). Choosing a color another player holds swaps the two, so the four
  stay different. Applies to new games, not the one in progress.

## [0.74.0] - 2026-11-29

### Added
- Tools: several dice at once with their last rolls, a coin with its last flips, and a who-starts
  roulette with tokens around the ring. The battery shows only its critical warning in these screens.
- `dice` events in the live feed carry the total and, with two or more dice, each value (`live` 4).

### Fixed
- 0.74.1: closed ring on the dice and the coin, last rolls fading by age, roulette segment centered.

## 0.70.0 to 0.73.0 - 2026-11-27 to 2026-11-28

### Added
- Markers (monarch, initiative, day and night, blessing, longest road...) as part of the game JSON
  (format 6), selectable in FORMATO (format 7) and recorded in the history and the live feed.
- The radial menu became a single ring with up to 12 options.

### Changed
- Simplified the interface: the UNO view and its 150 px font were removed (a saved UNO layout reads as
  FOCO), DOS Y DOS only with four players, a state marker has its own selector, and counters and markers
  can be switched on and off mid-game from the pause menu.

## 0.65.0 to 0.69.1 - 2026-11-23 to 2026-11-26

### Added
- Game modes (FORMATO > MODE, for instance Commander and Standard) and turns defined by the game.
- Protocol 3: JSON-RPC 2.0 over USB, one message per line, with a JSON schema and reference
  conversations; live feed (`live.start`, `live.event`) for the web's overlay.
- Who hit whom: damage and poison can be attributed to an attacker, by dragging from attacker to
  victim in the table views, with an attacker selector and new LISTA and FOCO layouts.

## 0.62.0 to 0.64.0 - 2026-11-20 to 2026-11-22

### Added
- Player names (FORMATO > PLAYERS) shown in every view, and a page per player with name and color.

### Changed
- One game, one language: game texts are plain strings and games live in `juegos/es/` and
  `juegos/en/` (format 3). Montserrat 20 for subtitles that did not fit.

## 0.59.0 to 0.60.1 - 2026-11-18 to 2026-11-20

### Added
- Turns: PASS in the radial menu, undo turn, game and turn clocks, a ring in the color of whoever plays.
- Game history on the board (HISTORIAL in pause and end screens, with a summary and a small chart),
  the last 20 games kept in flash and readable over USB. A VERSION page replaced HELP.

## 0.53.0 to 0.58.1 - 2026-11-16 to 2026-11-18

### Added
- One consistent set of gestures (turn, swipe, tap, hold) across the board.
- Table center with an icon and a pointer, radial menu with shortcuts, WHO STARTS roulette, and
  dragging from attacker to victim.

### Changed
- More memory for LVGL so large numbers draw whole.

## 0.47.0 to 0.52.0 - 2026-11-11 to 2026-11-13

### Added
- Web installer, and games stored in the board's flash and sent over USB: the firmware no longer
  contains any game (0.48).
- Counters that win at a goal value (0.49), table labels built on the board (0.50), the DOS Y DOS layout
  for square tables (0.51) and five more published games: Lorcana, Pokemon, Catan, Flesh and Blood,
  Riftbound (0.52).
- A custom partition table with two 6.25 MB app slots and room for LittleFS.

## Before 0.47

Steps 5 to 46, 2026-10-17 to 2026-11-08 (tags `paso-NN-...`): the project started as a life counter on the
dial and grew into a game assistant: LVGL screens, touch, haptics, dice and coin, battery and sleep,
game layouts (FRENTE, LISTA, FOCO, MESA), player colors, Spanish and English, accented fonts, commander
damage and tax, then the rename to Orbe (step 45) and the public release under GPL (step 46).

[Unreleased]: https://codeberg.org/deimian86/orbe_app/compare/v0.81.0...HEAD
[0.81.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.81.0
[0.80.1]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.80.1
[0.80.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.80.0
[0.79.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.79.0
[0.78.1]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.78.1
[0.78.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.78.0
[0.77.1]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.77.1
[0.77.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.77.0
[0.76.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.76.0
[0.75.0]: https://codeberg.org/deimian86/orbe_app/src/tag/v0.75.0
