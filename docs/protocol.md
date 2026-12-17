# The Orbe USB protocol

How the board talks to a computer: the web (installer, editor, Games, Live), the scripts in
`herramientas/` and any program you write. Protocol 3: JSON-RPC 2.0, one message per line.

The methods, their parameters, results and errors, the events of the live feed and the format of
the game history files are documented in the [Reference](https://orbe.fardel.es/en/referencia/protocolo/)
on the web. It is generated from two files in this repository, which are the source of truth
(the firmware and the web both have to follow them):

- [`protocolo/openrpc.json`](../protocolo/openrpc.json): the methods, in OpenRPC 1.3.2.
- [`protocolo/esquema.json`](../protocolo/esquema.json): a JSON Schema for every request, result,
  error, event and history line. `openrpc.json` points to it with `$ref`.

Names that travel on the wire (methods, fields, events, rule codes) are in English. The
`description` fields of both files are in English too, one line each; internal notes go in `$comment`.

## Transport

- **USB** (the CDC of the ESP32-S3): `/dev/ttyACM0` on Linux, `/dev/cu.usbmodem...` on macOS and
  `COMn` on Windows; from a web page, Web Serial. The baud rate does not matter (native USB).
- **Lines**: one message per line, UTF-8, ending in `\n` (a `\r` before it is ignored). Each
  message is a single-line JSON object.
- **What is not a message**: since 0.76 the board no longer writes debug text on the port (that
  channel is only for the protocol): its debug lines are the [log](#logs), which comes out as
  `log.event` notifications only after `log.start`. A client must still ignore any line that does not
  start with `{`: the ROM of the ESP32-S3 writes its own boot messages before the firmware runs,
  and older firmware (before 0.76) wrote plain text lines.
- **Sizes**: the board reads lines of up to **512 bytes** (`PROTOCOLO_LINEA_MAX` in the code); a longer one is dropped and answered with error `-32600`. Lines from the board can
  be much longer (the `state` of the live feed is up to 4094 bytes), so a client should not cap
  what it reads below 8 KB.
- **One at a time**: wait for the answer before sending the next request. The board serves requests
  in order and its input queue is small (1024 bytes). While it builds the answer to `history.list`,
  another request gets `-32001` (`Busy`). Notifications from the board can arrive at any time,
  including between a request and its answer.
- **Bluetooth LE** (since 0.77): see the [next section](#bluetooth-le). The messages are the same.
- **Other transports**: the messages do not depend on USB or Bluetooth. If a WebSocket transport
  (Wi-Fi) is ever added, each WebSocket message will be one message of this protocol, without the
  `\n`. It does not exist today.

### Bluetooth LE

Available when `orbe.version` says `"ble": true` and the user has DEVICE › BLUETOOTH on.

- **Name**: the board advertises as `ORBE-XXXX` (the last two bytes of its Bluetooth MAC, in hex). A
  client filters by the service UUID.
- **Service** `6f72be00-5d1a-4c3e-9b8e-0a1c2d3e4f50`, with two characteristics:
  - **RX** `6f72be01-5d1a-4c3e-9b8e-0a1c2d3e4f50`: the client writes the lines here. Write **with
    response**, in pieces of up to MTU - 3 bytes (509 with the MTU of 517): without response, Chrome on
    macOS drops data without telling.
  - **TX** `6f72be02-5d1a-4c3e-9b8e-0a1c2d3e4f50`: the board notifies its lines here, in pieces of up
    to MTU - 3 bytes. Subscribe (start notifications) and keep the subscription for the whole session.
- **MTU**: the board asks for 517; the real one is negotiated with the computer.
- **Lines**: the same as over USB (`\n`-terminated JSON, up to 512 bytes per request). A line is
  built from the pieces in order.
- **One connection at a time**, and one transport at a time: while someone is linked the board
  does not advertise, and the USB and the Bluetooth alternate, never mixing two requests. The board
  answers over the transport of the last complete request; the live feed follows it.
- **Accepting on the board**: when a computer links, the board asks on its screen (TAP TO CONNECT, HOLD: NO). What the
  client writes before the answer is kept (up to 2 KB) and served once it is accepted, so a client
  sends **one** `orbe.version` and waits for it (up to 35 s: 30 s to answer plus the time to open).
  If the user refuses, or 30 s pass, the board drops the connection. After a refusal it does not
  advertise for 10 s.
- **Cut**: with no complete request for 10 minutes the board drops the link; the live feed counts as
  activity. Dropping the link also stops the live feed. The next access asks again. Turning
  BLUETOOTH off on the board drops the link too.
- **Asleep, it does not advertise**: the board stops advertising when it starts its sleep cycle and
  resumes when the screen turns on. A board with someone linked does not sleep. With no games
  (NO GAMES) there is no Bluetooth.

## Messages

[JSON-RPC 2.0](https://www.jsonrpc.org/specification), without batches (a line starting with `[`
is not looked at, like any line that does not start with `{`).

- **Request** (computer to board): `{"jsonrpc":"2.0","id":7,"method":"games.list"}`, with a
  `params` object if the method takes any. `id` is an integer from 0 to 2^31-1 or a string of up
  to 32 characters; the board returns it unchanged.
- **Response** (board to computer): `{"jsonrpc":"2.0","id":7,"result":{...}}` or, on failure,
  `{"jsonrpc":"2.0","id":7,"error":{"code":-32004,"message":"Full","data":{...}}}`. `message` is
  for people: what counts is `code` and `data`.
- **Notification** (board to computer, no `id`): `{"jsonrpc":"2.0","method":"live.event","params":{...}}`.
  It is not answered. The computer does not send notifications: a request without `id` is ignored.

```
→ {"jsonrpc":"2.0","id":1,"method":"orbe.version"}
← {"jsonrpc":"2.0","id":1,"result":{"version":"0.76.0","protocol":3,"format":9,"history":4,"live":4}}
```

## Versions

`orbe.version` says what the board can do:

| Field | What it is | It goes up when |
|---|---|---|
| `version` | The firmware version (`MAJOR.STEP.FIX`) | Every release |
| `protocol` | The methods and their messages: 3 | A method, a field or the meaning of something is removed or changed |
| `format` | The game JSON format (`juegos/esquema.json`): 9 | A game gets keys that an older board would reject |
| `history` | The saved game history files: 4 | The header, an event or the closing line changes shape |
| `live` | The live feed (the `state` and the events that only go out live): 4 | The `state` or one of those events changes shape |
| `board` | Optional: which board it is, `s3-knob-lcd-1.8` or `p4-knob-amoled-1.75` | It is only added (0.81): a board without the field is the S3 |
| `ble` | Optional: `true` if the board can speak the protocol over Bluetooth LE (the capability, not the setting) | It is only added (0.77): it never makes `protocol` go up. A board without the field has no Bluetooth |
| `print` | Optional: `true` if the board keeps scrolls and can print them (`scrolls.*`; the capability, not whether a printer is paired) | It is only added (0.78): it never makes `protocol` go up. A board without the field has no scrolls |
| `fields` | Optional: `true` if the board keeps scrolls with fields and writes their values when printing | It is only added (0.83): a board without it gets scrolls with the fields already written |

The constants are in `firmware/orbe/src/app/version.h`.

## Compatibility

The protocol itself has no backward compatibility: the web and the tools talk to the current firmware,
and a board older than 0.66 (before JSON-RPC) is updated with the installer, which flashes it with
esptool and does not need to talk to it. Inside that rule, so that nothing breaks silently:

- **Adding does not break.** A new method, a new field in a result, an event or the `state`, or a
  new event type does not change any number. A reader **ignores the fields and events it does not
  know**.
- **Changing or removing does.** The number of whatever changed goes up, and a client checks that
  number before relying on it. There is no second protocol inside the firmware: if something breaks,
  the web keeps talking to the previous version for a while.
- A method the board does not have answers `-32601`, so a client can find out without reading the
  version.
- **Loosening a reading, or removing a validation rule, changes no number.** The old reader may
  reject what a newer board writes; that is accepted.

What happens with what the board keeps, when the firmware is updated (0.76 on):

- **Games.** Every game has `"format": N`, the lowest format its keys need (`orbe.version` says the
  one the board reads; the web editor sets it). The format only grows by adding; a break is the
  exception and comes with a migration. The board does not convert anything: a game with a format
  newer than its own is rejected with error `-32003` and rule `Format`, whose `data` carries `format`
  (what the game asks for) and `supported` (what the board reads); a game without `format` is
  rejected as a shape error (`Missing`, `format`). Games from older formats are converted by the web
  (one function per step N to N+1, chained), both when a game is opened and when the installer
  updates a board: it reads the games on the board with `games.read`, converts them and sends them
  again. Before sending, the web compares the game's format with `orbe.version` and offers to update
  the board instead of sending.
- **One-player games (format 9).** A game may ask for `players` with `min` 1 (before, 2 was the
  lowest). With one player the board shows the `Solo` view (`view` 6 in a history header), there is no
  last-standing winner and no draw: when the only player is out the game ends with `result` `loss`,
  `p` 0 and `cause` `last_standing` (in the `end` event, the `state`'s `end` and the history's closing
  line). `players` and the per-player lists (`names`, `values`, `colors`...) may have one element.
  Nothing else in the history or the live feed changes shape, so `history` and `live` do not go up.
- **History.** The board does not delete game history files of another format on start-up: it keeps
  them, writes new ones in the current format and drops the oldest when there are more than 20.
  `history.list` lists every file whose first line is a readable header and gives its `format`; for a
  format other than `history` in `orbe.version`, only `n`, `uid`, `game`, `hash`, `size`, `crc` and
  `format` can be trusted (`status` is `unfinished`, `dur` and `turns` are 0). The web reads the
  current format and the previous one.
- **Settings and configuration.** The FORMATO choices of each game (`config`) and the screen settings
  (`ajustes`) are migrated to the new layout when a firmware reads an older version of them; only
  versions older than the oldest one kept (`GUARDADO_CONFIG_DESDE`) fall back to the defaults.
  `docs/development.md` (What is saved) says how a new version is added.
- **The game in progress** may be dropped when the layout of what is saved with it changes (and
  always when the hash of the active game changes). `ORBE_PARTIDA_DESDE` in `version.h` is the oldest
  firmware version whose game in progress this version still resumes; `publicar_firmware.py` copies
  it into the installer manifest (`partida_desde`) and the installer warns "This version does not
  keep the game in progress." when the board runs an older one.

## Games on the board

`games.list` lists them (valid or not, with the reason). `games.send` and `games.chunk` send one.
`games.read {id, offset}` reads the JSON of a game on the board, valid or not, in pieces of up to 256
bytes that never split a character (read from offset 0 until `end` is `true`); the text is the one
stored, so the hash of the canonical JSON is the hash `games.list` gives. `games.delete` removes it.

## Scrolls on the board

From 0.78, a board that says `"print": true` keeps scrolls: small 1-bit images of a game, to print on a
pocket thermal printer. Each game holds up to 16 scrolls and 96 KB of flash for them (counted in whole
4 KB blocks); deleting a game deletes its scrolls.

- **The image** is 384 dots wide and 1 to 800 rows tall, 48 bytes per row (bit 0 of each byte is the
  leftmost dot, 1 is black), the rows one after another, compressed with PackBits (the byte RLE of
  TIFF): a control byte `c` from 0 to 127 copies the next `c + 1` bytes; from 0x81 to 0xFF (−127 to −1)
  repeats the next byte `1 − c` times; 0x80 is not valid. The board only accepts data that unpacks to
  exactly `h × 48` bytes using all of it. At most 38700 bytes (the worst case of 800 rows).
- `scrolls.list {game}` gives `max`, `bytes_max`, `used` and the scrolls (`id`, `name`, `order`, `h`,
  `size`, `crc`, `valid`), lower `order` first. A scroll saved by a newer firmware that this one cannot
  read comes with only `id`, `size` and `valid: false`; it is never deleted on its own, but
  `scrolls.delete` removes it.
- `scrolls.send {game, id, name, order, w, h, size, crc}` and then `scrolls.chunk {offset, data}` send
  one, like `games.send` and `games.chunk`, but `data` is 1 to 256 bytes in base64 and `offset` counts
  bytes of the compressed image. `name` is up to 16 characters of ASCII 0x20 to 0x5F. The last piece
  answers `new`, `replaced` or `same` (same image, name and order). A 17th scroll, or one that would
  pass 96 KB or leave the flash without room, is `Full`. Any other request abandons a scroll half sent.
- `scrolls.delete {game, id}` removes one.
- **Fields** (0.83, when `orbe.version` says `"fields": true`): `scrolls.send` with `fields` (1 or 2)
  sends a scroll whose numbers or words change from copy to copy. The data are then a little-endian
  `u16 M`, the META (`M` bytes, at most 8192) and the image compressed as above, without the lines
  that name a field; at most 46894 bytes, and `size`, `crc` and `offset` count all of them. The META
  holds the fields (a number from −99999 to 99999 with its step and start, or a list of up to 20
  options of up to 24 letters; chosen on the board or drawn for each copy) and up to 16 lines of
  text with `{n}` where field `n` goes, with their centre, baseline, size (20, 28, 40 or 60) and
  weight (Montserrat Medium or SemiBold). The board writes those lines with its own fonts when it
  prints. The exact bytes are in `firmware/orbe/src/app/scrolls_campos.h` and an example in
  `protocolo/datos/scroll_campos_1.bin`. A META that is not valid, or that does not hold `fields`
  fields, is `Invalid`. `scrolls.list` gives `fields` for such a scroll; a board before 0.83 lists it
  as `valid: false`.
- Printing is done on the board (TOOLS › SCROLLS), never through the protocol: there is no
  `scrolls.print` nor `scrolls.read`. While it prints, the board drops a Bluetooth link with the web
  and does not advertise; over USB, the protocol keeps working.

## Logs

The board's debug lines (what it used to print on the port) go through one function in the firmware
(`log_info`, `log_warn`, `log_error`: `docs/development.md`, «Logging»). They are not sent on their own:
`log.start` turns them on and `log.stop` off, like `live.start` for the live feed. Each line is a
notification `log.event` with `{area, level, text}`: `area` is a lowercase word (`juego`,
`guardado`, `lvgl`...), `level` is `info`, `warn` or `error`, and `text` is Spanish, up to 160
bytes, without a line break. The board keeps the last 4 KB of lines, start-up included, and `log.start`
sends them first: after the answer come the old ones and then the new ones, a few per loop so as not
to get in the way of answers or the live feed. When the board is short of room in its output queue the
lines wait. The texts can change between versions without notice: they are for people, not for programs.
`herramientas/protocolo/terminal.py --logs` shows them.

## Checking it

- [`protocolo/conversaciones/`](../protocolo/conversaciones/): reference conversations with a board
  in a known state (`→` is sent, `←` is the answer, `@` prepares the board). The firmware repeats them
  on the PC and the web's simulated board does too: if either changes by accident, a test fails.
  See [`protocolo/README.md`](../protocolo/README.md).
- `herramientas/protocolo/comprobar_protocolo.py` (run by `pruebas/ejecutar.sh`) checks that the
  conversations and the sample history files follow the schema, that the schema has descriptions and
  valid examples, and that `openrpc.json` agrees with the schema, `version.h` and the conversations.
- `herramientas/protocolo/terminal.py` talks to a board by hand (`--logs` shows its log); `orbe_usb.py` is a small client
  library that `enviar_juego.py` and `leer_partidas.py` use.
