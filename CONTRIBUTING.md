# Contributing

Thanks for wanting to help. Orbe is a small personal project, so keep changes small and say why.

## Propose a game

Games are JSON files, no code needed, in their own repository,
[orbe_games](https://codeberg.org/deimian86/orbe_games): how to write and check one is in its README.
Build it in the [web editor](https://orbe.fardel.es/en/editor/), which
validates it as you go, or by hand following the [Reference](https://orbe.fardel.es/en/referencia/juegos/)
and `juegos/esquema.json`. Games with a trademarked name are named only to say what they are for: no
logos, artwork, rules text or cards.

## Propose code

- Read [docs/development.md](docs/development.md) first: the layers, and the recipes for the usual
  additions.
- Run the tests before sending anything:

  ```bash
  pruebas/ejecutar.sh              # g++ on the PC, no board needed
  SANEAR=1 pruebas/ejecutar.sh     # also with AddressSanitizer and UBSan
  arduino-cli compile firmware/orbe --build-path build/orbe
  ```

- To see what the board says while you try something, run `python3 herramientas/protocolo/terminal.py
  --logs`: the board's debug log, start-up lines included, over the same USB port. Write debug lines
  with `log_info`, `log_warn` or `log_error` (`app/log.h`), never with `Serial.print`
  (`docs/development.md`, «Logging»).
- If you change the USB protocol, update `docs/protocol.md` rules, `protocolo/esquema.json`,
  `protocolo/openrpc.json` and a conversation in `protocolo/conversaciones/`, and raise the matching
  number in `firmware/orbe/src/app/version.h` if you remove or change something (adding raises nothing).
  A game that needs a new key raises `ORBE_FORMATO` and its `"format"`, and the web needs a migration
  for the games of the previous format (`docs/protocol.md`, «Compatibility»).
- The [web](https://codeberg.org/deimian86/webs) keeps a copy of what it needs from the firmware
  (games, schema, protocol, texts, fonts measures). If your change affects those, say so in the pull
  request: the web has to be synchronized after it.
- Do not commit generated files by hand (`src/recursos/`, `src/terceros/montserrat/`): change the
  generator and run it. Do not commit binaries or flash dumps.
- Test switches such as `INACTIVIDAD_PRUEBA_RAPIDA` must be 0 in what you send.

## Style

- **Language.** Comments and commit messages can be in Spanish or English. What travels through the
  protocol (methods, fields, events, rule codes) is in English, and so is the public documentation
  (README, CHANGELOG, CONTRIBUTING, `docs/`).
- **Commits.** One short line, no body needed, describing what changed. One logical change per
  commit.
- **Code.** C++ except where C is needed (ESP-IDF drivers); types in PascalCase, the rest in
  snake_case, private members with a trailing `_`, file statics with `s_`, macros in capitals with
  the module prefix. No `delay()`. The tests build with `-Wall -Wextra -Wshadow -Werror`.

## License of contributions

Orbe is under [GPL-3.0-or-later](LICENSE). By sending a contribution you agree that it is released
under the same license. Do not send code you cannot license that way; third-party code goes in
`src/terceros/` and `THIRD_PARTY.md` with its own license.
