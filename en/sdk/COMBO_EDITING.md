# Tabbed panel and combination presets

> English translation of [sdk/组合编辑.md](../../sdk/组合编辑.md). The Chinese original is the reference. Panel labels are given in English with the Chinese label in brackets, because the in-game panel is still in Chinese.

From 1.0.4 the tabbed panel can be used directly. With World Plugin Hub, open "ShapeKey System" (形态键系统) from the platform; on its own, press **PgDn**. Click the tabs at the top; you don't need to open advanced settings.

## Edit character

![Character choice on the Face edit page; six simulated characters wear the same bath outfit](../../docs/images/roles.png)

On Face edit (捏脸) and the other tool pages, pick "Edit character" (编辑角色) in the top left. The list is ordered: my hunter, save-select hunter, teammates, scene NPCs, cutscene characters. Teammates are told apart by slot; NPCs use the game's Simplified Chinese names, and no appearance manager is needed for that. Cutscene characters have a "Cutscene" (过场) prefix. Same names get a number; if the same number appears at once, an instance number tells them apart. NPCs not in the list show "Unnamed character" (未命名角色) and a number.

Expand the list to see character names, equipment with shape keys and key counts. For example "Tavern sailor · Bath · 489 keys" only means the keyed parts come from the bath set. When keyed parts from several sets are active, it shows "Mixed" (混搭). Hover to check the set number, NPC number, instance number and raw entry count. Key counts exclude group headers and separate timelines; with only timelines, the timeline count is shown.

When the list reorders, the chosen character stays selected. If an outfit change or leaving makes the old instance invalid, pick again; temporary tries aren't passed to another character with the same name. The expression mirror still shows only your own hunter.

## Chinese key names

Chinese is shown by default. Click "中文 ⇄" next to "Shape keys" (形态键) or "Find key" (找键) to cycle through original names, both, and Chinese; the setting is saved in `ui.ini` with the theme. Hover to see the original name; the search box accepts original names, Chinese and aliases, for example `左眼闭眼` or `eye_close_L`. Duplicate Chinese names get the original name added; keys without a translation keep their original spelling. The category drop-down on the Expression page can also filter face shape, body, clothing, hair, accessories, untranslated and so on. A model's separator rows can't be dragged or bound.

Aliases given in a preset are shown first. You can also save the UTF-8 JSON below as `nativePC/plugins/WorldShapeKeys/user/names/my_names.json` and click Face edit → "Rescan" (重扫). Your own names beat author names in `mods/names/`, which beat the library built into the DLL. Files in one folder load in name order, and later files override the same names. If reading fails, the last working library stays in use.

