# English in-game panel

The fork's plugin shows its panel in English. It works like this:

- `src/EnglishUI.cpp` is the only code added to the plugin. When the panel puts text on screen (window captions, buttons, lists, drop-downs, drawn labels, message boxes), it swaps Chinese text for English using a table. It changes only this plugin's own calls, never the game or other plugins.
- The table is [`ui_en.tsv`](ui_en.tsv): about 600 lines of `Chinese<TAB>English`. `src/EnglishUI_table.inc` is made from it with `python en/ui/gen_table.py en/ui/ui_en.tsv src/EnglishUI_table.inc`.
- The only change to an original file is one added file name in `build.cmd`.

## Fixing or adding a translation without rebuilding

Make a text file `nativePC/plugins/WorldShapeKeys/ui_en.tsv` (UTF-8). Each line: the Chinese text, a Tab, then your English. Lines starting with `#` are ignored. Your lines win over the built-in ones. Restart the game to load it.

## Going back to the Chinese panel

Create an empty file named `chinese_ui` (no extension) in `nativePC/plugins/WorldShapeKeys/` and restart the game.

## What stays Chinese for now

- **Armor set names and NPC names** (about 550 armor and 120 NPC names). The plugin has them only in Chinese. English names can come from the game's own English text files later.
- **Shape key names in "Chinese" name mode.** These come from Dimcirui's name library. Switch the name button to "Original" to see the model's own names, or use your own names file (see the [beginner guide](../BEGINNER_GUIDE.md#show-english-key-names-without-rebuilding)).
- **Some hover tooltips**, which the panel builds in a way this layer can't reach.
- Text you type, and the text of preset drafts, is never changed on purpose, so preset files keep working.

## After an update from the original

New Chinese text that moon adds shows in Chinese until it gets a line in `ui_en.tsv`. To find new text, extract the Chinese string literals from `src/` again and compare with the table.

## Building

The GitHub workflow [`english-ui.yml`](../../.github/workflows/english-ui.yml) builds the DLL on Windows, runs the English layer test (`test_english_ui.cpp`) and the original offline tests, and uploads `WorldShapeKeys.dll` as a download. To build yourself, follow [BUILD](../docs/BUILD.md).
