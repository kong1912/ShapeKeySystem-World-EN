# Code tour

> English translation of [docs/ARCHITECTURE.md](../../docs/ARCHITECTURE.md). The Chinese original is the reference. Source file names are in Chinese; the English meaning is given in brackets.

The World version runs inside the local game process. Start at the [plugin entry](../../src/游戏内形态键.cpp) (游戏内形态键 = in-game shape keys), then jump to the module for the problem you are looking at.

| Question | Main files | What to look at |
| --- | --- | --- |
| The equipment is on, so why no keys? | [装备驱动](../../src/装备驱动.inc) (equipment driver), [形态模型](../../src/形态模型.hpp) (shape model) | Which part is really mounted, file version, extension checks, vertex base and load retries |
| How are equipment head and face told apart? | [模型部位](../../src/模型部位.hpp) (logical parts), [世界装备接口](../../src/世界装备接口.hpp) (mount checks), [猎人眼睑](../../src/猎人眼睑.hpp) (eyelid calibration) | A separate face is verified through controller slot 7 for the current hunter, resource and skeleton, and output uses its own vertex stream. The mirror checks position with the shared head bone 4. |
| Why did auto-detect pick this character? | [角色方案](../../src/角色方案.hpp) (character profiles), [内置角色表](../../src/内置角色表.inc) (built-in character table) | Name normalisation, aliases, priority, drivable item count |
| Where do eye and mouth weights come from? | [原生表情](../../src/原生表情.hpp) (native expression), [表情控制](../../src/表情控制.hpp) (expression control), [面板方案](../../src/面板方案.hpp) (panel profiles) | Native signals, time tracks, key bindings and manual overrides |
| How are settings reused after an outfit change? | [方案迁移](../../src/方案迁移.inc) (profile migration), [面板保存](../../src/面板保存.inc) (panel save) | Material and key name traits, old profile recognition, revision numbers and save conflicts |
| How does one model show different expressions? | [同场角色](../../src/同场角色.inc) (same-scene characters), [姿态提交](../../src/姿态提交.inc) (pose submit), [分人绘制](../../src/分人绘制.cpp) (per-character drawing) | Sampling by identity, telling shared resources from separate draws, and restoring after drawing |
| Why does an NPC stay neutral? | [NPC身份](../../src/NPC身份.hpp) (NPC identity), [NPC装配](../../src/NPC装配.hpp) (NPC assembly), [NPC表情](../../src/NPC表情.hpp) (NPC expression) | Checks the outfit parts and native face belong to the same NPC, finds usable joints |
| How is the panel opened? | [中文面板](../../src/中文面板.cpp) (Chinese panel), [平台接入](../../src/平台接入.hpp) (platform hook-up), [平台控制](../../src/平台控制.inc) (hotkey manager), [平台页面](../../src/平台页面.inc) (platform page) | The standalone window registers PgDn while the game is in front. Once the Hub is connected, the platform alone opens it |
| How does the mirror preview update? | [表情镜同步](../../src/表情镜同步.hpp) (mirror sync), [表情镜窗口](../../src/表情镜窗口.cpp) (mirror window), [镜窗收放](../../src/镜窗收放.inc) (mirror fold) | Takes model and pose from the local character, uses its own camera and preview renderer; folding only changes the UI |
| How do the tabs and Chinese names work? | [组合编辑](../../src/组合编辑.hpp) (combination editor), [编辑角色](../../src/编辑角色.hpp) (character menu), [键名库](../../src/键名库.hpp) (key name library) | Character ids, same-name separation, search, built-in and user translations |
| How do other plugins switch combinations? | [组合接口](../../src/组合接口.hpp) (API), [分人组合](../../src/分人组合.hpp) (per-character combinations), [SDK](../sdk/INTEGRATION.md) | Scope, conflict rules, renewal, hand-back and equipment generation |

## Moving normals and resource reuse

The [model decoder](../../src/形态模型.hpp) reads static or moving meshes by file version. v2 evaluation adds up target directions in floating point and finally writes back normals and tangents. After a successful [submit](../../src/同场批量提交.inc), the [mirror](../../src/独立绘制.hpp) updates positions and appearance streams from the same submit. v1 still uses static normals.

When re-entering save select, the game may reuse a vertex buffer that still holds the last expression. The plugin registers an id in the resource's private data and keeps a limited number of written mesh snapshots. When hooking up again it checks the id, offset, base and last written values, so ownership isn't decided by address or model name alone.

## Identity and control scope

**Local manual values and other people.** Each character uses its own pose input. Sharing an outfit file doesn't mean sharing weights. The Expression page and the mirror act on the local character. Face edit and the other tool pages use the chosen character's instance and generation. Online and NPC features only affect drawing on your own PC.