> Fork note: this is also how you can show **English** names for keys today, without rebuilding the plugin: put English text in `labels`. See the [beginner guide](../BEGINNER_GUIDE.md#show-english-key-names-without-rebuilding).

```json
{
  "schema": "sks.names/1",
  "labels": { "eye_close_L": "左眼闭合" },
  "sections": [{ "title": "常用眼部动作", "before": "eye_close_L" }]
}
```

Translations don't change how models and presets link up. Shape key names, equipment bindings, manual preview and the plugin API all go by the model's original names.

## Merging same-name keys

Expression, Face edit and the other tool pages show one main slider per character, per outfit, per original name by default. For example, if an outfit has 52 same-name keys on the face, eyes and shadow, the list shows 52 items. Click the arrow, double-click the main row or press Space to expand. Searching any member finds the whole group. Turning off Face edit → "Merge same-name keys" (合并同名键) switches the tool pages to a per-mesh list.

- The main value is clamped to each member's own limits. Automatic expressions still evaluate from each mesh's original base weight; when values differ it shows "Differs per mesh" (各网格不同). Rows marked "No offset" (无位移) after expanding have no vertex or normal records, nor does their relative parent.
- Trying a sub-row makes that item independent. "Resume follow" on that row returns it to the main value. "Resume follow" on the main row cancels the main value and keeps independent items. Weight 0 also counts as explicitly set.
- On Expression, changing the signal on a main row applies to the meshes in the group. For different bindings, expand and set them one by one. After saving, per-mesh settings from old profiles are kept. The main value only controls your own character; to edit others, choose a specific instance on the tool pages.
- Only a trailing `_LOD` plus number is ignored; the LOD marker itself isn't case-sensitive. The rest of the original name is case-sensitive, keeping left/right, numbers, prefixes and punctuation. Translations, aliases, separator rows and absolute timelines aren't merged. Different gender folders, set numbers or variants stay separate; unknown paths only match inside the same model.

## First use

1. Select a key on the Expression page, for example left eye close. Click Face edit and choose the character to adjust in "Edit character" at the top. You can search by part, original key name, alias, material, note or equipment path. Drag the slider, or type an exact number and click "Set" (设定). The left side shows the current value, target, range and control source.
2. For a quick try, click "Resume follow" to undo the single-key try. "Initial value" (初始值) sets the model's starting value explicitly. "Clear tries" (清除试调) hands back the editor's control of the current target. The expression mirror only shows your own hunter.
3. To keep the result, click "Add current key" (加入当前键) or "Add tried keys" (加入已试调键). Click "Preview draft" (预览草稿), then save it in Preset manager (预设管理). Switching among the seven tool pages keeps drafts and tries. Going back to Expression, folding the panel or switching target hands back temporary control. Drafts only live in the current game session; save before quitting.
4. To try a ready preset, click "Import file" (导入文件) in Preset manager, choose [浴场套组合示例.wsk](../../sdk/examples/浴场套组合示例.wsk) (bath outfit combination example), and click "Preview draft". On Key groups (键组) choose "Mood" (心情), try Smile, Light smile and Swing (微笑、浅笑、起伏), and click "Apply" (应用) or drag the link strength. On Rules (条件规则), hold the interact button and watch the left eye. The example needs the matching outfit.

## What each page does

| Page | Use |
| --- | --- |
| Expression (表情) | Your own face areas, automatic bindings, manual weights and the mirror. Profile saving, theme, signals and diagnostics are still in advanced settings |
| Face edit (捏脸) | Add one key or collect many; keep aliases, groups and notes. "Merge same-name keys" affects tool page lists, tries and new channels |
| Key groups (键组) | The top controls active groups and options. Turning a group off blocks its default option; handing back restores automatic choice. The bottom creates drafts by preset, group and option name; add options for mutual exclusion and add groups for stacking. Each new option needs at least one key, mapping or track |
| Rules (条件规则) | Pick a key on the left and set its weight when triggered, choose a signal and limits, then click "New rule" (新建规则). New groups start with no active option. "Add condition" (追加条件) adds to the last rule; choose all or any. Try it with the "hold to interact" signal |
| Animation (动画) | Set a target value, duration and curve to make a track from the model's starting value to the target; hold or loop back and forth. You can also record the final weight of selected keys, sampled about every 100 ms, up to 60 s |
| Drivers (驱动) | Pick an input signal, set gain, offset and smoothing time, click "Add mapping" (添加映射) and preview. Combat state comes from an outside plugin |
| Face capture (面捕) | Pick an ARKit channel for target keys, or click "Auto match" (自动匹配) to pair by character profile and ARKit aliases. The local bridge is read only while previewing or with the matching preset on. "No input" and a valid zero show differently |
| Preset manager (预设管理) | Load existing presets, import, edit drafts, change scope and priority, bind to the selected equipment, save or export. "Take back all sources" (收回所有来源) clears all temporary control of the current target; other plugins can apply again |

## Drafts and sharing

- Added keys, recordings and mappings go to the draft's last option by default. Changes can be undone and redone. Edits load only when you click "Preview draft". "Switch" (切换) at the top is for installed presets; click "Stop" (停止) first when previewing a draft.
- "Bind selected equipment" (绑定所选装备) writes the equipment path, target scope and priority of the selected key into the draft header. Personal presets are saved in `nativePC/plugins/WorldShapeKeys/presets/`; click "Rescan" after saving. Rescan invalidates old instances, so pick the target again. With a name clash or format error, the existing library keeps working.
- Use "Export file" (导出文件) to share with others; installing needs only your own .wsk file. Use a unique name with your author prefix. Combination files are stored separately from profiles.txt, control.txt and ui.ini.
- Existing RE sks.sculpt/1 files can be converted with the included `convert_sculpt.py`. Example: `python convert_sculpt.py original.json new.wsk --model "*" --part arms=2`. It supports values, per-part overrides, key_groups and default options, and keeps range exceptions between same-name keys. Hash keys, RE parts that can't be mapped and duplicates must be dealt with first. Only weight settings are converted; names must still match the World model. The output file must not exist yet.

## WSK1 text format

UTF-8, one command per line. A whole line starting with # is a comment. Fields with spaces go in double quotes; escape double quotes and backslashes with a backslash. Use / in model paths. Most names are at most 63 UTF-8 bytes, notes 159 bytes. One file is at most 1 MiB; the whole library at most 64 files and 4 MiB. One preset can have 64 groups, 256 options, 4096 channels and 32768 keyframes.

```text
WSK1 "试装" local pl/f_equip/pl106_0000/arm/mod/f_arm106_0000 0
label mouth_smile_L 嘴角 左笑 "试装示范"
group 神情 平时 1 160 260 1
option 平时
map 2 * * mouth_smile_L base 0.9 0 35
option 微笑
when hp 60 100
track 2 * * mouth_smile_L 2400 1 0 0.1 1200 0.45 2400 0.1
key 2 * * mouth_smile_R 0.25
```

(In this example, 试装 = "try-on", 嘴角 = "mouth corner", 左笑 = "left smile", 试装示范 = "try-on demo", 神情 = "expression", 平时 = "normal", 微笑 = "smile". Names can be any text, English included.)

| Line | Field order and behaviour |
| --- | --- |
| WSK1 | Preset name, character scope, logical model path of required equipment or *, automatic priority. local includes save select, peer is teammates, npc includes cutscene actors, cinema is cutscene only, npc2 and npc002 both mean normal and cutscene instances numbered 2, all is everyone. 0 = manual only; 1 to 100 = highest match wins; a tie at the top pauses automatic choice |
| label | Original key name, category, alias, note. Only for editor display |
| group | Group name, default option name or -, strength 0 to 1, enter ms, exit ms, curve number |
| option | Option name. Mutually exclusive inside a group; different groups stack; earlier groups take the same key first |
| key | Part, path, mesh signature, key name, weight. Parts head, body, arms, waist, legs are 0 to 4; separate face model is 5 (needs WSK_INDEPENDENT_FACE); -1 is any part. * for path or signature means no limit. An exact signature needs part and path; ambiguous same names are skipped. The absolute time key name is @time |
| map | First four fields as key, then signal name, gain, offset, smoothing ms. base means the key's own automatic or manual result |
| track | First four fields as key, then loop period ms, curve number, and several "time ms, weight" pairs. Starts at 0, times strictly increase, at least two frames. Period 0 plays once, and the last frame holds until switched or handed back |
| when | Signal, lower limit, upper limit, both inclusive. Several conditions all have to be met by default. A separate `any` line under an option means any one. The first option whose conditions are met is used, then it returns to the default option. No signal means no trigger. Explicit group options and turning off come first |
| interval | Optional sample interval in ms, 0 to 250. Only lowers the sampling rate of custom native mappings and tracks. Original automatic expressions, leases and transitions still update every time |
| capture | Lets this preset for your own character read the face capture bridge file below |

Curves 0 to 4 are linear, smooth, ease in, ease out, jump at end. When several keys are chosen together, each moves from its old value to the option value. Within a group, the same key prefers exact signature, path and part; with equal matches the later line wins. When a group stops holding a key, it goes back to that key's original driver.

## Inputs

### Same-name channels within an outfit

From 1.0.8, `key`, `track` and `map` can use `-1 <model path> @set <key name>`. For example this line drives `eye_close_L` and `eye_close_L_LOD1` on different parts of that set. The model path identifies the set; the preset's first line can still require specific equipment.

```text
key -1 pl/f_equip/pl106_0000/arm/mod/f_arm106_0000 @set eye_close_L 0.65
```

Adding a key, track, mapping or rule with a main row selected uses the set scope. With a sub-row selected it writes the exact part, path, mesh signature and original name. Within one option, an exact mesh beats the main value, which beats global wildcards. The old `-1 * *` still matches by original name across sets. Older versions can't use the new `@set`; when making presets for them, turn off merging and try again.

Built-in native mappings use the signals shown in the editor, such as blink_L, blink_R and mouth_open. hp is the hunter's health percent; hurt and heal are 500 ms windows after valid health drops or rises. motion and frame come from the hunter's motion. Characters without reliable values don't borrow local data. face and preview mean there is a face signal, and in save select. blink is an optional periodic eye close that keeps stronger original close values. breath is periodic breathing. combat needs an outside plugin to give a clear combat state. in.touch connects to the editor's hold-to-interact, and in.* lets other plugins send signals per instance.

The [Shinano face capture example](../../sdk/examples/信浓面捕示例.wsk) and [ARKit 52 example](../../sdk/examples/ARKit52.wsk) read `nativePC/plugins/WorldShapeKeys/mocap/live.json`. It is written by a local bridge you already have, with fields seq, w, and optional head, le, re. w is 52 coefficients from 0 to 1 in the order of the standard ARKit English names; see the example for the full order. head has 6 items, le and re 3 each, or null. These three are only format-checked and don't turn the head bone yet. The file must be at most 8192 bytes; replacing it atomically through a temp file is recommended. The first sequence number seen only initialises; only changes drive; after 250 ms with no new number, groups exit. No network port is opened. The phone app, bridge scripts and outfits aren't in the package.

### Face capture auto match

On your own hunter or the save-select character, open Face capture, click "Auto match", then "Preview draft". Direct ARKit channels come first; same-name variants and node prefixes use the model's real spelling. Non-ARKit faces try to receive eye, brow, mouth and gaze coefficients through a recognised character profile. Keys without a match keep their original driver. The button adds mappings to the current draft; you can export your own draft before trying.

For example `map -1 * * eye_close_L rig.shinano 1 0 0` reads the current phone capture frame as the Shinano profile, and still needs a `capture` line. This input doesn't change the hunter's neutral face calibration and doesn't send phone data to teammates or NPCs. How many keys a profile can use depends on the model and input.

### Optional local recordings and face capture bridge

Chinese names already ship in the DLL. The tool below is only for users who have a trusted copy of the RE project and want to convert optional resources locally; checked against upstream commit `6fdef5b`. Run it with Python 3.10 or later in the World version's source root; the output folder must be empty.

```powershell
python tools/import_re_resources.py "D:\ref\ShapeKeySystem" "D:\temp\world_resources" --bridges
```

- Close the game and copy the output `builtin` folder to `nativePC/plugins/WorldShapeKeys/`. The Animation page then shows "Talking example" (说话示例) and "Eating example" (进食示例). Click one to put it in the draft, click "Preview draft" to play and "Stop" to end. The example replaces the draft text; use "Undo" (撤销) to get it back. You can also open your own `.wsk` with "Import file".
- The two examples were converted to weights from Wilds' original values, sample times and each character's default mapping. Only non-zero tracks are kept; unrecorded eyeball angles, bone corrections and the game's final blend can't be restored. The examples are manual only by default.
- Leave out `--bridges` if you don't need bridge tools. That option only copies two scripts with checked hashes, and nothing starts automatically. For phone face capture, run one of `builtin/mocap/ifm_bridge.py` or `builtin/mocap/rhylive_bridge.py` by hand as the original tool says. The scripts listen on LAN UDP; use them only on a trusted network and close with Ctrl+C when done. The game plugin itself only reads local files.
