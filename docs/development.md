# Development guide

How the firmware is built, how to compile it, and the recipes for adding things. For the
board, see [hardware.md](hardware.md); for the USB protocol, [protocol.md](protocol.md); for the
history of every decision, the [development diary](https://codeberg.org/deimian86/orbe_app/src/tag/v0.76.0/docs/history.md) (Spanish, up to 0.75.0). Code, comments and
commit messages are in Spanish; public documentation is in English.

## Building

### arduino-cli

Tested on Linux and macOS with [arduino-cli](https://arduino.github.io/arduino-cli/) 1.5.1.

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=~/.local/bin sh -s 1.5.1
sudo usermod -aG dialout $USER     # Linux only: serial port permission; log out and in again
arduino-cli compile firmware/orbe --build-path build/orbe        # add --warnings all to review
arduino-cli board list             # find the board's port
arduino-cli upload  firmware/orbe --build-path build/orbe -p <port>
```

The port is usually `/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on macOS and `COMn` on Windows.
If it does not show up, flip the USB-C cable over (one side goes to the second chip, see
[hardware.md](hardware.md)).

The `placa` profile in `firmware/orbe/sketch.yaml` fixes the board, all its options and the
versions (esp32 core 3.3.12, lvgl 9.6.0). The ESP32-P4 board (early support, see
[hardware.md](hardware.md)) has its own profile and build folder:
`arduino-cli compile firmware/orbe --profile p4 --build-path build/orbe_p4` (upload with
`--profile p4 --input-dir build/orbe_p4`). The first build downloads them into arduino-cli's own
folder (about 6 GB in `~/.arduino15`).

The firmware contains no game. Without one the board shows SIN JUEGOS until it is sent one over USB.
The games live in their own repository, [orbe_games](https://codeberg.org/deimian86/orbe_games); the format, in
[juegos/](../juegos/README.md).

### Arduino IDE 2

The IDE does not read `sketch.yaml`, so set things by hand:

- Install the **esp32 core 3.3.12** (Boards Manager) and the **lvgl 9.6.0** library (Library Manager:
  pick the exact version in the drop-down before pressing Install). Not 8.x, not 10.
- Open `firmware/orbe/orbe.ino` and choose board **ESP32S3 Dev Module**, USB CDC On Boot
  **Enabled**, Flash Size **16MB**, Partition Scheme **Custom**, PSRAM **OPI PSRAM**.
- Do not accept the library updates the IDE offers: the code depends on these exact versions. LVGL
  9.6.x patches are fine.

### Partitions

`PartitionScheme=custom` uses `firmware/orbe/partitions.csv`, a copy of the core's `default_16MB.csv`
(the same file is in `herramientas/diagnostico/`; `ejecutar.sh` checks that they match). The program
has to fit in 6.25 MB, but with `custom` arduino-cli does not check it: `publicar_firmware.py` in
the web repository does. `nvs` (0x9000) and `otadata` (0xe000) never move: settings and the saved
game live there.

### LVGL and `lv_conf.h`

- `lv_conf.h` is in `firmware/orbe/`, next to `orbe.ino`. The core puts the sketch folder on the
  include path of everything it builds (`-I{build.source.path}`, core 3.0 or later), so LVGL finds it
  with no link or copy. If LVGL picks another one, `src/hw/lvgl_puerto.cpp` does not see
  `ORBE_LV_CONF` and the build stops with `LVGL no usa firmware/orbe/lv_conf.h`. To see which one was
  used: `grep -rhoE '[^ ]*lv_conf\.h' build/orbe --include=*.d | sort | uniq -c`.
- The build also stops on purpose with `Hace falta LVGL 9.6.x` or `Este lv_conf.h es para LVGL 9.6`
  (wrong library version) and on `LV_COLOR_16_SWAP` (an 8.4 option; in 9 the swap is
  `LV_COLOR_FORMAT_RGB565_SWAPPED`).
- All LVGL built-in fonts are off (`LV_FONT_MONTSERRAT_*` = 0: no accents, no Ñ). Every font is our
  own conversion in `src/terceros/montserrat/`. The default font is `montserrat_texto_14`
  (`LV_USE_CUSTOM_FONT_DEFAULT`).
- Only the widgets the firmware uses are on: `lv_obj`, `lv_label`, `lv_image`, `lv_arc`, `lv_line`.
  Buttons, lists, keyboard, `LV_USE_FLEX` and `LV_USE_GRID` are 0: the default theme names the class of
  every enabled widget, which pulls about 69 KB into the program even if unused. To use another one,
  set it to 1 (with what its `Enable:` asks for) and measure the program.

## Layers

```text
firmware/orbe/orbe.ino    only orchestrates: runs the gestor's Reacciones, light, battery, sleep, waits
firmware/orbe/src/app/    pure logic, no Arduino, no ESP-IDF (compiled on the PC too)
firmware/orbe/src/ui/     what to draw, where and in which color, without LVGL (tested on the PC)
                          ... except vista_* and receptor_tactil, the only files that include <lvgl.h>
firmware/orbe/src/hw/     anything that touches Arduino or ESP-IDF
firmware/orbe/src/recursos/   generated images (do not edit)
firmware/orbe/src/terceros/   other people's code and fonts (do not modify)
```

Rules that keep it testable:

- `app/` includes neither Arduino nor ESP-IDF. In `ui/`, `<lvgl.h>` appears only in `vista_*` and
  `receptor_tactil`, and `pantalla.h` never. Only `hw/lvgl_puerto` connects LVGL to the panel.
- One place for each thing: pins in `hw/placa.h` (it picks the board by `CONFIG_IDF_TARGET_*` and includes `hw/s3/placa_s3.h`); I2C in `hw/bus_i2c` (Wire; never `driver/i2c.h`,
  it aborts at boot); NVS in `hw/almacen` (namespace `"mtg"`, a historical name that must not
  change); LittleFS (`/juegos`, `/partidas`) in `hw/almacen_juegos`; ArduinoJson only through
  `app/json.h`; `esp_random()` in `hw/aleatorio` (everything else receives a `FuenteAleatoria`);
  the battery ADC in `hw/bateria`; light sleep in `hw/sueno` (when, in `ui/sueno`); colors in
  `ui/tema`; screen texts in `ui/textos` (a game's own texts come from `juego_texto()`).
- No `delay()`. Anything that decides something with time takes `millis()` as a parameter
  (`Espera`, `AnimacionTirada`, `GuardadoDiferido`) and is tested on the PC. Purely decorative
  animations may use `lv_anim` if it is deleted with `lv_anim_delete()` when the screen changes.
- The language is passed explicitly, like the `Tema`; never global. Debug lines (the log, `app/log.h`) are in
  Spanish; enums are in Spanish; what travels in the protocol is in English.
- Module headers: every `.h` starts with a comment saying what it does and what it depends on.
  Read it before touching the module.

Where things are (the comment at the top of each `.h` has the detail):

- `app/`: `juego` (the game definition), `partida` (counters per player, lethal, effects, who wins),
  `config_partida` (settings, layout, colors, modes, the rows of FORMATO), `guardado` (versioned
  bytes), `turnos`, `marcadores`, `historial`, `registro_partidas`, `log` (the debug lines), `nombres`, `bateria`,
  `protocolo`, `recepcion_juego`, `catalogo_juegos`, `juego_json`, `juego_validar`, `scrolls`
  (limits, PackBits, the file header), `scrolls_campos` (the fields of a scroll: its META, the
  values, how they are written and the draw of each copy), `impresora` (the printer's bytes and the sending machine),
  `trabajo_impresion` (the print or search job) and `impresora_recordada`.
- `ui/` without LVGL: `gestor_pantallas` (the state machine), `menu` and `pagina_*` (what each page
  shows), `mesa` and `pose_*` (seats, angles, positions), `tema`, `textos`, `radial`, `ruleta`,
  `sorteo`, `capsulas_cambio`, `formato_contador`, `pulsacion`, `sueno`, `pagina_scrolls` (the scroll
  list, copies, the field pages, PRINTING and its failure), `linea_impresa` (writes a line of text
  on a scroll's 1-bit image, 0.83).
- `ui/` with LVGL: `receptor_tactil` and the `vista_*` files (`vista_pagina` for every menu,
  `vista_mesa`, `vista_lista`, `vista_foco`, `vista_tirada`, `vista_ruleta`, `vista_radial`,
  `vista_selector`, `vista_bateria`, `vista_mantener`...).
- `hw/`: `pantalla`, `lvgl_puerto`, `rueda`, `bus_i2c`, `haptica`, `tactil`, `almacen`, `aleatorio`,
  `bateria`, `usb`, `sueno`, `ble`, `ble_pila`, `ble_central`, `memoria`, `placa.h`. The headers are
  the same for every board; what only one board has lives in its folder (`hw/s3/` and `hw/p4/`: the
  display, touch, haptics, backlight, battery and USB drivers), each file wrapped whole in
  `#if PLACA_S3` or `#if PLACA_P4`, because Arduino compiles all of `src/` (`ejecutar.sh` checks it).
  The touch decoders (`hw/s3/tactil_datos`, `hw/p4/cst9217_datos`) are the exception: they depend on
  nothing and are tested on the PC.
- Bluetooth (step 77): `hw/ble` is the only file that includes `BLEDevice.h` or `host/ble_*` (and
  `ejecutar.sh` checks it); it moves bytes (RX ring, notifications) and turns the radio on and off.
  `app/enlace_ble` decides (phase of the connection, the 30 s to answer, the cut at 10 minutes, when
  to advertise, the debounce of the setting) and `app/transporte` decides which transport is read and
  which one answers; both take `millis()` as a parameter and are tested on the PC. `hw/memoria` reads
  the heap counters for the `memoria` log line.
- Printing (Scrolls): `hw/ble_central` makes the board a BLE central (search, connect, write) with
  NimBLE directly and without blocking (never `BLEClient`: `ejecutar.sh` checks it); `hw/ble_pila`
  starts the BLE library once for whoever comes first, the peripheral or the central. The search
  always lasts its 5 s and keeps every printer seen, so `impresora_elegir()` takes the best signal.
  `app/trabajo_impresion` is the policy of a job (cut the web's link, start the stack, search or
  connect, send N copies, stop, the timeouts and the failure reasons); `app/impresora` builds the
  bytes and paces the sending. The `.ino` (`atender_impresora()`) only runs each action the job asks
  for and tells it what happened; the screen manager learns how it goes with `poner_impresion()` and
  `poner_impresora()`.

## From a touch to the screen

1. Each screen is created once with `vista_pantalla_crear()` (without `lv_obj_set_scrollable(..., false)`
   gestures do not arrive) and switched with `lv_screen_load()` from `loop()`. Views create their
   objects once and afterwards only move, hide and repaint what changes.
2. LVGL callbacks only queue an `Entrada` in `receptor_tactil`. `gestor_pantallas` decides what it
   means and returns a `Reaccion`; `orbe.ino` executes it. All `lv_*` calls happen in `loop()`, never
   from an `esp_timer` or an ISR.
3. Touches carry their position in pixels from the screen center. `receptor_tactil` also feeds
   `Pulsacion` (no LVGL) with the finger state, so a long press is decided with one threshold,
   `PULSACION_UMBRAL_MS`, and the filling ring (`vista_mantener`) is drawn from it.
4. Gestures mean the same everywhere: turn the dial = change the value, swipe = change page, tap =
   forward (never leaves a page that has a value), long press = back (never deletes). Exceptions are
   listed in `AGENTS.md` and in the tests of `gestor_pantallas`.
5. Dragging from an attacker to a victim (`VistaArrastre`, one per view that supports it) is made
   possible by `receptor.permitir_arrastre()`, called every loop before `lvgl_puerto_atender()`. A
   new `TipoEntrada` needs a `case` in every `switch (e.tipo)` of the gestor.
6. Game end is decided in the gestor (`comprobar_fin()`) after a dial turn that changes something; it
   waits briefly (`fin_pendiente_`) and then locks input for `FIN_BLOQUEO_MS`, so a long press that
   was already in progress does not skip the result.
7. The accumulated change of the dial (the "+3" capsule) is summed by the gestor (`cambio_`, and
   `cambio_efecto_` for the effect on another counter); only `cerrar_cambio()` forgets it.

## Games in JSON

- Counters, ranges, lethal values, FORMATO settings, modes (`presets`), turns, markers and the end
  of the game live in the game's JSON (`official/<language>/<id>/<id>.json` in orbe_games), never in the code. The format is documented
  in the [Reference](https://orbe.fardel.es/en/referencia/juegos/) and in `juegos/esquema.json`.
- The definition is always passed explicitly (`Partida(def, config)`, `config_*(def, ...)`),
  never global. A counter is named by its index (`juego_contador(def, "life")`) and there is no
  `switch` over counters in `ui/`. `ConfigPartida{}` is not the factory config: use
  `config_de_serie(def)`, `config_preset(def, id)` or `config_poner_modo(def, c, p)`.
- A game is written in one language; the board translates only its own interface.
- Games live in LittleFS (`/juegos`, partition `spiffs`), mounted in `setup()`. Writing is atomic
  (`<id>.tmp`, then rename). `catalogo_juegos` evaluates up to 8 games at boot; `cargar_juego_activo()`
  picks the one saved in the NVS key `"juego"` (or the first valid one) and loads it into a static
  `JuegoCargado`. With no valid game the board shows SIN JUEGOS and no menu.
- Who checks what: `juego_leer_json` the shape (the web's `forma.js` does the same), `juego_validar`
  the meaning (one `ReglaJuego` per rule, and one invalid case per rule in `prueba_juego_validar`),
  `aspecto_validar` icons and tones. `pruebas/prueba_juegos_publicados.cpp` checks every published
  game, in both languages, including that its texts fit in each view.
- The hash (`DefinicionJuego::huella`) is the CRC32 of the canonical JSON (sorted keys, no spaces,
  UTF-8). It does not change by reformatting, it changes by changing a value or a text, so each
  language has its own.

## What is saved

- Everything goes through `hw/almacen` (NVS, namespace `"mtg"`): `config` and `partida` (bytes whose
  layout comes from the game definition, `app/guardado.h`), `ajustes`, `juego` (active game id),
  `huella` (hash of the game the saved config and game belong to), `historial`, `nombres`,
  `marcadores` and `impresora` (the remembered printer: address, address type and name, 25 bytes,
  `app/impresora_recordada`).
- Scrolls live in LittleFS, `/scrolls/<game>/<id>.bin` (a 32-byte header and the PackBits image,
  `app/scrolls.h`; from 0.83, version 2 puts the META of its fields before the image,
  `app/scrolls_campos.h`); deleting a game deletes its folder. The values chosen on the board are
  only kept in RAM, by scroll id and CRC.
- Printing a scroll with fields: on Armar the `.ino` keeps in PSRAM the base image, the META, a copy
  buffer and the buffers to compose a line; on each EmpezarCopia it copies the base, writes each
  line with `ui/linea_impresa` and the print fonts (`ui/vista_fuentes_impresion`, the only file that
  names them: `ejecutar.sh` checks it) and builds the sequence. After Armar nothing can fail.
- On boot, if `huella` is not the active game's hash, the saved config and game are discarded and the
  board starts from the factory config. So **changing a game's counters, their order, their
  `setting` or a `range` needs nothing else**: the hash changes.
- `GUARDADO_VERSION` goes up only when the firmware changes how it writes the bytes of `config` or
  `partida` (with `prueba_guardado.cpp`). `ajustes` has its own `GUARDADO_AJUSTES_VERSION`, with
  migration: version 5 (0.77) uses byte 6 for BLUETOOTH; the v4, which measures the same, is told
  apart by its version byte and reads with BLUETOOTH off. Version 6 (0.82) adds byte 7 for
  VIBRATION (8 bytes); a v5 reads with VIBRATION on.
- **The `config` migrates; the `partida` does not.** `app/guardado.cpp` has a table
  (`S_VERSIONES_CONFIG`): one row per version that is still read, newest first, with the bytes it
  measures for a game (`guardado_config_tam_version()`) and its reader, which leaves a current
  `ConfigPartida`. `cargar_guardado()` tries each version from `GUARDADO_VERSION` down to
  `GUARDADO_CONFIG_DESDE`. **To raise `GUARDADO_VERSION`:** write the new layout, add a row with the
  reader of the version that stops being current (what the new fields get when the old one lacks
  them), keep `GUARDADO_CONFIG_DESDE` or raise it if you drop the oldest, and add the case to
  `prueba_config_versiones` and a byte-by-byte test of the migration. The saved game of a version that
  changes is dropped; if that happens, set `ORBE_PARTIDA_DESDE` in `version.h` to the new
  `ORBE_VERSION` (the installer warns the user with it).
- The hash of the game also covers the `"format"` key: a game that changes its JSON (including a
  `format` bump by the web) discards the saved config and game.
- New things go in their own key (names, markers, history), not in the bytes of `config`/`partida`.
- `Disposicion`, `Idioma` and the player color palette are saved as numbers: new values are only
  added at the end, raising `DISPOSICIONES`, `IDIOMAS` or `TEMA_PALETA`/`CONFIG_COLORES`.
  `Disposicion::Uno` is reserved: a saved config in it reads as FOCO.
- Write little to flash: the game is saved with `guardado_diferido` or at specific moments.
- Game history: a ring of 1024 events (16 bytes each, in PSRAM) per game; when it ends, a JSON-lines
  file in `/partidas/` (`hw/almacen_juegos`; naming and what to delete in `app/registro_partidas`).
  The latest 20 are kept.

## Screens, colors and text

- The user-facing description of every menu and view is the [Manual](https://orbe.fardel.es/en/manual/);
  this section is what you need to change them.
- Colors live only in `ui/tema`. Views receive them and pass them to LVGL with `vista_color()`;
  `pruebas/ejecutar.sh` fails if a `vista_*` file (except `vista_color.h`) writes a `0xRRGGBB` or calls
  `lv_color_hex/white/black/make()` or `lv_palette_*()`. The exception is full-color RGB565A8 images
  (the flags), painted without tinting. What color each thing takes is decided without LVGL
  (`pagina_colores()`, `colores_foco()`...).
- `prueba_tema` demands contrast and color distance: text contrast on every section background, a
  minimum color distance between section accents (delta E of 30), 3:1 for the turn ring over all
  player backgrounds. A new color or tone has to pass it.
- In the game there are two color channels: the player's (background, "Jn") and the counter's tone
  (its label). The number is always white, except lethal (`Tema::letal`, red) and goal
  (`Tema::meta`, gold).
- The centre of the table: nothing from the seats goes inside radius `MESA_CENTRO_LIBRE` (36) and a
  touch there selects nobody (`MESA_RADIO_MUERTO`). The battery is not shown during a game
  (`bateria_en_pantalla()` decides: complete in menus, only the critical warning in DICE, COIN and
  WHO STARTS, hidden elsewhere).
- Text: labels are uppercase UTF-8 with only the glyphs of their font. Font 14: ASCII 0x20-0x5F; 20,
  24, 32 and 40 also `Á É Í Ó Ú Ü Ñ ¡ ¿`; `−` (U+2212)
  only in 24; `·` (U+00B7) in 14 and 24. Buffers are in bytes (a tilde takes 2). Tests measure each
  text in both languages and mixed with the game's: if it does not fit, shorten the text, not the
  test. Pages use 32 for the label and 24 for the subtitle (280 px at most), 40 for values. Only the
  `montserrat_texto_*` fonts of `ui/vista_fuentes.h` are used.
- Every widget that is decorative must be non-clickable. `lv_arc` is born clickable: create it with
  `vista_anillo_crear()`, `_sector_crear()` or `_tramo_crear()`. Nothing clickable on `lv_layer_top()`.
- Never `lv_obj_set_style_opa()` (it draws in an extra layer): use `bg_opa`, `text_opa`, `arc_opa`.
  Never style `transform_*` (an ARGB layer that does not fit in `LV_MEM_SIZE`): to rotate or narrow
  something use pre-generated frames and `lv_image_set_src()`. Small dice use `lv_line` with static
  buffers (`lv_line` keeps the pointer).
- Table view text (MESA) is pre-rotated: digits and "Jn" are generated images; counter labels are
  composed and rotated on the board at boot (`ui/etiquetas_mesa`).
- Many constants are copied between modules and checked with `static_assert`: if one fails, fix the
  copy, not the assert.

## Power, battery and haptics

- Light and panel are touched only in `aplicar_luz()` of `orbe.ino`, when `Inactividad` changes
  state: dimmed, then off (backlight 0, DISPOFF, SLPIN), CPU 240 MHz on and 80 MHz off, never less.
- Sleep (`ui/sueno` decides, `hw/sueno` sleeps, always from `loop()`): light sleep when the panel is
  off, never with USB, waking up with the dial or on a timer.
- Sleep and Bluetooth: a board with a computer linked (accepted or being asked) does not sleep. With
  nobody linked, it stops advertising before the first sleep and advertises again when the screen
  turns on, because the precompiled core has `CONFIG_BT_CTRL_MODEM_SLEEP` and `CONFIG_PM_ENABLE` off:
  the controller cannot keep advertising in light sleep. Waking up on the timer to read the battery
  does not advertise either; turning the dial does.
- Bluetooth and RAM: `BLEDevice::init()` blocks about 250 ms, so the setting is applied 1 s after the
  last turn of the dial (`AjusteBle`). Turning it off (`deinit(false)`) returns ~75 KB of internal RAM;
  about 35 KB of the controller stay reserved while the BLE library is linked. `BLEServer` does not
  free everything on `deinit`, so each on/off cycle may lose a little: measure it with the `memoria`
  line. If a cycle fails or loses too much, plan B is that NO only disconnects and stops advertising.
- Battery: `hw/bateria` reads the ADC (millivolts of the "5V" rail, undoing the x2 divider);
  `app/bateria` (`MedidorBateria`) decides source, percentage and warnings; `ui/formato_bateria`
  decides how it looks. Whether a computer is on the other side of the USB comes from `hw/usb` (SOF
  frames), and without that the voltage decides. It is read every 2 s, every 60 s with the screen off.
  Warnings come once on crossing a threshold; with USB never vibrates.
- Haptics: an own DRV2605L driver in `hw/haptica` (click, double, long, alert). Animations give their
  own vibration (a click per dice frame, a double at the end), so their `Reaccion` carries none.
  Everything goes through `vibrar()` in `orbe.ino`, which checks DEVICE › VIBRATION (0.82): with NO
  nothing vibrates except the critical battery alert. `pruebas/ejecutar.sh` fails if
  `haptica_clic/doble/larga` are called anywhere else.
- The Serial never waits: `Serial.setTxTimeoutMs(0)` right after `Serial.begin()`; never
  `Serial.flush()`. Everything that comes in is read by one place, `atender_protocolo()`.

## Logging

- Debug lines never go to the Serial: `Serial.print*` is forbidden in `orbe.ino` and `src/`
  (`ejecutar.sh` checks it). Use `app/log.h`:
  ```cpp
  log_info("historial", "reanuda %08lu (%d eventos)", n, eventos);   // what happened
  log_warn("catalogo", "%s no cabe (ya hay %d); se ignora", nombre, n);   // unwanted, and goes on
  log_error("guardado", "%s, fallo al escribir en la flash", nombre);   // it failed
  ```
  `area` is one lowercase word (the module or thing: `juego`, `guardado`, `lvgl`...; at most 15
  bytes); the text has no area in front and no line break at the end, at most 160 bytes (cut at a
  character boundary), in Spanish like all debug lines. `printf` formats are checked by the compiler.
- Lines go into a 4 KB ring buffer (`log_iniciar()` in `setup()`, in PSRAM; the oldest are lost) and
  the protocol sends them as `log.event` between `log.start` and `log.stop`. The buffer is not
  protected: call `log_*` only from `setup()` and `loop()` (never from an ISR, an `esp_timer` or
  another task). Watch `herramientas/protocolo/terminal.py --logs` while you try something on the
  board; the first lines are the start-up. Two areas to watch with Bluetooth: `memoria` (free internal
  RAM, largest block and minimum, at start-up, when the radio goes on or off, when a computer links or
  leaves, after saving a received game and, with someone linked, every minute: alarm below ~20 KB
  free or ~12 KB of largest block) and `ble` (the link, the MTU, the question, the cut).
- `app/` can log too (it has no Arduino): `log.cpp` is plain C++. To test code that logs, link `log.cpp`
  and `log_iniciar()` a buffer; `log_leer()` gives the lines back.
- Test switches that must be 0 when you finish (`ejecutar.sh` checks them): `INACTIVIDAD_PRUEBA_RAPIDA`
  (`orbe.ino`), `SUENO_PRUEBA_RAPIDA` (`ui/sueno.h`), `LVGL_PUERTO_MEDIR_REFRESCO` and
  `LVGL_PUERTO_LOG_TACTIL` (`hw/lvgl_puerto.cpp`) and `ENLACE_BLE_PRUEBA_RAPIDA` (`app/enlace_ble.h`:
  10 s to answer the Bluetooth question and 30 s of inactivity instead of 30 s and 10 minutes).

## USB and Bluetooth protocol and history in the firmware

- Two transports, one protocol: `atender_protocolo()` (in the part of `orbe.ino` the web watches) reads
  the Serial and, once the user has accepted, the Bluetooth ring (`Transporte` decides who can read:
  never two at once in the middle of a line), and `sacar_salida()` sends each line over the transport
  that asked. The rest of the Bluetooth (turning it on, the question, the cuts, advertising) is in
  `atender_ble()`, before that part. When the link is lost the half line is dropped
  (`Protocolo::descartar_linea()`), the live feed stops if it was for the Bluetooth, and everything
  goes back to USB.
- Pieces (`app/protocolo`, no Arduino): `LectorLineas` (lines up to 512 bytes), `protocolo_leer()`
  (which method, and its parameters), `EscritorJson`, `Protocolo` (serves requests with what the board
  gives it through `PlacaProtocolo`; in `orbe.ino`, `PlacaOrbe`). What the protocol writes goes to a
  queue (`ColaSalida`) and `sacar_salida()` writes whole lines when they fit the Serial buffer,
  never `Serial.print` (debug lines are the log, see Logging).
- A new method is a new `Metodo`, its reading in `protocolo_leer()` and its board side in
  `PlacaProtocolo`/`PlacaOrbe`. It also goes in `protocolo/esquema.json` and `protocolo/openrpc.json`
  (with an example taken from a conversation, `description` in English, one line) and in a
  conversation of `protocolo/conversaciones/` (a new `@` action also goes in `protocolo/README.md` and
  in `ACCIONES` of `comprobar_protocolo.py`). Version rules are in [protocol.md](protocol.md).
- Games arrive with `games.send` and `games.chunk` (`RecepcionJuego`) and are read back with `games.read`
  (it never splits a UTF-8 character); `history.list` is built one
  entry per `loop()` turn; the live feed (`live.start`, `live.event`) sends the same event objects
  that go to flash plus a `state` when the screen, the selection or the active counters change.
- The history (`app/historial`): one event per group of dial turns, plus effects, passes, who falls,
  the end, corrections, marker changes. The `.ino` creates the gestor again in `cargar_guardado()` and
  reconnects it afterwards (`usar_historial()`); without that nothing is recorded.
- Names and colors of the players come from the web through `names.set`, `names.get` and `colors.set`;
  they are not in the bytes of `config` or `partida`.
- The web ports part of this code by hand and watches it by hash (`PORTADOS` in
  `webs/orbe/herramientas/sincronizar_firmware.py`). If you touch protocol, saving, validation,
  history or text tables, run the routine described in the web repository.

## Tests

```bash
pruebas/ejecutar.sh               # g++ (C++20) on the PC, no board, no LVGL
SANEAR=1 pruebas/ejecutar.sh      # also with AddressSanitizer and UBSan
python3 herramientas/protocolo/comprobar_protocolo.py   # conversations, schema and openrpc.json
python3 herramientas/juegos/comprobar_esquema.py        # juegos/esquema.json and the published games
ORBE_JUEGOS=../orbe_games/official pruebas/ejecutar.sh           # the published games' checks on orbe_games
```

The tests use their own test games, `pruebas/juegos/` (Magic, Catan and the rest as they were in
0.80, kept fixed): a change in orbe_games does not change them. The checks that go through every
published game (`prueba_juegos_publicados`, the text measures, `comprobar_esquema.py`) use the folder
in `ORBE_JUEGOS`, or `../orbe_games/official` when orbe_games is next to this repository; without either they are
skipped. `comprobar.sh` of orbe_games sets `ORBE_JUEGOS`.

`ejecutar.sh` also checks that the BLE stack is only used in `hw/ble.cpp`, and has `prueba_transporte`
(which transport reads and answers) and `prueba_enlace_ble` (the Bluetooth policy: debounce, question,
cuts). It covers game logic, saving, navigation, views, colors, texts in both languages measured
with the real fonts, battery, the protocol against a fake board and the USB tools against a fake board
on a pseudo-terminal. A test is `pruebas/prueba_x.cpp`, uses `comprobar.h`, ends with
`return comprobar_resumen("prueba_x");` and is added to `ejecutar.sh` with `compilar prueba_x sources...`.
No warnings with `-Wall -Wextra -Wshadow -Werror`, and clean under `SANEAR=1`.

Useful switches: `REHACER_CONVERSACIONES=1 build/pruebas/prueba_protocolo` rewrites the reference
conversations (then read the diff); `ESCRIBIR_EJEMPLO=1 build/pruebas/prueba_historial` rewrites
`protocolo/datos/partida_1.jsonl`.

## Generated files

- `src/recursos/*` comes from `herramientas/iconos/generar_iconos.py` (see its README) and
  `src/terceros/montserrat/*.c` from `lv_font_conv` (`herramientas/fuentes/generar.sh`, Node 18). Do not
  edit them. Regenerating without changes gives the same bytes (`git status` stays clean).
- Pillow versions matter: regenerate on Linux with Pillow 10.2; with a different one some pixels of
  `src/recursos/centro` change and should not be committed.
- `src/terceros/` is other people's code: do not modify it; new code goes in `THIRD_PARTY.md` with its
  license.
- `src/app/version.h` is the only source of the version (`ORBE_VERSION`, `MAJOR.STEP.FIX`) and of
  `ORBE_PROTOCOLO`, `ORBE_FORMATO`, `ORBE_HISTORIAL` and `ORBE_DIRECTO`. The web's scripts read it with
  regexes that expect `#define ORBE_X "N"`: do not change that shape. Raise it before publishing, and
  the version badge in the README with it.

## Recipes

Run `pruebas/ejecutar.sh` after each one; it tells you what you forgot.

### Add a tool (like DICE, COIN, WHO STARTS)

1. `ui/menu`: an `OpcionMenu` and its label (UTF-8, at most 280 px in Montserrat 32, measured by the
   test), with its test in `pruebas/prueba_menu.cpp`; add it to the HERRAMIENTAS carousel
   (`s_herramientas` in `gestor_pantallas.cpp`).
2. Its icon: a new drawing in `generar_iconos.py`, regenerate, and an `IconoMenu` linked in the table
   of `vista_pagina.cpp`.
3. `ui/pagina_menu`: its page in `pagina_herramientas()`, with tests in `prueba_pagina_menu.cpp`.
4. `ui/gestor_pantallas`: a new `Pantalla`, its `atender_*`, enter with a tap from Tools and return with
   a long press; test in `prueba_gestor_pantallas.cpp`.
5. Logic without LVGL in `app/` or `ui/` with its own test added to `ejecutar.sh`. Anything reusable in
   its own module, not in the gestor (like `ui/sorteo`). Chance comes from the gestor's
   `FuenteAleatoria` and is decided on touch; the animation only presents it.
6. The view: reuse `vista_tirada` or create a `vista_*` and connect it in `orbe.ino` (`cargar_vista`,
   `mostrar_vista`, `informar`).

### Add a language

1. `app/idioma.h`: its value at the end of `Idioma`, and raise `IDIOMAS` (the number is saved; the
   `static_assert`s in `ui/textos.cpp` and `ui/pose_mesa.cpp` tell you what is missing).
2. `ui/textos.cpp`: one more column in every row of `S_TEXTOS` and its name in its own language in
   `S_IDIOMA_NOMBRES`.
3. Games do not change. For official games in the new language add `juegos/<code>/` with each game
   translated (`prueba_juegos_publicados` checks it is the same game apart from texts; its code goes in
   `JUEGOS_IDIOMAS` of `pruebas/juego_magic.h`), and the web must publish them. In
   `generar_iconos.py`: a row in `MESA_IDIOMAS` (the prefix of "Jn", the same as `ui/textos`) and a flag in
   `BANDERAS`, regenerate, and link the image in `icono_bandera()` and `s_dibujo()`.
4. If it needs letters the fonts lack, add them to the range in `herramientas/fuentes/generar.sh`,
   regenerate and watch the line height (`prueba_fuentes`). Font 14 has only ASCII.
5. Run the tests: they measure every text; shorten in the table whatever does not fit.

### Add a game or a counter (no compiling)

1. Write the counter in `counters` of the game's JSON (see the Reference and `juegos/esquema.json`):
   texts in the game's language, uppercase ASCII (0x20-0x5F, at most 12 bytes), range within -99..999,
   `setting` if it appears in FORMATO, `lethal` if it makes you lose, `winning` plus `end.win` if it
   wins at a value. A new key in the format (not a new game) raises `ORBE_FORMATO`: older boards reject
   it (the games then carry the new `"format"`, and the web gets a migration for the previous one:
   [protocol.md](protocol.md), «Compatibility»). There is room for `CONTADORES_MAX` = 6 counters.
2. A new game is its own folder, `official/<language>/<id>/` with `<id>.json`, in [orbe_games](https://codeberg.org/deimian86/orbe_games) (or made in the web editor),
   with `"format"` set to the current `ORBE_FORMATO`, `game` equal to the file name (`[a-z0-9_]`, at
   most 15) and a `name` of at most 10 bytes. A published one goes in `es/` and `en/`, the same except
   texts, and passes `comprobar.sh` there; test games go in `pruebas/juegos/`. A game with a trademark
   name needs its line in the notice of the orbe_games README and in the web Credits.
3. Send it to the board with `python3 herramientas/juegos/enviar_juego.py ../orbe_games/official/<language>/<id>/<id>.json`.
4. Icons and tones are those of the editor catalog (52 and 12). A new one needs a row in
   `S_ICONOS`/`S_TONOS` of `ui/aspecto_contador.cpp` (and a raise of `ASPECTO_ICONOS`/`ASPECTO_TONOS`);
   for an icon, its path in `DIBUJOS_CONTADOR` and name in `ICONOS_CONTADOR` of `generar_iconos.py`
   (regenerate), its `IconoMenu` and `s_dibujo()` case; for a tone, `ui/tema` and `prueba_tema`. The
   name goes in `juegos/esquema.json`, in the `icon`/`tone` enums of `protocolo/esquema.json` (same
   order, checked by `ejecutar.sh`) and in the web catalog. A name longer than 9 characters makes the
   live `state` bigger: `prueba_protocolo` says whether it still fits.
5. The table label (`table_label`) shows in FRENTE, LISTA and MESA and in Montserrat 14 cannot exceed
   106 px (the web editor copies the limit).
6. Run the tests: `juego_validar` and `prueba_juegos_publicados` check rules, aspect, file name and that
   texts fit every view in both languages.

### Add a tone

A field in `Tema` (with a `// tono "x"` comment), a value in `TonoContador` before `Letal`, a `case` in
`tema_tono()`, a row in `s_tonos` of `prueba_tema` and in `S_TONOS`; then the name in the catalog (see
the previous recipe, step 4).

### Add a player color

At the end of the palette and of `color_nombre()`; raise `CONFIG_COLORES` and `TEMA_PALETA`; it has to
pass `prueba_tema`. The palette row (`PAGINA_PALETA_*`) has room for 8: one more must be measured in
`prueba_pagina_menu`.

### Add a layout (a way to show the game)

1. `Disposicion` (`app/config_partida`): its number is what is saved, so add at the end and raise
   `DISPOSICIONES` (and its text in `ui/menu`, `fila_formato_vista_texto()`). Put it in the VIEW dial in
   `s_vistas()` of `config_sumar()` and, if it only works with certain player counts, in the correction
   that lowers it to MESA. Do not reuse `Uno`. Which player counts each view accepts is one table,
   the `VISTA_*` constants and `vista_vale()` in `app/config_partida` (SOLO 1; FRENTE 2 to 4; MESA,
   LISTA and FOCO 2 to 6; DOS Y DOS 4): add yours there and `config_normalizada()`, `config_sumar()`
   and the saved-config check follow. A view that stops being valid falls to MESA (or to SOLO with one
   player).
2. Its VIEW text: `Texto::Disposicion...` in `ui/textos.h` right after the last layout, a row in both
   languages in `ui/textos.cpp` (Montserrat 40, 280 px).
3. `ui/mesa`: cases in the `switch`es of `mesa_asiento()`, `mesa_jugador_en()`, `s_sectores()` and
   `partida_vista()` (no `default`: the compiler lists what is missing) and, if it has seats, their
   table. Texts must stay out of the center (`MESA_CENTRO_LIBRE`).
4. If it rotates text to new angles: `generar_iconos.py`, `ui/pose_mesa` and the tables in `vista_mesa`.
5. `ui/pagina_mesa` and `vista_mesa`; `orbe.ino` (`vista_de_partida()`) only if it is not drawn with
   `VistaMesa`.
6. Tests that walk the layouts: `prueba_partida`, `prueba_menu`, `prueba_textos`, `prueba_guardado`,
   `prueba_gestor_pantallas`, `prueba_mesa`, `prueba_pose_mesa`, `prueba_pagina_mesa`.
7. In the web repository after publishing: its drawing in `orbe_pantalla.js`, the section texts, the English
   name in `textos.js` and `data/placa.json` through `sincronizar_firmware.py`.

### One-player games

`JUGADORES_MIN` is 1 (what a game may ask for) and `MESA_JUGADORES_MIN` is 2 (what the table layouts,
the roulette and the seat tables can draw: the generated resources are indexed from 2). Code that
walks seats, tarjetas or sectors uses the second; with one player `mesa_*` answer "nobody" and the
game is drawn by `Disposicion::Solo`, which is FOCO without cards (`PaginaFoco::solo`, `MESA_SOLO_*`).
Turns pass to the same player and add a round; there is no QUIÉN EMPIEZA, AL AZAR or per-opponent
counter; the end is `EstadoPartida::Pierde`. `pruebas/juegos/solitario.json` is the test game.

### Add a radial menu shortcut

1. `ui/radial`: a value in `TipoOpcionRadial` and an entry in `radial_opciones()`, after counters and
   markers. The radial is one ring, at most `RADIAL_OPCIONES_MAX` (13) options, about 27.7 degrees
   apart; one more fixed shortcut means lowering `JUEGO_RADIAL_HUECOS` (rule `RadialSlots`) or moving
   the icons (`prueba_radial` wants 13 px between selection discs). A shortcut that only shows
   sometimes (PASAR, SCROLLS) still counts in `RADIAL_ATAJOS_FIJOS`.
2. Its icon: a drawing in `RADIAL_ATAJOS` of `generar_iconos.py` (40 px, ink within r 24), regenerate;
   its index in `radial_icono()` of `ui/pagina_radial`.
3. Its name: a `Texto` in `ui/textos` (at most `RADIAL_NOMBRE_MAX`, 136 px in Montserrat 24, both
   languages) and a case in `radial_nombre()`.
4. What it does: a case in the `switch` of `atender_radial()` in the gestor, with its vibration; if it
   goes to another screen, long press must come back. Test in `prueba_gestor_pantallas`.

### Add a marker to a game (no compiling)

1. An object in `markers` of the JSON: a `holder` (a mark, with `adds` if it adds to a counter), a
   `state` (1 to 4 `values`) or a `flag`. At most 4, and counters plus markers at most 8. Optionally
   `"setting": {"type": "toggle", "default": true}` to make it selectable in FORMATO, and `order`.
2. In both languages, raising `version` (the hash changes and the saved game is discarded).
3. Tests: `prueba_juegos_publicados`, `prueba_aviso_marcador`, `prueba_selector`.
4. A new marker type is something else: `TipoMarcador` at the end, its row in `S_TIPO_MARCADOR`
   (`app/juego_json.cpp`) and in `juegos/esquema.json`, its rules at the end of `ReglaJuego`, what its
   byte saves in `app/marcadores` and what its shortcut does in `atender_marcador_radial()`.

### Add an LVGL widget

Set its `LV_USE_*` to 1 in `lv_conf.h` (with what it asks for) and measure the program size.
