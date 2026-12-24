# World ShapeKeySystem · Win64 linking API v1

> English translation of [sdk/接入说明.md](../../sdk/接入说明.md). The Chinese original is the reference. For plugin developers; mod users can skip this.

If you need to provide the eye shape values really used after a face swap, see the [optional read-only hunter eye shape snapshot](HUNTER_EYES.md). That query path doesn't change WSK1's structures or version.

[WorldShapeKeys.h](../../sdk/WorldShapeKeys.h) is the reference. The API exists from release 1.0.4. Probe for it directly to stay compatible with old versions and local builds. Clients don't need the Hub, and the shape key plugin doesn't depend on WorldDiff.

## Order of hooking up

1. In a normal update callback, probe for the loaded module with `GetModuleHandleW(L"WorldShapeKeys.dll")`, get `WorldShapeKeys_GetAPI`, and call `query(WSK_ABI,sizeof(WSK_API))`. A null pointer means the plugin is missing, old, or doesn't support this layout; probe again later. Don't call it from DllMain, don't load the plugin for it, and don't unload it. See `FindShapeKeys` in [WorldDiffExample.cpp](../../sdk/WorldDiffExample.cpp).
2. Read `revision()`. 0 means the worker thread isn't ready yet; the first read also wakes the catalogue scan. Get the count with `actors(nullptr,0)`, then pass an array you allocate. All list functions return the total and write at most capacity items. If the count is larger than the capacity, or revision changes during the scan, read again. 0 people usually means no usable keyed model yet. You don't need to read the whole catalogue every frame.
3. `kind` tells apart local, save select, teammate, normal NPC and cutscene actor. Compare this frame's `actor` with WorldDiff's entity. For teammates also check `record/token` and the slot counted from 0. For NPCs check the body and parts; the `npc` number is for display only. `face` may be 0 for a while. Compare `attachment/model` with the real part and resource. All addresses are read-only identity markers: never dereference them, write them to disk or use them as cross-session ids. Don't find people only by same equipment or NPC number.
4. For each person keep this `WSK_Target{id,revision}`. `keys` lists the controls of keyed meshes, `get` reads one. Key ids start at 1 and are only valid inside this target. For saving, store the part, logical model path, mesh signature, original key name and absolute flag. Paths are lower case with /, without nativePC and extension. Parts 0 to 4 are head, body, arms, waist, legs. When `api->features & WSK_INDEPENDENT_FACE` is set you can also get separate face part 5, for example `pl/f_face/face004/mod/f_face004`. A helmet moved by HelmFace is still 0. Check the part range first; clients that only handle the five armor pieces skip unknown parts and keep the original key id. `mesh` is the raw MOD3 row number, for diagnosis. Repeated identical signatures are marked `WSK_AMBIGUOUS`; only allow the user to point at this row explicitly, don't migrate automatically. The appearance manager's private cache uses the restored logical path.
5. On invalidation, map change, outfit change or a character disappearing, drop old ids, list again and match by unique identity. `rescan()` only posts an async rescan request covering all characters and presets; don't call it repeatedly while polling. Rescans, equipment changes or rebuilt control targets may cancel all temporary control. `revision()` also changes with catalogue changes such as the active preset. Current key values, conditions and option changes need direct queries; the catalogue number doesn't go up every frame.

## The two ways can be mixed

**Author presets**: in `catalog`, `WSK_LIST_PRESET` is the presets usable for the current instance and equipment; `WSK_LIST_GROUP` and `WSK_LIST_OPTION` belong to the active preset. Submit `WSK_PRESET` first with name set to the preset. Later items in the same batch can submit group name and option with `WSK_GROUP`; value is strength 0 to 1, and full strength must be 1. A batch applies in order; query the real matches on the next work frame. When switching presets, existing group options try to match by group name; missing ones are kept until timeout and marked skipped. After a person or outfit change, let the variant manager keep the intent, re-match and resend explicitly.

