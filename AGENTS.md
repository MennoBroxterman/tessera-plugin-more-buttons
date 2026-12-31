# button_row: a plugin for Tessera

This repository is one plugin for Tessera, the ESP32 touch screens for Home Assistant. Its rules, its docs and its
tools live in the plugins repository: clone it beside this one, then read its AGENTS.md before you change anything.

```sh
git clone https://github.com/MaxGramser/tessera-plugins ../tessera-plugins
```

- The rules and the order to read the docs in: `../tessera-plugins/AGENTS.md`.
- Check the plugin, after every change: `python3 ../tessera-plugins/tools/check.py .` (must print `button_row: ok`).
- See what it draws on every kind of screen, after every change to its C++, its manifest or `preview.yaml`:
  `python3 ../tessera-plugins/tools/preview.py . --strict` (`--setup` once first; `../tessera-plugins/docs/PREVIEW.md`).
  The first build of each screen takes minutes. Read the findings it prints, `.preview/summary.json` and the pictures in
  `.preview/`, fix what it says, and run it again until it ends without a warning.
- `row` and `own` are two columns wide, so the bench says they are not on `waveshare43-portrait` (1 x 4). That is right.
- `own` has 24 options, the most a tile may have: a new one there needs another to go.
- `to_code` stays readable for the app's editor (Tessera's `web/wasm/plugin_wiring.py`): what only a screen's build can do
  is in `add_icons`, behind `screen_icons`. Check it with Tessera's `web/wasm/build_plugin.py`.
- `store.png` is the picture on the Plugins page. `tools/store_image.py` repeats one tile on it, so this one was made
  with that tool's `picture()` from the bench's pages: `jc8012p4a1` page 1 (light), `guition` page 2 (dark), `cyd` page 1
  (light).
- `images/` holds the README's pictures: the bench's pages 1 and 2 of `guition`. Copy them again when the look changes.
