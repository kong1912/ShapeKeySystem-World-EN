# Third-party credits and sources

> English translation of [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). The Chinese original is the reference.

World ShapeKeySystem · ShapeKeySystem-World

Copyright (c) 2026 明月别枝 (moon)

The project's original code and documents are under GPL-3.0-only (GNU GPL version 3 only). `LICENSE` in the repository root and `LICENSE.txt` in the install folder have the same content. The components and compatibility data below keep their own licences. MIT in the table only describes the licence of the version used.

## Components built or shipped with the plugin

| Component | Use | Licence and file |
| --- | --- | --- |
| [SafetyHook v0.7.0](https://github.com/cursey/safetyhook/releases/tag/v0.7.0) | Hooking into local rendering | Boost Software License 1.0 · [text](../licenses/LICENSE.SafetyHook) |
| [Zydis v4.1.0](https://github.com/zyantific/zydis/releases/tag/v4.1.0) | Needed by SafetyHook | MIT · [text](../licenses/LICENSE.Zydis) |
| [Zycore](https://github.com/zyantific/zycore-c) and notices in the amalgamated source | Needed by Zydis | [included notice](../licenses/LICENSE.Zycore-Zydis-embedded) |
| [ArmorVariantManager-World](https://github.com/moon135246/ArmorVariantManager-World) | Set name index, character recognition and compatibility with local show/hide data | MIT · [text](../licenses/LICENSE.WorldDiff) |
| [World Makeover](https://github.com/moon135246/WorldMakeover) 1.0.6 | Simplified Chinese NPC name index, based on World Steam 421810 `common/text/chr_names_chS.gmd`, same source as the appearance manager's `NpcNames.inc` | The index code keeps its original [MIT licence](https://github.com/moon135246/WorldMakeover/blob/4ff6ed3cc2e6b3b3847a76f216e0fde9bf25db8e/LICENSE); game names belong to their rights holders |
| [World Plugin Hub](https://github.com/moon135246/WorldPluginHub) SDK v1 | Optional native sub-page registration API | MIT · [text](../licenses/LICENSE.WorldPluginHub) |

SafetyHook uses the release's amalgamated source, and Zydis the 4.1.0 amalgamated source. Download addresses, commit ids and file hashes are kept in `third_party/SafetyHook/dependency-lock.json`. The Hub is used only through its SDK header; the platform program is not included.

## Chinese key name library

[labels.json from Dimcirui / ShapeKeySystem](https://github.com/Dimcirui/ShapeKeySystem/blob/6fdef5b64a10440d44c252b371f9c9344ded4588/reframework/data/ShapeKeySystem/builtin/labels.json) was made by 谛听 (Dimcirui) and that project's contributors. With the original author's agreement, the World version reuses the table, stored as `assets/labels.json` and embedded in the DLL at build time. That data keeps its original rights and is **not** under this project's GPL-3.0-only licence. This permission covers only the Chinese name library here; the repository and public package don't include the upstream face-capture scripts or animation recordings.

> Fork note: because of this, this fork does **not** translate or change `assets/labels.json`.

## Expression profiles and compatibility design

- Thanks to 谛听 (Dimcirui), MK (MonkeySama), Funnyguysmz, Kevin, Motoka and Moon of [Dimcirui / ShapeKeySystem](https://github.com/Dimcirui/ShapeKeySystem). Character key names, aliases and expression mappings follow that project's [character profiles](https://github.com/Dimcirui/ShapeKeySystem/tree/6fdef5b64a10440d44c252b371f9c9344ded4588/reframework/data/ShapeKeySystem/builtin). The World version turns the matches into a local mapping table driven by MT Framework's real joints and poses. REFramework, the upstream Lua plugin and character models are not included.
- Thanks to [Monkeysama / ArmorVariantManager](https://github.com/Monkeysama/ArmorVariantManager) for the full-body preview and interaction ideas. The World version uses its own preview window and renderer.
- World Makeover (appearance manager) is used for optional NPC outfit replacement. It, the variant manager, World Plugin Hub and Stracker's Loader each need installing separately as needed.

## About resources

Panel line drawings and guide pictures are for showing this plugin. Characters, the game, outfit mods, trademarks and project names belong to their owners. Character profiles only describe how to work with existing models; they include neither the models nor permission to use them. The package doesn't provide game models, materials, game shader packs, saves or player settings.

Project page: [ShapeKeySystem-World](https://github.com/moon135246/ShapeKeySystem-World)