| Need | Do |
| --- | --- |
| Not specified | Don't submit that group. If you took it over before, send that group once with release=1 |
| Turn off on purpose | WSK_GROUP with empty option and release=0. Blocks default and conditional options and releases the group's keys to lower layers |
| Choose an option | WSK_GROUP with name, option, strength and duration |
| Set to 0 | WSK_VALUE, value=0. Explicitly held, clamped to the model's limits |
| Resume follow | Same op and key or name, release=1; only hands back this item from this source |
| Clear this source | `release(owner,target)`; for all characters pass an all-zero target |

**Player values**: submit several `WSK_VALUE` items per instance at once. Each item replaces this source's target at that address; items not submitted stay until released or timed out. Relative keys keep their real limits. Absolute meshes have one virtual key `@time`, using model frames, with the `WSK_ABSOLUTE` flag. If not set, the model, animation or manual time is used; an explicit 0 is different from handing back. `initial` is the model's starting value; muted relative keys report an effective default of 0. `base` is the result before linking, `current` this evaluation, `target` the end of the transition. Empty `owner` means following; `WSK_MANUAL` means there's an existing manual value underneath. `WSK_BLENDING` means a transition or smoothing is still running. Pause mode restores the neutral model first.

1.0.6 added [base face sculpt with automatic expressions](../docs/MHWKEYS.md#base-face-sculpt-and-automatic-expressions). When following automatic expressions, `base` already includes this instance and key's base value and same/opposite signals. Outside plugins don't need to add `initial`. `WSK_VALUE` still sets the target value. To get automatic expressions back, release control; sending 0 takes the key over.

**Manual takeover in 1.1.2**: after the player drags a relative key on the local or save-select Expression page, any `WSK_VALUE` on that key steps aside for now. `owner` is then empty, `WSK_MANUAL` is set, and old requests still kept report `WSK_CONFLICT` in `claims`. Repeating the same value or renewing doesn't take control back. After changing the target value, the plugin takes over with the original transition settings. When the player clicks "Resume follow", outside requests still valid take effect again. This only applies to keys really dragged on the current instance; loading saved manual weights doesn't trigger takeover. When a keyless part refreshes alone, other keys' targets stay valid.

```cpp
WSK_Edit edits[2]{};
edits[0] = selectGroup("心情", "微笑", 1.0f);  // helper in the example: group "mood", option "smile"
edits[1] = value(exactKey, 0.0f);             // only controls the one key that matches exactly
WSK_Result feedback[2]{};
auto code = api->submit("WorldDiff", actor.target, edits, 2, feedback);
// Renew while your control is in effect. At the end release only your own source.
api->renew("WorldDiff", actor.target, 1000);
api->release("WorldDiff", actor.target);
```

## Threads and conflicts

- The API is a Windows x64 C ABI with 8-byte alignment. Zero every struct first. Strings are NUL-terminated UTF-8, lengths in bytes, leaving room for the end. owner must be unique, 1 to 63 bytes, and must not start with @. The caller owns all arrays; functions don't keep outside pointers. The API table belongs to the plugin. Ordinary worker threads may call it concurrently. There is a short internal mutex; don't call from graphics hooks or while holding another plugin's lock.
- `submit` takes 1 to 2048 items, and results is the same length as the input. It's processed in order inside one lock; valid items can partly apply. Each target has at most 4096 control addresses, and each address at most 8 sources. `priority` is 0 to 100. On the same address the higher priority wins, then whoever last changed the target. Repeating the same value and `renew` only renew; a source that lost priority can't win back through keep-alive. A lower-priority source still valid can take over after the higher one leaves.
- Automatic, animation and manual values from the original modes are the bottom layer; groups override item by item, earlier groups first. An exact single key beats all groups. Editor tries use their own source at priority 100. The user can take back all sources on the current character; resending can take over again. Submits or renewals don't save old personal profiles.
- `ttlMs` is 1 to 60000 ms; 0 means 500 ms. 1000 ms renewed every 250 ms is recommended. enterMs and exitMs are each 0 to 60000 ms; 0 switches at once. Curves 0 to 4 are linear, smooth, ease in, ease out, jump at end. Reversing midway continues from the current value; releasing moves toward the lower layer's changing value. Option tracks count from when the option takes effect.
- `claims` shows sources, requested values, priorities and remaining time. `signals` shows this evaluation's normalised native expression and valid bits. `WSK_INPUT` accepts `combat` and `in.*` named inputs for conditions and mappings to read; it can't reach other characters. Signal input has no interpolation of its own; smoothing is set by preset mappings.
- `WSK_OK` means done or evaluated, `WSK_PENDING` waiting for a work frame, `WSK_PARTIAL` partly done, `WSK_CONFLICT` a control conflict, `WSK_DISABLED` paused. Negative errors in the header tell apart arguments, stale, missing target, not ready, capacity and internal errors. A group's matched, missing and status show hits and skips. Query values are evaluations; they don't prove anything is visible or drawn by the game. Check actor.status when displaying. One listing is consistent; several queries may span frames.

## Equipment control for NPCs without native face input

From release 1.0.5 callers can check `api->features & WSK_NPC_EQUIPMENT` bitwise. This keeps the WSK ABI 1 structures and function offsets. Older plugins don't have the bit and behave as before. Check the abilities you need bit by bit. The 1.0.4 test sample asserted `features == 127`; 1.0.5 added bit 128, making 255. If you need all old abilities use `(api->features & 127u) == 127u`; if you need one, check that bit alone.

- `WSK_NPC` and `WSK_CINEMATIC` can share a number. In WSK1, `npc002` and `npc2` match by decimal value. Commands must use each instance's latest `target.id` and `target.revision`.
- When the original face isn't found, the skeleton doesn't fit or there's no valid native input, but a checked separately drawn equipment channel exists, the character reports `WSK_PARTIAL` and every key of that instance has `WSK_NO_FACE_INPUT`. Check this flag even when `actor.face` is non-zero.
- Without face input, submit only to keys with `WSK_EQUIPMENT` and a usable status. Other keys are `WSK_UNAVAILABLE`; mixed group options apply only the usable items. Check each result; release still works. Negative character or key status, pause, not ready and stale targets never count as success.
- Only parts that pass real ownership, base and own-buffer checks are evaluated. Classification uses the model's original material and key names, known face matches and real deformation data. Mixed meshes with face keys are excluded entirely. Separator rows, ambiguous targets and meshes with no recognisable evidence aren't separate equipment channels. MHWKEYS v1/v2 has no part meaning field, so custom outfits with unclear names may be skipped.
- With no qualifying channel, the character may not enter the controllable list, or reports `WSK_UNAVAILABLE`. After missing, remounting, restoring the original face or a change in input ability, list again; old handles may be invalid. This state doesn't mean the character is visible on camera.

## Panel merging and per-mesh access

The 1.0.8 same-name merge only affects the panel and the new [WSK1 outfit selection](COMBO_EDITING.md#same-name-channels-within-an-outfit). `actor.keyCount`, key ids, `WSK_VALUE` and each range stay per original mesh. To work on one mesh, keep using key ids of the current instance and generation. When the main slider takes manual control, keys following it also report `WSK_MANUAL`.

`WSK_NO_DELTA` is an optional hint: the relative key and its parent have no vertex or normal records. It can be controlled normally; the visible effect comes from other members. Missing this flag doesn't guarantee a visible change.

## Chinese key names and separator rows

The API table and struct sizes are unchanged. `WSK_Key.name` is still the model's original key name. If a preset alias exists it's given first; otherwise `alias` can return the library's translation with the `WSK_TRANSLATED` flag. Don't save that fill-in as an alias the player wrote. `category` can return a Chinese category. Without a translation the original name is used. Rows with `WSK_SEPARATOR` are group headers; lists keep them to keep the original index, and callers should skip them. Display names must not be used as cross-instance keys.
