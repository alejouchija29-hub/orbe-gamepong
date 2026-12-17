# protocolo/

What makes the board protocol checkable ([docs/protocol.md](../docs/protocol.md)):

- `esquema.json`: the JSON Schema of every message, of the `params` and `result` of every method, of
  the events and of the history lines (format 4).
- `openrpc.json`: the methods in OpenRPC 1.3.2; their shape lives only in `esquema.json` (`$ref`).
- `conversaciones/*.txt`: reference conversations, with a board in a known state.
- `datos/`: the files the conversations use (a saved history).

`herramientas/protocolo/comprobar_protocolo.py` (run by `pruebas/ejecutar.sh`) checks that the
conversations and data follow the schema and JSON-RPC, that the schema has `description` and valid
examples (literals from the conversations and the history, except those in `SIN_FUENTE`: events that
appear in none) and that `openrpc.json` agrees with the schema and the conversations. `description`
fields are in English, one line; internal notes go in `$comment`. In the conversations, every
request with an id has exactly one response before the next, with the same id. It does not talk to the
board: that the board complies is tested by the firmware on the PC and by the web's simulated board,
which replay every conversation and compare what comes out.

## Conversations

One line per thing, by its first character:

| Starts with | What it is |
|---|---|
| `#` | A comment |
| `@` | An action on the board (below): prepare it or do something to it |
| `→` | What is sent to the board, as is (it may not be JSON, to test errors) |
| `←` | What the board answers: a response or a notification |

Blank lines do not count. The `@` lines at the start prepare the board before the first request; if
there are none, the board is empty (SIN JUEGOS, no games saved, no names).

When comparing with what the board says:

- The `message` of errors is not compared (it is for people).
- `version` in `orbe.version` is the firmware under test: its shape is compared, not its value.
- After a `→` that gets no answer (a notification, a line that is not protocol) the board sends
  nothing until the next `→`.

## Actions

| Action | What it does |
|---|---|
| `@ juego <path>` | The board has that game, compacted (JSON without spaces). The first is the active one |
| `@ historial <path>` | The board has that saved game, with the number in its header |
| `@ partida` | A game has just started in the active game, with the factory config: with turns, P1 starts (turn 1, clock at 0); on the game screen, with the dial on P1 and the main counter |
| `@ rueda <n>` | The dial turns `n` steps (negative is down) |
| `@ segundos <s>` | `s` seconds pass (groups of turns close, the clock runs) |
| `@ pasar` | PASS |
| `@ dado <faces> <v> [v ...]` | A roll of one to four dice of `<faces>` faces with the value of each: a `dice` goes out live (`v` is the total and, with two or more dice, `rolls` has each value) |
| `@ log <info\|warn\|error> <area> <text>` | The board writes that line in its debug log (app/log); if `log.start` was called, it comes out as `log.event` |
| `@ marcador <id> [p]` | Marker `<id>` of the active game changes, as on the board. A mark moves to `p` (without `p`, to nobody), with its `marker` and, if it adds (`adds`), a `change` per side with the same `t`; a state goes to the next value; the yes/no of `p` flips. If it was OFF, it is first turned ON (as choosing it in FORMATO) |

A new action is added here, in `ACCIONES` of `comprobar_protocolo.py` and in whoever replays the
conversations (the firmware test and the web's simulated board).
