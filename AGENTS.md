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
- One warning of the bench is expected: the tile is two columns wide, so it does not fit `waveshare43-portrait` (1 x 4).
- `store.png` is the picture on the Plugins page. `tools/store_image.py` lays out only plugins with a 1x1 tile and would
  replace it with a plain icon, so do not run it as it is: this one was made with that tool's `picture()` from the
  bench's `page-1` pictures of `jc8012p4a1` (light), `guition` (dark) and `cyd` (light).
- `images/` holds the README's pictures: the bench's `page-1` of `guition`. Copy them again when the look changes.
