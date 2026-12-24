# World ShapeKeys · User Guide

> English translation of [发布/使用说明.md](../发布/使用说明.md) (plugin v1.1.3). The original Chinese text is the reference; if the two disagree, the Chinese one wins. Panel labels are given in English with the Chinese label in brackets the first time, because the in-game panel is still in Chinese.

[Back to the main page](../.github/README.md) · [Download the release](https://github.com/moon135246/ShapeKeySystem-World/releases/latest) · [Changelog](CHANGELOG.md)

## First use

1. Check that your game is Steam version 15.23.00 (build 421810). Install a matching Stracker's Loader and what it needs, turn on DX12 and restart the game so the setting takes effect.
2. Close the game, unzip the release package and merge its `nativePC` folder into the game's root folder. The plugin itself is `nativePC/plugins/WorldShapeKeys.dll`, next to the game's exe. The `WorldShapeKeys/` folder holds the changelog and licences.
3. Install and wear an outfit or face mod that contains MHWKEYS v1 or v2, following its author's instructions. The built-in profiles follow your expressions automatically; you don't need to create a settings file.
4. On its own, press **PgDn (Page Down)** while the game is in front to open or close the panel. With World Plugin Hub, pick "ShapeKey System" (形态键系统) from the platform's list; the compact side bar shows "Shape" (形态). The platform usually opens with **Home / F9** (old 0.3.1 defaults to **F10**); follow the platform's own settings. When the Hub is used, only the platform's hotkey works. The shape key plugin then no longer listens for PgDn or F8 itself.

> **Upgrading from 1.0.x**: close the game and merge the new files in. Your settings, presets and outfits are kept. Old v1 outfits don't need remaking. Moving normals need a v2 model with target normals from the author. If you used F8 in early versions, use PgDn now; the Hub entry stays the same.

**With an upscaler plugin**, keep the game's DirectX 12 on. With MHWSS 1.0.2, if an older shape key log keeps showing `different render device`, update the shape key system to 1.0.9 or later first. The package doesn't include an upscaler, and you don't need one to use shape keys. If it still won't drive, report your game version, graphics card, upscaler version and this session's `WorldShapeKeys/runtime.log`. See [Validation](docs/VALIDATION.md).

## Separate face models

Outfits such as Claire or Ryu use their own face model. When the face MOD3 carries MHWKEYS, you can pick keys marked "Face" (脸部) on the Expression (表情) page. Keys on a helmet are still marked "Head" (头部). A helmet moved into the face slot by HelmFace is listed only once. Left and right eyes are calibrated separately from the dedicated face's resting gap.

If the vanilla face has no shape keys, the plugin can still read the native expression and drive other parts that have keys. The expression mirror only previews models it can read on this PC. Authors: see the [model format](docs/MHWKEYS.md) and [tested range](docs/VALIDATION.md).

## Choosing a page

If you only want expressions to follow automatically, keep the defaults. From 1.0.4 the tabs at the top open the tool pages.

| What you want | Where to start |
| --- | --- |
| Adjust one key, or look at the automatic expression | Move the slider on the Expression (表情) page; click "Resume follow" (恢复跟随) to hand control back |
| Try several keys on one character | In Face edit (捏脸) → Edit character (编辑角色), pick the target, adjust, then click "Add tried keys" (加入已试调键) |
| Switch a set of expressions or outfit options | In Key groups (键组), set options, mutual exclusions and transitions, then click "Preview draft" (预览草稿) |
| Trigger by conditions, record tracks or map signals | Use Rules (条件规则), Animation (动画) and Drivers (驱动) |
| Use outside face-tracking input | Match the model in Face capture (面捕); you need your own input source |
| Keep and share combinations | Save or export drafts in Preset manager (预设管理); apply by character or by equipment |

The combination presets used on the tool pages are saved separately from Expression → Advanced → Save profile. For groups, conditions, face capture, author presets and examples see [Combination editing](sdk/COMBO_EDITING.md). Other plugins can use the [native API](sdk/INTEGRATION.md).

## Tuning the automatic expression by area

In Expression → "Show advanced settings" (展开高级设置), find the strength drop-down. Pick "Brow strength", "Eye open and squint", "Gaze strength", "Mouth shape strength" or "Mouth corner strength", then drag the slider. The range is 0%–200%, default 100%. Blink keeps its own 50%–450%. "Reset to default" (恢复默认) resets only the selected item. After "Save profile" (保存方案), other instances using the same character profile use the setting too. All characters work the same way; values are saved per profile.

Lower mouth shape to weaken mouth opening and vowels; lower mouth corners to weaken smiles and pouts. Eyelid detail still works together with how far the eye is closed, and looking up keeps its automatic limit. These settings change the automatic expression signal, and custom rules reading that signal get the changed value. Separate manual weights, outside absolute values and face capture input keep their values. 0% does not clear the face-sculpt weights the author saved.

**Going back to 1.0.9**: old profiles still load. The plugin writes a version 5 `profiles.txt` only after you save a non-default value in the new areas. Before going back, reset the new areas of each changed profile and save, or restore your `profiles.txt` backup from before the upgrade.

## Blink strength

The plugin converts the upper and lower lids for each eye based on the eye shape your hunter actually uses. Supported native faces are recalibrated after you change eye shape, which reduces eyes closing by mistake when open, or blinks not closing far enough. You don't need to change your character or save. Gaze still comes from eyeball rotation, and the limit on looking up stays.

Adjust **Blink strength** (眨眼幅度) in Expression → Show advanced settings. 100% means drive by the automatic conversion. If a gap stays when the eye closes, try 125%–150% first, then raise it step by step while watching the game. If you already use a stronger-blink animation pack and the face looks too strong, lower it to 50%. "Reset to default" goes back to 100%. Changes work at once; click "Save profile" to keep them next launch.

When a special helmet replaces the face and the skeleton or face-sculpt data doesn't match, the old way of measuring is used. NPCs and Palicoes also keep their own calibration. An appearance manager may replace a teammate's face-sculpt values only while computing. For a face whose source can't be confirmed, the plugin keeps the original measurement and doesn't apply your hunter's eye shape.

- Each eye is computed on its own. Above 100%, only the part of the native close signal above 0.2 is amplified, up to an output of 1. The 450% top is for animations that close very little, and it can also turn an intended half-closed eye into a fully closed one. The percentage has no direct link to an animation pack's multiplier.
- "Peak" (峰值) covers the last 1 second and shows the adjusted left and right automatic close signals, so you can catch fast blinks. The list shows each key's real value. Character combinations, base face sculpt or manual takeover can make a key value differ from the signal. On outfits with several meshes, look at the mesh that actually moves the eyelid.
- This setting is shared by one character profile. Mixed profiles and unrecognised custom profiles are recorded separately. Unsaved changes affect only your own character. After saving, teammates and NPCs on the same profile use it too. Manual weights, outside takeover and close signals calibrated explicitly in control.txt keep their values.

A stronger blink doesn't need an extra expression animation pack. Some head outfits still need MHWI-HelmFace or similar to replace the hunter's face. The plugin recognises a helmet with keys moved into the face slot; it does not hide the original face itself.

## Merging same-name keys

When one character wears one outfit, relative keys with the same name across parts and meshes are merged by default. For example "Pupil bigger ×3" controls the face, eyeballs and shadow together. The number is how many items share the name. Copies marked "No offset" (无位移) after expanding still accept a weight; the model just has no vertex or normal data there.

- The main slider adjusts the meshes that currently follow, each within its own range. Click the arrow at the start of the row, double-click the main row or press Space to expand. Adjusting a sub-row makes that item independent; this is kept even at weight 0.
- "Resume follow" on a sub-row puts it back in the group. "Resume follow" on the main row cancels the total and keeps independent items. Items may have different face-sculpt values and automatic bindings. When every mesh is independent, first resume follow on the sub-rows that should be linked.
- In Face edit (捏脸), untick "Merge same-name keys" (合并同名键) to see a per-mesh list. Editor tries apply to the instance chosen above. They are handed back when you return to Expression.
- Saving with a same-name total kept needs at least version 4 of the personal profile format. Old per-mesh manual values are kept as independent items. Before going back to the original 1.0.7, restore your `profiles.txt` backup, or first hand back all totals in the new version and save. Combination presets containing `@set` must also be moved out of the presets folder when going back.

## Finding and adjusting shape keys

- On Expression or Face edit, click "中文 ⇄" to switch between Chinese, original names and both. Search accepts original names, translated names and aliases; hover to see the original name. Keys without a translation keep their original name.

![Current equipment, eye category and weight slider](../docs/images/panel.png)

- "Current equipment" (当前装备) shows the set name, the mesh's material name and the set number. Hover over long names to see them in full. Shape keys may sit in the arm or body file; the plugin goes by the mesh that actually has the keys.
- "Auto-detect character" (自动识别角色) matches a built-in profile. With mixed outfits or overlapping key names, check the profile and match count first, then pick by hand if needed. Choosing a profile re-applies bindings for the matches.
- Click the line drawing or the buttons below it to switch between brows (眉部), eyes (眼部), nose and cheeks (鼻颊) and mouth (口部). Click the same place again to go back to all. Search can be combined with a category; "Clear" (清空) only clears the search text.
- From 1.0.6 the automatic expression starts from the face-sculpt values saved in the model. If the base smile is 0.3, a slider resting at 0.3 when relaxed is normal. When a combination or another plugin takes over, the slider shows the value after takeover.
- Dragging a slider takes over the selected key for now. "Resume follow" removes the manual override and returns the key to its original driver. **A slider pulled to 0 is still manual control.**
- From 1.1.2, if the variant manager has set a relative key to 1, you can pull it to 0 or a fraction on the Expression page. The variant manager may show that key as in conflict. Set a new value in the variant manager again, or click "Resume follow" on the Expression page, to hand control back. To return to the model's starting value, hand the key back on both sides. Keys with an automatic binding keep following the expression.
- In the bath outfit example `pl106_0000`, `Fox_2_Face` shows 501 items on the Expression page, including 12 group header rows. Edit character shows 489 keys. The Shinano profile matches 42. Other outfits show what they actually contain.

## Expression mirror

<img src="../docs/images/mirror.png" width="330" alt="Face framing, automatic expression, scene lighting">

Click "Open expression mirror" (打开表情镜) and pick "Face" (面部), "Half body" (半身) or "Full body" (全身). Its camera is separate from the game camera, so you can still watch the character after hiding the platform. Open the platform again to continue adjusting.

For Mizuki and Shinano, the mirror combines closed eye, smiling eye, half-closed and lower-lid moves to estimate how closed each eye is, and estimates mouth opening from five vowel shapes. Readings run from 0 to 1 to show overall change. When adjusting one key by hand, the main panel's value is the one that counts.

| What you want | How |
| --- | --- |
| See the side or back | Hold left mouse and drag, or use turn left / turn right |
| Pan, zoom, reset | Right-drag, mouse wheel, double-click left to reset |
| Mirror only | Click the up arrow left of × in the top right |
| Bring the tools back or move the window | Click the folded corner top right to expand; hold it to drag the window |
| End preview | Click × or "Close expression mirror" (关闭表情镜) on the main panel |

Folding keeps the view, zoom and render settings. After closing fully and reopening, the toolbar starts expanded.

- **Free** (自由) tries to use the models, materials, textures and compatible shaders it can read on this PC. "Scene lighting" (场景光照) or "Studio light" (棚光) in the status bar tells which lighting is in use. For a material it can't recognise, the mirror draws that mesh with a general material and shows "Mixed material" (混合材质). When every visible mesh uses the approximation it shows "General material" (通用材质). Custom skinning joins, scene-only inputs or missing textures may show "Material approximate" (材质近似). "Classic fallback" (经典回退) only shows when free rendering itself is unavailable.
- **Classic** (经典) uses the built-in preview renderer. Missing outfit resources, see-through materials, effects or scene lighting can make the preview differ from the main view. The final result is what the main game view shows.
- In free mode, scene lighting comes from the lights the mirror can get. Dynamic face-sculpt blending, reflection, refraction, snow, plant wind and water waves differ. The native counts in the mirror log are mesh counts using native program pairs; they don't prove the picture matches the main camera exactly.
- If you only want automatic expressions, you don't need the mirror or any extra shaders for it. The package contains no game models, textures or shader packs.

## Advanced settings and saving

![Advanced settings, same-scene diagnostics, theme and Save profile](../docs/images/advanced.png)

Select a key, open "Advanced settings" (高级设置) and choose the motion to follow under "Native signal" (原生信号). Before "Resample neutral face" (重采中性脸), let the character stand still with a natural face, eyes open and mouth closed. Special moves such as sticking out the tongue need their own setting.

- **Save profile** keeps the character choice, bindings, manual weights, absolute key times and configured motion triggers. For a quick preview only, resume follow first, then save. If you keep editing while saving, confirm the prompt and save once more.
- **Colours save automatically.** On first use the main panel is light and the mirror is dark; each switches on its own. Changing colours doesn't need a profile save.
- **Same-scene diagnostics** (同场诊断) is for viewing only. "Back to settings" (返回设置) returns to the save area. On a small panel, scroll or use Tab to reach the other controls.

## Hunters and NPCs in the same scene

On one PC, hunters wearing the same outfit each use their own native face. The manual sliders, preview time and mirror on the Expression page are used by your own character. On the tool pages, Edit character lets you try teammates, NPCs and cutscene actors separately. Same names get an extra number. If a character leaves or their equipment is reloaded, pick the target again. Other players' games don't receive this data.

After an appearance manager (World Makeover) puts an outfit with keys on an NPC, first check that the part with the face is loaded and the mesh is visible. The plugin uses that NPC's own native face and matches a profile by the actual model. Undoing the outfit removes its driver. Existing support covers some human-shaped and Palico skeletons; Palico mapped to human shapes is approximate. NPCs without usable face joints stay neutral. If clothes or body have shape keys that can be recognised and drawn on their own, you can still control them with combination presets or linked plugins. When face and clothes share one mesh, the plugin carefully turns off this kind of control for that mesh.

From 1.0.5, `npc002` and `npc2` in combination presets both match number 2. A normal NPC and a cutscene actor with the same number are still separate. When you only change a waist piece without shape keys, a combination already applied to the arms keeps working. If you change to arms with keys, confirm the control target again.

**How do I check I picked the right person in a cutscene?** In Advanced settings → Same-scene diagnostics, click "Next" (下一位). In the cutscene "A Fateful Encounter", for example, the normal Handler shows as "NPC 002" and the Handler by the ship window shows as "Scene 002" (演出 002). For the ship window shot, pick "Scene 002" and check the bindings and last draw. Both, and a hunter in the same outfit, follow their own native face. This scene was checked with appearance manager 1.0.2 and the bath outfit.

| Diagnostic state | What to do |
| --- | --- |
| Native update, holding normally | The pose was read. When standing still, far away or when the game pauses updates, values can stay the same for a long time |
| Loading, waiting for native face | Wait for the outfit change or map change to end, then check whether the part is ready |
| Waiting to draw | Move closer so the mesh is on screen, and check the variant manager didn't hide it |
| No shape keys, variant cache changed | Check the MOD3 and mesh that actually load; re-apply after updating the outfit |
| Skeleton not supported | The native skeleton doesn't give enough expression data. Nobody else's face is borrowed |

## Character profiles and the control file

The 19 built-in profiles are grouped by compatible key names; one profile can serve several characters.

| Profile | Profile | Profile |
| --- | --- | --- |
| Shinano | Airi | ARKit 52 |
| Chocolat / Plum / Lime | EKU | Kaguya |
| Karin | Kipfel | Mafuyu |
| Manuka / Kumaly / Rindo / Selestia | Maya | Milltina |
| MMD | Moko | nitco |
| Repi | sairou | Mizuki |
| Endfield | | |

**Endfield**: a model with ARKit-compatible keys must also match at least two of ef_E, ef_I, ef_U before this extended profile is suggested. With only standard ARKit keys, ARKit stays in use. Its own mouth shapes leave room for smile, pout and nose wrinkle. The automatic profile avoids ef_O and the extra ef_Eye expressions; manual settings and the author's base values are kept. Endfield characters using only MMD key names can still use the MMD profile.

For channels that differ only in upper/lower case, the original case is kept; for example Mizuki's Anger and anger are different places.

Recognition handles common differences in case, spaces, hyphens, underscores, some prefixes, and `_LOD<number>` suffixes. Automatic choice usually needs at least two drivable matches. Synonym keys or different detail levels in a profile don't all need to be active. If no profile fits, you can assign native signals to the keys you need by hand.

**Mizuki**: the original face key list matches 41 items; 40 follow the expression, and tongue out can be test-played or bound to a motion. Each eye gets its own amounts of close, smile-eye, half-close and lower-lid raise. When both look-up keys exist only `up_____瞳_上` is driven; without it `瞳_上` is used.

- If you already saved the MMD profile for this outfit, click "Auto-detect character" or pick "Mizuki" by hand. After checking, click "Save profile" in advanced settings.
- When making the outfit, keep the original key names and case. For example `Anger_____怒__L` is the left brow and `anger_____怒__L` is the left eyelid. If the finished mod drops or renames keys, the panel shows the real match count.

### Automatic look-up

From 1.0.6 the base face-sculpt value of look-up keys also counts toward a soft limit of about 0.42. If the author's value already reaches or passes the limit, it is kept and the automatic eye raise isn't added on top. Slight look-up stays as is; further raising slows down gradually. Players, teammates and compatible NPCs are each driven by their own native gaze.

- 17 built-in profiles have pupil look-up bindings, including Shinano's `eye_look_up`, Airi's `eye_up` and Kaguya's `Iris_up_L`, `Iris_up_R`. In the MMD profile, 「上」 is used to raise the brows.
- Custom keys can be bound to "Look up" (向上看) in advanced settings, or to "Left eyeball up" and "Right eyeball up" separately. Manual preview still uses the model's own range. Click "Resume follow" to see the automatic effect.
- If `control.txt` sets the input range of a look-up signal explicitly with `signal`, that signal is still converted linearly by your custom range.

### The control file

**This is an optional test method for authors.** Create `control.txt` in `nativePC/plugins/WorldShapeKeys/`, saved as UTF-8 without BOM. In the panel set the drive mode to "Use existing config" (沿用原配置), and first remove the manual override from the keys you test. The example below closes and opens the left eye within 3 seconds, on a loop.

```text
mode play
duration 3
frame 0 0 eye_close_L
frame 1 1 eye_close_L
frame 1.2 0 eye_close_L
frame 3 0 eye_close_L
```

| Command | Meaning |
| --- | --- |
| `mode auto` | Drive from the native expression; also the default when there is no file |
| `mode manual` and `weight 0.5 eye_close_L` | Two lines: set a fixed weight for that name |
| `mode play`, `duration <seconds>`, `frame <seconds> <weight> <key>` | Loop by seconds; each track is interpolated linearly; one key can't have two frames at the same time |
| `mode motion` and `motion <motion id> <frame> <weight> <key>` | Take values by the game's current motion number and frame |
| `time 13` | Set an absolute key time. An explicit `time 0` also works |
| `mode off` | Turn driving off |

Use the key names exactly as in the model. In loop mode absolute keys run at 24 frames per second; motion mode uses the native frame it reads. The panel's manual time comes first; without a time set it falls back to the model's own time. To go back to automatic expressions, replace the example with the single line `mode auto`, or close the game, move the test `control.txt` away and start again.

## Settings, troubleshooting and going back

All files are in `nativePC/plugins/WorldShapeKeys/`. You don't need to create empty files first.

| File | Purpose |
| --- | --- |
| `profiles.txt` | Profiles and overrides saved from the panel |
| `ui.ini` | Colours of the main panel and mirror, and how key names show |
| `control.txt` | Optional control script |
| `presets/` | Personal combination presets |
| `user/names/` | Your own custom Chinese translations of key names |
| `runtime.log` | Log of the current launch; copy what you want to keep before restarting |

**If a mesh flickers now and then or the face goes black for a moment**, first check that 1.1.3 is installed. If it still happens, note the scene and action, and keep `nativePC/plugins/WorldShapeKeys/runtime.log` before the next launch. `wmpBusyReuses` in the log counts how often a confirmed expression was reused; it doesn't tell you how many frames flickered.

**If "Part retry" (部位重试) or 0/0 stays on**, first check DirectX 12 is on. If an old log shows `unsupported vertex heap`, upgrade to 1.1.3. The plugin picks its method from the real vertex buffer, so you don't need to change graphics options or re-export models. If it keeps retrying, note the part and reason the panel shows, and keep `nativePC/plugins/WorldShapeKeys/runtime.log` before the next launch. Say whether it happened at save select, while trying on, or after entering a hub.

If the panel won't open, look in the log for `World ShapeKeySystem 1.1.3`. With no log at all, check the loader, the DLL path and folder permissions. If you see `registered world.shapekeys`, open it from the platform. If you see `UI standalone PgDn`, use PgDn. If the panel opens but there's no expression, check in order: DX12, an outfit with keys, the current mode and manual overrides, then look at Same-scene diagnostics.

Before updating, close the game and back up the old DLL and your own settings, presets and translations. The package doesn't include personal settings. To get defaults back, move the settings files away while the game is closed; to go back a version, put back the old DLL and the matching settings backup. Don't delete the whole `nativePC` or `plugins` folder.
