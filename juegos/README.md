# Game format

The games themselves live in their own repository, [orbe_games](https://codeberg.org/deimian86/orbe_games):
the published games, how to write one, how to check it and the trademark notice. The firmware has no
game inside: the board reads the active one from its storage, and the web installer or editor sends
them. This folder keeps what the firmware owns: the format.

## The format

[`esquema.json`](esquema.json) (JSON Schema 2020-12) describes every key of a game, with examples;
the [Reference](https://orbe.fardel.es/en/referencia/) on the web is generated from it. The
firmware validates what it receives, not the schema; the tests check that the schema agrees with the
firmware. The format version (`format` in `orbe.version`) is 8. Every game carries `"format": N` (the
lowest format its keys need; the web editor sets it): a board with a lower format rejects the game and
says which one it needs, and the web converts older games to the current format (see
[protocol.md](../docs/protocol.md), «Compatibility»). When the format goes up, the games in
orbe_games are updated in the same step.

`pruebas/ejecutar.sh` checks the published games (valid, every text fits, the same in every
language, they follow the schema) in `ORBE_JUEGOS` or in `../orbe_games/official` (the official games, each in `<language>/<id>/<id>.json`) when orbe_games is next to this
repository; without them those checks are skipped. `comprobar.sh` of orbe_games runs them on its official games.
The other tests use their own test games in `pruebas/juegos/` (born from the 0.80 games, kept fixed).

## Scrolls

A game can carry scrolls (from 0.78): small 1-bit images the board keeps to print on a pocket thermal
printer. They travel next to the game, in a `scrolls/` folder with one `<id>.png` per scroll (1 bit,
384 dots wide, 1 to 800 rows) and a `scrolls.json` that lists them (`id`, `name`, `order`), described
by [`esquema_scrolls.json`](esquema_scrolls.json). A game holds at most 16 scrolls and 96 KB of them.
The board does not read the package: the web (or a tool) compresses each image and sends it with
`scrolls.send` (see [protocol.md](../docs/protocol.md), «Scrolls on the board»). Deleting a game
deletes its scrolls.
