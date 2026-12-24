# ShapeKey System · World version changelog

> English translation of [CHANGELOG.md](../CHANGELOG.md). The Chinese original is the reference.

## 1.1.3 · 2026-12-24

- Fixed some meshes with shape keys sometimes flashing back to their original shape when used with the appearance manager. Affected faces could flicker or go black for a moment.
- While the appearance manager is updating an expression, the last confirmed expression of the same character is reused briefly. It is checked again when the character or resources change.
- Keeps the settings, presets and linking API of 1.1.2. Existing MHWKEYS v1 and v2 models don't need re-exporting.

## 1.1.2 · 2026-12-24

- Keeps the starting values of relative shape keys exported from Blender. Existing models don't need re-exporting; on the Expression page a key starting at 1 can be set to a fraction or 0.
- Fixed the manual slider jumping back after release while the variant manager kept setting the same value. Once the variant manager sets a new value it can take over again. "Resume follow" hands control back.
- Fixed weights of other parts briefly returning to their export starting values, causing mesh flicker, when a part without shape keys refreshed.
- Keeps the settings, presets and linking API of 1.1.1; supports MHWKEYS v1 and v2.

## 1.1.1 · 2026-12-22

- Fixed outfits with keys staying on "Part retry" or 0/0 on some DX12 devices. For non-default vertex buffers that can be read safely, the plugin checks the original model and then draws with its own buffer, leaving the game's source data unchanged.
- Fixed the expression mirror waiting forever on some outfits with empty quad placeholders. Only confirmed empty placeholder poses are skipped; valid meshes and checks on other parts stay.
- The panel says which part is retrying and why. Device and resource checks, failures and recoveries are still logged; repeated success lines and per-key weights are logged less.
- Keeps the profile and settings format of 1.1.0. Upgrading needs no re-binding or outfit changes.

## 1.1.0 · 2026-12-21

- Separate face models for hunters and teammates. A face MOD3 with shape keys takes part in automatic expressions directly, and the panel lists face and head separately. Dedicated faces calibrate blinking from each eye's own resting gap; the mirror previews readable local models.
- In Expression → Show advanced settings you can tune blink, brows, eye open and squint, gaze, mouth shape and mouth corners per character profile. The new areas default to 100% and don't change existing strength.
- Added the Endfield profile; built-in profiles now total 19. Better case handling for same-name keys, so Mizuki's frown isn't bound to the eyelids.
- Better expression recovery for cutscene actors and after equipment changes; less repeated work when other plugins only query shape keys.
- Supports MHWKEYS v1, v2 and old personal profiles. Saving non-default values in the new areas uses profile format version 5. If you might go back, back up WorldShapeKeys/profiles.txt before upgrading.

## 1.0.9 · 2026-12-21

- Fixed expressions not moving after save select or entering a map when MHWSS made the DX12 render queue and vertex buffer return different device interfaces. Per-character drawing checks which device the real command list belongs to and skips stale bindings when outfits or queues change.
- Fixed a possible read of the freed save-select window when leaving save select or quitting. When the preview character can't be confirmed, the old object is no longer reused.
- Keeps the 1.0.8 outfit, personal profile and preset formats. Ships the updated GPL-3.0-only licence and third-party notices.

## 1.0.8 · 2026-12-20

- Added the Mizuki profile with 40 automatic expression keys and tongue out. Smiling eye, half-close and lower lid share each eye's remaining close amount, so the eyes don't over-close when smiling.
- For Mizuki and Shinano the mirror now estimates eye closing and mouth opening from lid moves and five vowel shapes. Among meshes with the same name, the one that really has offsets is read first.

