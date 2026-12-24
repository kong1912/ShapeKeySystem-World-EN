# Fork notes

This repository is an English fork of [moon135246/ShapeKeySystem-World](https://github.com/moon135246/ShapeKeySystem-World).

## What this fork changes

Only these files are added. Nothing from the original is edited, moved or deleted:

| File | What it is |
| --- | --- |
| `.github/README.md` | English README. GitHub shows this on the repo page instead of the Chinese `README.md` |
| `en/BEGINNER_GUIDE.md` | New plain-English guide for first-time modders |
| `en/USER_GUIDE.md` | Translation of `发布/使用说明.md` |
| `en/CHANGELOG.md` | Translation of `CHANGELOG.md` |
| `en/LICENSE_STATUS.md`, `en/THIRD_PARTY_NOTICES.md` | Translations of the licence notes |
| `en/docs/*.md` | Translations of `docs/` (build, architecture, MHWKEYS format, validation) |
| `en/sdk/*.md` | Translations of `sdk/` (plugin API, eye shape snapshot, combination editing) |
| `en/examples/english_names_mmd.json` | Example file that shows English names for common MMD face keys in the panel |
| `en/FORK_NOTES.md` | This page |

Not changed, on purpose:

- **The plugin code and DLL.** The in-game panel is still Chinese. An English panel needs the code changed and the DLL rebuilt on Windows with Visual Studio 2022 Build Tools, then tested in game.
- **`assets/labels.json`** (the built-in Chinese key name library). It belongs to Dimcirui's project and is used with permission; it is not under GPL, so we don't modify it.
- Code comments are already in English in the original.

Because the fork only adds new files, updates from the original merge without conflicts.

## Keeping up with the original

The original gets updates almost daily. To pull them in:

1. On GitHub, open this fork and click **Sync fork → Update branch**. That's all, since our files don't clash with theirs.
2. When the original changes its docs, the English pages here go out of date. Compare the original's changes with:

   ```
   git diff <last synced commit> upstream/main -- README.md CHANGELOG.md docs sdk 发布/使用说明.md
   ```

   and update the matching files in `en/`.

Each translated page says at the top which original file it comes from. The translation was last matched to **v1.1.3** (commit `09c4dc2`).

## Licence

The original code and docs are GPL-3.0-only, © 明月别枝 (moon). The translations here are a modified version of those docs and are under the same GPL-3.0-only licence. The Chinese originals stay the reference text. See [LICENSE_STATUS](LICENSE_STATUS.md) and [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md) for parts with other terms (art, screenshots, the Chinese name library).

Plugin bugs go to the [original issues page](https://github.com/moon135246/ShapeKeySystem-World/issues).
