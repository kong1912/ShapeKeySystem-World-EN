# Monster Hunter: World / Iceborne – ShapeKey System (English fork)

> **This is an English fork** of [moon135246/ShapeKeySystem-World](https://github.com/moon135246/ShapeKeySystem-World) by **明月别枝 (moon)**. The plugin, its code and its releases are moon's work. This fork only adds English translations and beginner docs in the [`en/`](../en/) folder. The original Chinese README is [README.md](../README.md) and stays the reference. Download the plugin from the [original releases page](https://github.com/moon135246/ShapeKeySystem-World/releases/latest). Please report plugin bugs to the [original issues page](https://github.com/moon135246/ShapeKeySystem-World/issues), not here.
>
> **New to modding?** Start with the [Beginner guide](../en/BEGINNER_GUIDE.md). What this fork changes and how it stays up to date: [Fork notes](../en/FORK_NOTES.md).

Makes the shape keys inside outfit mods follow your hunter's expressions. When the character blinks, talks or moves their eyes, the plugin maps the game's face movement onto the model. You can also adjust one key on its own, or open the expression mirror to see the face from the front.

**Release 1.1.3** · [Download package](https://github.com/moon135246/ShapeKeySystem-World/releases/download/v1.1.3/ShapeKeySystem-World-v1.1.3.zip) · [Release page and checksums](https://github.com/moon135246/ShapeKeySystem-World/releases/latest) · [Full user guide](../en/USER_GUIDE.md)

**Mesh flicker fix**: used together with the appearance manager, some outfits flickered at the moment the expression updated, and the face could go black for a moment. 1.1.3 fixes the cases reproduced this time; existing models don't need re-exporting. [In-game and offline checks](../en/docs/VALIDATION.md)

**Adjustable export starting values**: the starting values set by the outfit author are kept. Even if the variant manager set a key to 1, you can turn it down to 0 or a fraction on the Expression page. Change the target value in the variant manager again to hand control back to it.

**Vertex buffer compatibility**: if an old version kept showing "Part retry" on outfits with shape keys and the log shows `unsupported vertex heap`, update to 1.1.3 and keep DirectX 12 on. No per-graphics-card outfit setup is needed. [Tests and scope](../en/docs/VALIDATION.md)

**Separate face models**: hunter outfits that use their own face, such as Claire or Ryu, can use shape keys on the face MOD3. The panel tells face and head apart and calibrates blinking for each eye. [Model requirements](#separate-face-models)

**Per-area tuning**: in Expression → Show advanced settings, tune blink, brows, eye open and squint, gaze, mouth shape and mouth corners separately. To only make the mouth open wider when talking, adjust mouth shape alone. [Settings and saving](../en/USER_GUIDE.md#tuning-the-automatic-expression-by-area)

**Endfield**: recognises ARKit-extended models with their own vowel keys. Passed offline mapping tests; in-game pictures of finished mods are still to be checked. [Scope](../en/docs/VALIDATION.md)

**Mizuki**: with the original key names kept, 41 bindings match automatically. Left and right blinks, smiling eyes, brow shapes, gaze in four directions and five mouth shapes follow the game. Tongue out can be test-played or bound to a motion. [Notes](../en/USER_GUIDE.md#character-profiles-and-the-control-file)

**Same-name key merge**: relative keys with the same name on one character and one outfit share a row. One main slider adjusts face, eyes and shadow together. Click the arrow at the start of the row to expand and adjust one mesh alone. [How it works and saves](../en/sdk/COMBO_EDITING.md#merging-same-name-keys)

Pick a character in Face edit, search key names and try them, then combine keys in Key groups. You can also set rule conditions, edit animations, set up drivers, connect face capture and manage presets. See [Panel and preset examples](../en/sdk/COMBO_EDITING.md) and [Plugin integration](../en/sdk/INTEGRATION.md).

Requirements: Windows x64, Monster Hunter: World / Iceborne Steam 15.23.00 (build 421810), Stracker's Loader, and DirectX 12.

> **You need a matching outfit mod.** 1.1.3 supports MHWKEYS v1. For normals that change with the expression, the author must supply a model in [MHWKEYS v2](../en/docs/MHWKEYS.md) with moving normals. Both the game and the expression mirror use that data. The package doesn't include outfits, the Blender add-on, a face-capture bridge or sample recordings.

<p align="center">
  <img src="../docs/images/panel.png" width="69%" alt="Shape key panel with the eye area and left-eye close key selected">
  <img src="../docs/images/mirror.png" width="28%" alt="Separate expression mirror with face framing and camera tools">
</p>

<p align="center"><sub>Bath outfit example · left: manual adjusting; right: automatic follow. Panel and mirror each taken from test footage. The panel itself is in Chinese.</sub></p>

## How to use (mod users)

### 1. Install and open

1. Install a Stracker's Loader that matches your game version, plus what it needs, and turn on DX12 in the game options.
2. Close the game, download and unzip **ShapeKeySystem-World-v1.1.3.zip**. Merge its `nativePC` into the game root folder, where `MonsterHunterWorld.exe` is. You should then have `nativePC/plugins/WorldShapeKeys.dll`.
3. Install a mod with shape keys as its author says. Wear that outfit in the game, then watch the face in the save-select preview or after entering a hub. With the built-in profiles you usually don't need to open the panel or save anything.

| Setup | Open the panel |
| --- | --- |
| This plugin on its own | Press **PgDn (Page Down)** while the game is in front to open or close it |
| Connected to [World Plugin Hub](https://github.com/moon135246/WorldPluginHub) | Press **Home** or **F9** and choose "ShapeKey System" (形态键系统). If you changed the hotkey, use the platform's setting |

The Hub is optional. When connected, only the platform opens and closes it, and the shape key plugin doesn't listen for PgDn or F8. GitHub's automatic **Source code** files are the source; to install the game plugin, take the ZIP with the version number above.

### 2. Watch one blink

The plugin corrects eyelid movement automatically from the native hunter's eye shape. Watch a natural blink at the default 100% first, then adjust the [blink strength](../en/USER_GUIDE.md#blink-strength) if needed.

- Check the set, mesh and number shown under "Current equipment" (当前装备). If the profile doesn't fit, click "Auto-detect character" (自动识别角色) or pick a character profile by hand.
- Click "Open expression mirror" (打开表情镜) and choose "Face" (面部). Left-drag to rotate, right-drag to pan, wheel to zoom, double-click to reset. You can also view half or full body, or click the up arrow in the top right to keep only the mirror.
- On the Expression (表情) page, click the eyes on the line drawing. With Shinano as the example, search "左眼" (left eye) or `eye_close_L`, select "Left eye: close" (左眼：闭眼), drag the weight slider right and watch the character's left eye.
- Click **Resume follow** (恢复跟随) and the key goes back to its original driver. Click the eye area again to clear the category. To keep custom bindings or manual values, click "Show advanced settings → Save profile" (展开高级设置 → 保存方案).

### 3. The new tool pages

- With the original author's permission, the [Chinese key name library of the RE shape key project](../en/THIRD_PARTY_NOTICES.md) is built in; REFramework isn't needed. Click "中文 ⇄" to switch between original names, both, and Chinese.
- Open Face edit (捏脸) and choose your hunter, a teammate or an NPC from "Edit character" (编辑角色). The list shows character names, equipment with shape keys and key counts. Hover over a character to see its number and instance.
- To make several keys change together, adjust them in Face edit, click "Add tried keys" (加入已试调键), edit them in Key groups (键组), and when the preview looks right save it in Preset manager (预设管理). You can also use the [example presets](../sdk/examples/).
- Face capture needs an outside input. Read the setup steps in [Combination editing](../en/sdk/COMBO_EDITING.md) first.

![Face edit page with Edit character open, choosing a target by name, equipment and key count](../docs/images/roles.png)

The picture uses a made-up list to show six characters all wearing the bath outfit. The expression mirror always shows your own hunter.

### 4. Common questions

**The panel is there, so why can't I see shape keys?**

First check that you're wearing the version of the outfit the author marks as supporting shape keys, and that the install folder doesn't have an extra `nativePC` level. Also check the model that finally loads: another mod may overwrite the file, the part with the face may not be equipped, or the mesh may be hidden. In the example bath outfit, the face is the `Fox_2_Face` mesh in the arm model.

**Why does the bath outfit show 501 items, 489 keys in Edit character, and only 42 bound by the profile?**

The example model's 501 items include 12 group header rows. Without the headers there are 489 keys, and 42 of them can be driven automatically by the Shinano profile. Authors can also leave keys only for manual preview or specific motions. Numbers differ by model.

**Does it work for teammates and NPCs?**

Hunters in the same session each show their own expression on your PC. When an appearance manager (World Makeover) puts a compatible outfit on an NPC, the plugin reads the native face of normal NPCs and of cutscene actors separately. Even with the same number and a hunter in the same outfit, expressions stay independent. Skeletons it can't recognise stay neutral. The Expression page and the mirror use your own hunter. The tool pages can pick other characters; tries only show on your own game.

**What does "Mixed material" (混合材质) mean in free mode?**

The mirror handles each visible mesh separately. It shows "Mixed material" when some meshes need the general material, and "General material" (通用材质) when all do. In both cases you can still rotate and zoom freely. Some moving effects are only approximate; the main game view is what counts.

**How do I upgrade and uninstall?**

Close the game, then update the DLL and its documents. Upgrade packages don't include `profiles.txt`, `control.txt` or `ui.ini`, so your settings are kept. Upgrading from 1.0.x needs no profile conversion. Back up your personal profiles first. If you saved non-default values in the new areas, going back to 1.0.9 needs your backup, or reset those areas to default in the new version and save first. [Area settings](../en/USER_GUIDE.md#tuning-the-automatic-expression-by-area) · [Same-name keys and going back](../en/USER_GUIDE.md#merging-same-name-keys)

To uninstall, move `nativePC/plugins/WorldShapeKeys.dll` away. You can back up the settings folder separately. See [Settings, mirror and troubleshooting](../en/USER_GUIDE.md).

## How to use (mod authors)

> **Keep base expressions**: if you set the smile key to 0.3 and export, the character keeps 0.3 when relaxed and goes to 0.65 at half smile. As long as the model saved base weights, no re-export is needed. See [Base face sculpt and automatic expressions](../en/docs/MHWKEYS.md#base-face-sculpt-and-automatic-expressions).

- Prepare a MOD3 v237 with MHWKEYS v1 or v2, and check the final mesh order, vertex counts, indices and key names. The plugin supports relative keys, absolute keys, masks and sparse vertex offsets. See [Model data format and validation](../en/docs/MHWKEYS.md).
- Test single keys in the game first, then pick a character profile and check left and right eyes, mouth shapes and gaze. There are 19 built-in profiles, including Endfield, Mizuki, Shinano, Airi, Manuka, Maya, ARKit 52 and MMD. Full list, and driving by time or by motion: [Character profiles and the control file](../en/USER_GUIDE.md#character-profiles-and-the-control-file).
- Outfits and the plugin can be updated separately. In your mod's description, say which set it's for, which parts are needed, the recommended profile and the plugin's [release page](https://github.com/moon135246/ShapeKeySystem-World/releases/latest), so players don't overwrite their own settings.

## Separate face models

The face MOD3 of hunters and teammates can carry MHWKEYS directly. Once the equipment is active, the panel shows "Separate face model" (独立脸模), the real file name and mesh, and marks the keys "Face" (脸部). A helmet with keys still shows under "Head" (头部); both can exist together. A helmet moved to the face slot by HelmFace appears only once.

Automatic blinking on a dedicated face is converted from each eye's own resting gap. Put the file at the original face path, for example `nativePC/pl/f_face/face004/mod/f_face004.mod3`. Normal hunters keep using face-sculpt correction. A vanilla face without shape keys is still skinned by the game; the plugin can read its expression and drive other parts with keys. The expression mirror only previews models it can read on this PC. Hair, seams and bone skinning of a replaced face are up to the outfit author. See [Tested range](../en/docs/VALIDATION.md).

## Changelog

**1.1.3 · 2026-12-24** Fixed some keyed meshes flickering and the face going black for a moment when the appearance manager updated expressions.

**1.1.2 · 2026-12-24** Fixed values jumping back when the shape key panel and the variant manager took turns setting a value, and mesh flicker caused by parts without keys refreshing.

**1.1.1 · 2026-12-22** Fixed "Part retry" on some devices and the mirror waiting because of empty placeholder meshes; added reasons for part failures; slimmer log.

**1.1.0 · 2026-12-21** Separate face models, per-area expression strength and the Endfield profile; better key name recognition and cutscene recovery; lower cost when plugins query shape keys.

**1.0.9 · 2026-12-21** Fixed DX12 device detection under MHWSS and reading the save-select window on exit.

**1.0.8 · 2026-12-20** Added the Mizuki profile and same-name key merging; better mirror readings for Mizuki and Shinano.

**1.0.7 · 2026-12-20** Automatic hunter eye shape correction, blink strength and left/right eye peak display; supports keyed helmets moved to the face slot.

**1.0.6 · 2026-12-19** Automatic expressions keep the model's base face sculpt; look-up strength counts existing look-up weight; panel and mirror show the real key values.

**1.0.5 · 2026-12-16** Fixed weights dropping when an NPC changes a part without keys; `npc002` and `npc2` match the same; tells linked plugins the equipment control state when face input is missing.

**1.0.4 · 2026-12-16** Tabbed panel, Chinese key names and character list, combination presets, face capture input and plugin API; moving normals; fixed large outfits failing after re-entering save select.

**1.0.3 · 2026-12-15** Fixed free mode falling back entirely after changing outfit; more native material and texture support; mirror material status hints.

**1.0.2 · 2026-12-14** Fixed some cutscene NPCs' expressions not moving after an outfit change. Same-scene diagnostics tell normal NPCs and cutscene actors with the same number apart.

**1.0.1 · 2026-12-14** Tuned automatic look-up strength in 16 character profiles; kept separate left/right eye control and the full manual preview range.

**1.0.0 · 2026-12-13** First public release; the same day the standalone panel hotkey changed to **PgDn**. Native expression follow, single-key preview, character profiles, separate expression mirror, same-scene character support and optional Hub panel.

[Full changelog](../en/CHANGELOG.md)

## Thanks

Thanks to the [Dimcirui / ShapeKeySystem](https://github.com/Dimcirui/ShapeKeySystem) team for the RE Engine character profile reference, and to [ArmorVariantManager](https://github.com/Monkeysama/ArmorVariantManager) for the full-body preview design. The World version is written for MT Framework. Related projects: [World variant manager](https://github.com/moon135246/ArmorVariantManager-World) and [World Plugin Hub](https://github.com/moon135246/WorldPluginHub).

## Development and feedback

- [Build and package](../en/docs/BUILD.md) · [Code tour](../en/docs/ARCHITECTURE.md) · [Validation](../en/docs/VALIDATION.md) · [Per-file SHA-256](../发布/SHA256.txt)
- When [reporting an issue](https://github.com/moon135246/ShapeKeySystem-World/issues) (to the original project), give your game version, plugin version, set number, mesh name and steps to reproduce. Before attaching logs, hide your local paths, character names and account details.
- The author is **明月别枝 (moon)**. Original code and docs are under [GPL-3.0-only](../LICENSE) (GNU GPL version 3 only). For art, compatibility data and third-party parts see the [licence scope](../en/LICENSE_STATUS.md) and [third-party notices](../en/THIRD_PARTY_NOTICES.md).
- English translation in this fork: kong1912, also under GPL-3.0-only as a modified version of the original docs.