- Expression and tool pages merge same-name relative keys on one character and one outfit by default; they can be expanded, adjusted alone and resumed. Separate settings in old profiles are kept.
- Tries, key groups, rules, tracks and face capture can link by outfit. Per-mesh API and existing wildcard rules stay. See [Same-name keys](sdk/COMBO_EDITING.md#merging-same-name-keys).

## 1.0.7 · 2026-12-20

- Left and right lids are corrected separately from the native hunter's real eye shape, so blinks close fully and open eyes don't close by mistake. Recalibrated after changing eye shape; manual control, original gaze and the look-up limit stay.
- In Expression → Show advanced settings, set blink strength per character profile, see each eye's close peak over the last second, and reset to default. Watch the natural motion at 100% first, adjust if needed and save.
- With MHWI-HelmFace, helmets with keys moved into the face slot are recognised. Outfits that replace the face still need the requirements the author lists. When the source of the eye shape values can't be confirmed, the old measurement is used.

Upgrading keeps settings and presets; MHWKEYS v1 and v2 outfits don't need re-exporting. Before going back to an older version, if you saved a non-default blink strength, reset it and save, or restore your personal profiles from before the upgrade.

## 1.0.6 · 2026-12-19

- Automatic expressions keep the base face sculpt exported from Blender. For example with the smile key at 0.3, half smile is 0.65 and relaxed goes back to 0.3. Opposite motions gradually weaken a conflicting base expression on the same side.
- Default pupil look-up counts the face-sculpt value toward a soft limit of about 0.42. If the author set it higher, that value is kept and the automatic raise stops adding. Manual preview and custom signal ranges keep working as before.
- The mirror shows left eye, right eye and mouth-open weights from the real bindings. When a preset or another plugin takes over for a while, the local Expression page shows the final weight and follows the current expression again after release.

Upgrading keeps personal settings, presets and outfits. MHWKEYS v1 and v2 models that already store base weights don't need re-exporting.

## 1.0.5 · 2026-12-16

- Fixed combination weights on other parts briefly dropping when an NPC changes only a part without shape keys. For example when only the waist changes, the arm weights and fade progress keep going. Changing a part that really has keys, the character leaving or a change of identity still ends the old control.
- `npc002` and `npc2` in presets now both match normal NPCs and cutscene actors numbered 2. Characters with the same number are still controlled per instance.
- When a special NPC has no usable native face input, checked separate clothing or body meshes can still take equipment shape control. The face stays neutral and keys that can't be told apart safely stay closed. Linked plugins can check support with `WSK_NPC_EQUIPMENT`; the API layout is unchanged.

When upgrading from 1.0.4, close the game and merge the package's `nativePC` into the game root. Settings, presets and outfits are kept; no re-export needed.

## 1.0.4 · 2026-12-16

- Added seven tool pages: Face edit, Key groups, Rules, Animation, Drivers, Face capture and Preset manager. The Expression page keeps auto-matching, single-key tries and the mirror. Combination presets can be saved, imported and exported, and applied by equipment or character.
- Built in, with the original author's permission, the Chinese name library of the RE shape key system. Chinese, original and bilingual display and search. "Edit character" on the tool pages shows NPC Chinese names, keyed equipment and key counts, and tells same-name instances and cutscene actors apart.
- MHWKEYS v2 moving normals. The game, free mirror and classic mirror update normals and tangents together. v1 models keep their normals; moving normals need a v2 model.
- Fixed some large outfits showing "Part retry" again and again after leaving and re-entering save select.
- Added the optional `WorldShapeKeys_GetAPI` API to control key groups, temporary weights and absolute key time per character. Face capture needs its own input; the package has no face-capture bridge or sample recordings.

When upgrading from 1.0.0–1.0.3, close the game and merge the package's `nativePC`. Settings and outfits are kept; no re-binding. On its own use PgDn; with World Plugin Hub use the platform hotkey.

## 1.0.3 · 2026-12-15

- Fixed one material making the whole expression mirror fall back from "Free" to "Classic" after changing outfit. Hidden meshes don't affect the rest. Unrecognised materials use the general preview only on their own meshes.
- Wider native material support; better reading of cube maps, texture arrays, volume textures and mip levels. New outfits with the same materials don't need per-set support.
- Added "Mixed material", "General material" and "Material approximate" hints. Dynamic face-sculpt blending, scene light and shadow, refraction, wind and snow can still differ from the main view.

When upgrading from 1.0.0–1.0.2, close the game and merge the package's `nativePC`. Personal settings are kept; no re-binding.

## 1.0.2 · 2026-12-14

- Fixed some cutscene NPCs' expressions not moving after an outfit change. Checked with World Makeover 1.0.2 and the bath outfit on the Handler by the ship window in "A Fateful Encounter".
- A normal NPC and a cutscene actor with the same number each follow their own native face. With a hunter in the same outfit, blinks, gaze and mouth shapes stay independent.
- In Advanced settings → Same-scene diagnostics, "Next" lets you view "NPC 002" and "Scene 002" separately.

When upgrading from 1.0.0 or 1.0.1, close the game and install over the old files. Personal settings and look-up tuning are kept; no re-binding or saving needed.

## 1.0.1 · 2026-12-14

- Improved pupils going too high and showing too much eye white during big automatic look-ups. Slight look-up keeps its strength; further up, the pupil moves up more and more slowly.
- Covers 16 built-in profiles with look-up bindings, 21 mappings in all, including Shinano. Works for the player, teammates and compatible NPCs, with separate left and right eyes.
- Blink, look down, look left/right and mouth shapes are unchanged. Manual preview still has the full weight range, and custom signal ranges still work.

When upgrading from 1.0.0, close the game and merge the package's `nativePC` into the game root. Personal settings are kept; no re-detection or saving needed.

## 1.0.0 · 2026-12-13

**Same-version revision · PgDn**: the standalone panel hotkey changed from F8 to **PgDn (Page Down)**. With World Plugin Hub the platform's Home / F9 or custom key still controls it, and the plugin doesn't take PgDn. If you downloaded the old package, download again and install over it; settings keep working.

First public release, for Monster Hunter: World / Iceborne Steam 421810, Windows x64, DX12.

- Reads MHWKEYS v1 shape keys in MOD3. Drive them from native expressions, adjust single keys by hand, or play by motion frame.
- 17 built-in character profiles. Filter by facial area, search key names, set custom bindings and save.
- A separate expression mirror with face, half-body and full-body framing; rotate, zoom, pan and fold the toolbar.
- Save-select preview, independent expressions for hunters in the same session, and outfit changes on eligible NPCs. Everything is drawn only on your own PC.
- Can be embedded in World Plugin Hub; without the platform, PgDn opens and closes it. Main panel and mirror each switch between light and dark.

Upgrading from the 0.8.13 test version keeps settings. Classic mode status text is now always "Classic render" (经典渲染); the rendering itself is unchanged.