**Same-name NPCs in cutscenes.** A normal NPC and a cutscene actor with the same number can exist at once, even sharing body, face and outfit models. The ship-window shot in "A Fateful Encounter" uses the cutscene actor; the Handler in "The Hope Entrusted" (被托付的希望) keeps the normal NPC. After checking which body the original face and parts belong to, each instance is sampled and submitted on its own. Cutscene identities also check body path, skeleton and pose buffer. When ownership is unclear, driving that instance pauses.

In Advanced settings → Same-scene diagnostics, `NPC 002` and `演出 002` (Scene 002) can be viewed separately. `face=story` in the log only tells the normal face type. To check a cutscene actor, look at `actor=cinematic` and the `restored` increase in the same generation. `changed` alone only means the input changed; it doesn't prove the face was drawn.

**Automatic bindings and manual overrides.** An explicit unbind in the panel, a manual value of 0, and nothing set are different states. Resume follow deletes the manual override. Absolute keys use the panel time first, then the play track or motion frame, then an explicitly set control time, and finally the model's time.

**Default look-up.** `defaultSignalWeight` in [原生表情](../../src/原生表情.hpp) handles `GazeUp`, `EyePitchPosL` and `EyePitchPosR` from the raw angle. It keeps the 1.2° start and a linear response up to 3.56°, then smoothly reduces the gain. Past the old 13° full point, bigger angles still give different weights. [The automatic driver](../../src/游戏内形态键.cpp) does this conversion before profile blending and short frame-drop decay. Explicit `signal` ranges, manual values and play tracks keep their old behaviour.

**Panel and settings files.** `profiles.txt` stores character settings. `ui.ini` stores colours separately. Saving a profile takes a snapshot first, writes a temp file outside the lock and replaces the file, and finally compares revision numbers, keeping edits made while saving. The mirror's temporary camera and toolbar state are not written to character profiles.

Version dependencies, tests and building: [Build](BUILD.md) and [Validation](VALIDATION.md).

### Free mirror materials

The mirror looks up MRL3 by the MOD3 mesh's material id. It matches the [sub-scene catalogue](../../src/子场景指纹.inc) by shader, local constant blocks, 4 or 8 weights and blend mode. The catalogue stores program hashes, constants and texture slots. It can be regenerated from the original Steam 421810 ShaderPackage.sdf with [mirror_catalog.py](../../tools/mirror_catalog.py) (its SHA-256 must match the fixed hash in the script); the two arguments are the absolute paths of the input SDF and the output .inc. This is only needed during development. The plugin reads local programs as needed and checks each one's SHA-256 before handing it to its own D3D11 device.

Meshes that don't match use the [general material](../../src/通用材质.hlsl) on their own. That path keeps the shape vertices, skinning, camera, lighting and depth, and approximates base colour, normals, glow and transparency. Missing resources can't be restored, and special offsets, refraction and animation may differ. Classic mode keeps the old preview rules. New outfits don't need their set number or material names registered.

On each equipment reload, `mirror.log` records loaded and skipped mesh counts, native and general material counts, how often a failed read used a default texture, and the first error reason. The mirror's status bar follows the currently visible meshes; hidden rows don't affect it.

#### Program choice and limits

The catalogue lists 105 names ending in `_Mt`. 88 use the original sub-scene vertex and pixel programs. Chains and two ground materials switch to standard character skinning after checking that the vertex output signature fits the pixel program. Snow, waves and nine plant types, 12 groups in all, use the mirror's skinning vertex program with the matching non-instanced native pixel program. For EC_Mt, PL_Wp_Mt, or empty and debug programs, the preview uses existing textures or a neutral colour, so a debug checkerboard isn't shown as cloth. At runtime each program's bytes are checked by program number; the package has no original programs or models.

Local constants are mapped by register into up to four blocks; an empty layout allows zero blocks, and shared constants are optional. Joints are bound only on registers that actually declare a skeleton. In TEX v16, +32 is the layer or face count and +40 the volume depth. Loading checks each level's bounds and the total budget. Arrays, cubes and volume textures each use a resource view of the matching dimension.

The mirror doesn't get the main camera's contact shadows, GBuffer, dynamic face maps, full environment probes, scene fog, extra mesh update buffers or wind and snow collision. Those features are turned off per material, use static inputs or local estimates. tSceneEnvMap is a low-frequency approximation from scene light, refraction samples the mirror's own picture, and the wave emitter count is zero. Matching programs doesn't mean the full engine is reproduced. In the log, native, adapted and universal count native pairs, adjusted vertex paths and general paths. partial counts meshes among them with a marked limit, overlapping the first three. probes, meshUpdates, environment, waves and faceLayers record declared dependencies; they don't prove the game's dynamic inputs are available.
