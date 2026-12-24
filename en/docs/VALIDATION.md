# Validation scope

> English translation of [docs/VALIDATION.md](../../docs/VALIDATION.md). The Chinese original is the reference. Armor names: 冰狼套 = Frostfang/Direwolf-style set used as test outfit (`pl105_0000`), 浴场套 = bath outfit (`pl106_0000`), 矿石套 = ore set.

## 1.1.3 · Mesh flicker while expressions update

Two players ran the same pre-release fix code in the setups where they could reproduce the problem before. On the author's PC face flicker didn't happen again, and the original reporter confirmed that mesh flicker and the brief black face were both gone. Both kept their original outfits. These results only cover the scenes reproduced this time.

The offline test used 6 keyed meshes of one pl026 outfit under DX12, simulating sampling and vertex submits hitting an appearance manager that was updating expressions. Over 60 comparison rounds, 1.1.2 showed sampling breaks and draw fallback every round; after the fix both were 0. Replay checked vertex positions index by index but didn't simulate material shading; colour changes rely on in-game reports.

The expression confirmed in the last 64 milliseconds is reused only when the appearance manager explicitly returns `UPDATING` and identity and resource checks pass. Reuse doesn't extend that time limit. `wmpBusyReuses` in the log counts total reuses; one frame can be rechecked several times.

## 1.1.2 · Export starting values and manual adjusting

In-game acceptance used the same pre-release feature code and variant manager 2.1.1. On the `pl105_0000` set, `Toe_heels` and `Toe_highheels` both export with starting value 1. In the in-game screenshot both show `0.000` and "Return" (归还), and the player confirmed both feet were back in place. The frame counts below come from offline tests.

- The [public offline test](../../tools/test_handoff.inc) covers local and save-select relative keys, same-name totals and independent values, outside renewal, resume follow, explicit zero and vertex results. It also checks mounting and unmounting parts without keys, and generation changes of keyed parts.
- Offline comparison with a real model with 13 non-zero starting values and the WorldDiff 2.1.1 linking code. In the old version, with the outside side holding 1, setting 0 in the panel had no effect for 150 frames. After the fix all 13 stay at 0 and the last frame's vertex buffer check passes item by item. Taking turns setting fractions, handing back control and restoring export values also pass.
- Simulated outside value 0 with no transition, syncing every 5 frames, toggling another keyless part's ready state 10 times in 100 frames. The old version went back to export value 1 in 30 frames; after the fix, 0 frames. This covers keyless part refresh; flicker from other causes needs its own check.

## 1.1.1 · Vertex buffers and the expression mirror

| Setup | What was checked, and limits |
| --- | --- |
| Intel UHD integrated graphics, DX12, pre-release test build | Ore set save-select preview, waist and legs both `CUSTOM / WRITE_COMBINE / L0`. Eight-row base check passed; own buffer used. Kaguya bound 36/36; 859/859 items after the panel merge. Recorded separate binds equal restores; automatic expressions change. Entering a hub and manual adjusting on this device were not covered. |
| RX 9070, DX12, pre-release test build | Same outfit uses `DEFAULT` in save select and in a Moonlit private session. Save select updates directly; in the field it draws separately. After manually blinking the left eye it can resume follow, and the mirror no longer waits forever. It briefly showed waiting when switching back. |
| RX 9070 and WARP, offline DX12 | Each device tested the default heap, upload heap and two custom heaps. Each heap checked four mounts: normal head, slot-moved head, body, separate face. 236 frames × two hunters × three meshes × four mounts, 5,664 outputs, byte-identical to the 1.1.0 baseline. Manual and hand-back, remounting and shared source protection were also tested. |
| Refuse and recover | Readback heaps and upload heaps with a wrong base give zero submits, and recover after swapping in a valid resource. `GPU_UPLOAD` only checked the access policy, not on a device that supports that heap. |

The default heap keeps the old path. Other source buffers that pass checks are only read; the plugin submits expressions only to its own buffer. Device, queue, resource generation, model base and real draw ownership are still checked. A software device can't stand for every integrated graphics driver.

The mirror first checks one row, four zero-position vertices, six valid indices and matching skinning, then the runtime mesh description and draw range. Layout numbers the engine rewrites aren't compared. The public offline test covers mismatched geometry, skinning, indices, data length and live mesh fields. The release build logs less than the test stage; the release build was verified offline separately.

## 1.1.0 · Automatic expressions, cutscenes and API cost

The 1.1.0 in-game records come from the same running code before the version bump. The release only changed the version header, was built separately and ran the offline regression.

- Steam 421810, DX12, RX 9070. During "A Fateful Encounter", the normal Handler and the cutscene actor with the same number each recognised 626 keys and 42 bindings. The cutscene actor took about 203 ms from registration to first ready report; the log shows 21,113 draws in total, and both were cleaned up after leaving the gallery. When a camera cut briefly had no native signal, equipment mode was used. Ready time is not the same as first frame on screen.
- In save select, switching from Ryu to the Frostfang set. In a first-slot private session, the local hunter and two NPCs in the same outfit each drew on their own. With the local hunter in a keyless outfit only two remained; switching back restored three. Brow strength, mouth shape strength and reset to default were tested inside the Hub. 92 skips were recorded during outfit changes, zero device refusals, and 2,336,006 real binds and restores each overall.
- A 501-key model was compared in isolated DX12 with a 236-frame archived motion, SDK queries left on. The 118,236 public key records and 236 vertex readback pairs were byte-identical on the full and incremental paths. Eight alternating rounds, taking each round's mean work loop time, then the median of the eight: still about 59.4 → 18.2 µs, moving about 172.8 → 124.0 µs. Timing excludes waits replaced by the test host and can't be turned directly into game frame rate.
- Offline checks of per-channel case, aliases, LOD, area strength and old settings, manual and temporary control, cutscene rescans and instance isolation. Also 1, 2, 5 and 16 simulated people in the same and mixed outfits, covering a 501-key single mesh, a 626-key multi-mesh and staggered outfit changes, comparing public key records frame by frame. Endfield was checked with a synthetic key table for 44 automatic mappings, mouth combinations and plain ARKit fallback; not yet checked on a finished outfit with its own keys. Not tested in a public gathering hub.

## 1.1.0 · Separate hunter face models

Steam 421810, DX12, save-select preview. First Claire and Ryu, then Sakura, Geralt, Ciri, Bayek, Leon and Artemis. Dante's normal hunter face and the Frostfang set were used for comparison. HelmFace slot-moved keyed helmets had their own isolated replay. The local character was switched through an isolated try-on entry, and samples were told apart by the face resource really mounted.

- All eight native dedicated faces have 119 expression joints found by ID. After correcting by each eye's resting gap, all eight calibrations collected 61 trusted samples, with up to 89 valid signals each. Recomputing the natural expression thresholds for both eyes and the mouth from the same sample: Geralt went from 0/635 to 412/635, Ciri from 0/887 to 387/887. These numbers show the conditions for entering calibration, not blink counts or visual quality.
- The same keyed test model was reused temporarily at the eight face paths, confirming separate binding, restore and automatic expression readback for the FACE, EYES and SHADOW meshes one by one. Manual 0, 1 and resume follow were also checked on Ryu. On switching to Artemis the first vertex base didn't match; the plugin paused that channel and re-verified successfully 63 ms later. The test model was only for checking channels and is not distributed.
- The final build checks the face's position relative to the body with head bone 4. All eight paths have mirror upload numbers matching game readback records. With Ryu's left eye pulled to 1 in the panel, the right eye kept changing on its own, and after resume follow the readings and picture went back to automatic. The test only provided three face meshes, and the mirror couldn't fill the other five pieces from the original archives. With Claire or Ryu mixed with the Frostfang set, the mirror went from 119 local meshes to 122, and back to 119 when switching back.
- Two hunters with the same face used archived motions offset by 60 frames in an isolated DX12 replay. All 236 frames gave different character output, and all 1,416 face draw binds were restored. Also covered: wrong ownership, unmount and remount, a keyless model at the same path, root bone separation and single-player own buffer. The full eight-set matrix was not redone in real online play, quests or cutscenes.

## 1.0.9 Upscaler compatibility and exit protection

In-game on Windows x64, Steam 421810, DirectX 12 and AMD Radeon RX 9070. Tested on the same running code before the version bump; the 1.0.9 release build was checked separately. Two upscaler setups were tested separately.

| Setup | Verified behaviour |
|---|---|
| MHWSS 1.0.2 | From save select into a gathering hub; checked the local hunter and three keyed NPCs, repeated outfit changes, restore, the Hub and the mirror. In the last round all 4,014,542 separate binds were restored, zero device refusals. 184 early skips during outfit changes, all before writing vertex streams. 152 vertex bases match the file. |
| MHW-DLSS4 0.9.9 with OptiScaler, FSR 4.1.2 | In the acceptance round with sharpening at 0, checked automatic expressions, per-character drawing, outfit changes, the mirror and exit. The path actually running was AMD's FSR. |
| Isolated regression | Hardware and WARP cover zero to three layers of device proxy, device aliases, cross-device refusal, render queue changes, faults in in-flight submits, character change, bind restore and off-screen mirror drawing. Extra queue submits only simulate frame-generation timing. The invalid save-select window is a synthetic regression and can be re-run with `tools\test-offline.cmd`. |

Native DLSS, Reflex or frame generation were not tested on an RTX card, and the new MHWSS 2.1.0 was not run. Offline results don't show real compatibility, image quality or performance for those setups. The MHWSS 1.0.2 log still has a GetJitter error; a comparison with the four linked plugins disabled has the same entry. On the final exit, access errors from other plugins were logged; the shape key system wasn't seen in those stacks.

## 1.0.8 Same-name key merge and Mizuki

- Offline regression for same-name merging covers 18 profiles, 635 matching pairs and 5 character types, checking independent settings, save and reload, scope, animation tracks and face capture mapping.
- `tools\test-offline.cmd` checks 41 bindings, MMD coexisting and switching, case that tells brow keys from eye keys, look-up aliases, separate left/right blinks, smiling and half-closed eye shares, trimmed helper keys, base weights returning, manual zero and save/reload.
- Locally, two minimal MOD3 test files were built from the FBX's 554 non-basis keys and 12,570 face vertices. MHWKEYS v1 and v2 both auto-select Mizuki and give the same positions for 20 test poses. One hunter motion offset by 60 frames drove two instances; after warm-up each format checked 226 frames, 452 DX12 draws and restores, plus the shared base and mirror vertices.
- The test model uses a simplified skeleton, and v2 only compared positions. Original material and test containers are not in the repository.
- Also tested in game with the installed pl128 finished mod on Steam 421810, DX12, with HelmFace. After the head moved to the face slot, three keyed mesh rows were found, 554 keys each, main face 12,848 vertices. Save select and the private gathering hub both recognised Mizuki, 41/41 bindings.
- 2,814 local pose records from save select and 4,510 from the hub were each recalibrated and replayed offline on the real Mizuki and Shinano MOD3 files. Before the fix, 1,134 records had a combined close estimate above the input by more than 1 percentage point on at least one side; after, 0. Shinano's 42 weights and Mizuki's weights other than plain close, half-close and lower-lid raise didn't change in any sample. Closing was estimated from eyelid key offsets; record counts aren't separate actions, and no per-frame screen pixel measurement was done.
- In the same-track replay, all 40 of Mizuki's automatic keys reached non-zero values, and four-way gaze matched Shinano. Tongue out had no motion trigger set. After the fix, idle, joy 1 and 2, sorrow and taunt were checked at Moonlit with the classic mirror, rechecking smiling eye and E mouth readings.

## 1.0.7 Hunter eye shapes, blink strength and head outfits

The public `tools\test-offline.cmd` covers separate left/right adjusting, peak records, saving and restoring profiles, invalid settings, manual override and old calibration. The special checks below used local recordings and outfits that are not shipped with the source.

- 8 sets of real hunter recordings, 36,631 frames, were fed into the Florence body version, checking DX12 main face vertices and mirror data frame by frame. At 72 aligned moments the difference from separately computed left/right eye weights was below 0.000001. Female eye 4 uses the identity transform, eye 6 closes fully on a deep blink, eye 17 returns to natural calibration, and all 37 base axes collected 61 trusted samples. Recalibration also affects some brow, mouth corner and smiling eye combinations.
- 12 gaze channels and the look-up curve were checked in 108 simulated rotations. Also compared: per-character drawing and restore for a normal head, a simulated MHWI-HelmFace face slot and the body version, plus switching face source on the same pose, short frame gaps and identity changes before submit.
- On Steam 421810, DX12, during development: male and female hunter edit preview, save select, gallery and private hub were tested in game. Without an extra blink animation pack, female eye 4 with the Florence body version closes naturally and opens again. Other eye shapes were mostly checked in the editor and with recorded replays; finished outfits, extreme eye positions and combat scenes were not each verified.
- Face-swap value snapshots were checked with a test provider. Face-swapped teammates and special heads whose real eye shape can't be confirmed keep the old measurement. NPCs and Palicoes keep their old branch.

## 1.0.6 Base face sculpt and automatic expressions

`tools\test-offline.cmd` includes a regression for relative key [base face sculpt and automatic expressions](MHWKEYS.md#base-face-sculpt-and-automatic-expressions); from 1.0.8 it covers all 18 built-in profiles, direct and formula bindings, custom bindings, opposite motions, same-vertex stacking under masks, mute and different ranges. The look-up check also covers 22 bindings in 17 profiles, non-zero bases, bases at or over the soft limit, separate left/right ranges and neutral return. Also checked: manual 0, unbind, model change, combination takeover and exit fade, panel readings, mirror vertices and moving normals.

- 3,234 sample points replayed from the archived Handler motion in "The Hope Entrusted". The bath outfit's 42 weights and whole-face vertex CRC match the historical record. In an isolated copy with the look-up base set to 0.3, the automatic look-up peak was 0.413.
- In isolated DX12, archived skeletons of the local hunter, a teammate, a normal NPC and a cutscene NPC were given different eye angles, checking separate weights, vertex readback and handing back temporary control. Other profiles were checked with key names and synthetic signals, not by looking at each finished outfit in game.

## You can re-run these

On Windows, after installing the [build tools](BUILD.md), run `tools\test-offline.cmd` in the repository root. It uses synthetic meshes and data in the repository, and writes test files under `build/tests/`. No game install, DLL loading or character models needed.

| Test | Pass condition |
| --- | --- |
| Standalone entry and Hub | PgDn toggles the standalone panel; F8, Home, F9, Page Up, other registration ids and plain key messages are refused. When the Hub takes over the standalone entry is off; after confirmed unregistering it may return; listening stops on close |
| MOD3 v237 and MHWKEYS v1 | Normal models return an empty list; keyed models evaluate; masks, mute, manual enable and clamping give the expected results |
| MHWKEYS v2 | Checks static meshes, normal-only keys, parent cancel-out, masks, mute, absolute time and tangent handedness; refuses invalid records |
| Chinese names and face capture | Checks built-in translations, user overrides, separator rows, same-name NPCs, cutscene identities, equipment and key counts, face capture mapping |
| Invalid input | Refuses failed checksums, out-of-range indices, duplicate key names, embedded zero bytes, invalid UTF-8, unordered absolute key frames |
| Relative and absolute time | Model default time 13, explicit time 0, panel override 0, last frame and linear tracks each give the expected value; duplicate times are refused |
| Automatic look-up | Small look-ups keep the original response, and weights at bigger angles keep rising smoothly. Checks 26 mappings in 18 profiles, both-eye averages, left/right directions, manual full range and unrelated signals |
| Cutscene NPCs | Tells normal NPCs and cutscene actors with the same number apart, checks ownership of original face and equipment, refuses wrong ownership and stale identities |
| NPC equipment control | Checks leading zeros, out-of-range numbers and invalid suffixes; excludes mixed meshes with face evidence and keys without valid offsets |
| Characters and saving | 19 profiles, Shinano 42 and Mizuki 41 matches, LOD and alias normalisation, explicit unbind, manual values, resume follow and save conflicts |

After packaging, run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File tools\package.ps1 -VerifyOnly` to recheck the x64 DLL, version, file list, the nine files in the ZIP and the archive hash.

## 1.0.5 NPC linking

- Passed the old C API layout check. The 1.0.4 C++ test sample compared the feature set exactly and misjudged new abilities. With the old header kept and bitwise checks, it passed the release DLL load and linking fixture regression. The new sample can also load the 1.0.4 DLL. See [Plugin integration](../sdk/INTEGRATION.md).

- Tested with the appearance manager and variant manager in a DX12 private hub. NPC 710 got keyed Frostfang arms; in two rounds only the keyless waist was changed, 5 times. Across 101 sample points all 13 arm controls stayed valid and the test key weight stayed 1. The hunter changed outfit 4 more times; the 21 sample points in the hold range were also as expected. After changing to other keyed arms, the old control was removed. Sampling didn't cover every displayed frame.
- In game used the candidate build before release; the release commit only changed the version number in running code. Equipment control for NPCs without an original face, mixed mesh exclusion, isolation of normal and cutscene instances with the same number, and keyless part changes during a fade were verified with offline fixtures and DX12 buffer readback. No NPC naturally missing its original face was met this round.
- While reinstalling shared body pieces, the bath outfit mesh was once seen stretched; the natural trigger isn't known yet. Temporary VRAM watching tools and manual fault tests don't ship in the release.

## 1.0.4 Local verification

- The 1.0.4 build retested the standalone panel and the seven Hub tool pages, character switching, Chinese search, drafts and presets. A standalone calling sample checked the release DLL's exports and struct layout; isolated tests checked several people in the same outfit, control ownership, timeouts and outfit-change invalidation. Face capture used local input samples.
- Static and moving bath outfit files exported from Blender were compared key by key offline. 388 of 501 targets change normals; positions, UVs, bone data and tangent handedness match. DX12 and DX11 hardware buffer readback checked moving normals and restoring the originals. A 24 MiB resource reuse test refuses different resources or content changed by others.
- In-game records come from the same running source before 1.0.4 was finalised; the release commit only changed the version number in running code. In save select a temporary v2 sample of the Frostfang set tested automatic expressions, manual left eye, resume follow, free mirror and classic mirror. After the fix, entering save select three times in a row was recognised each time. The mirror sampled 134 times, and position and normal/tangent data matched the submitted values. Of the game's 14 readbacks, 8 could be matched to a mirror sample from the same submit and all agreed; the other 6 had no sample with the same number.
- Moving normals were not specially tested in real online play, quests or NPC cutscenes. The sections below keep records from earlier versions.

## Expression mirror free mode (1.0.3)

After a Frostfang set update, `EM115_Mt` in the leg model made the whole outfit fall back. After the fix the draw method is chosen per visible mesh. In game used a local fix build labelled 1.0.2; the 1.0.3 release commit only changed the version number in running code.

- In game: switching back and forth between the Frostfang set and the bath outfit, then rechecking the Frostfang save-select preview with the extended materials. The last round recorded 119 free previews and 43 deliberately chosen classic previews, with no unexpected free-mode fallback. Counts are per mirror sample.
- Offline: 32,493 material records in 11,053 MRL3 files. Of the 105 `_Mt` material families listed from the original shader package, 93 used real resource samples, 9 used templates and 3 used constructed inputs. On controlled meshes, the original and a compatible modified shader package gave 225 byte-identical output bitmaps.
- 88 classes use native vertex and pixel program pairs, 15 use a vertex program suited to character skinning, and 2 use the general preview. A program match only says which program was used. The mirror can't fully get scene info such as dynamic face maps, contact shadows, environment probes or wind/snow collision, and not every material's picture was checked in game. Details in the [code tour](ARCHITECTURE.md).

## Cutscene NPCs and automatic look-up (1.0.2 and earlier)

Appearance manager 1.0.2 put the bath outfit Shinano on the Handler. In the gallery's "A Fateful Encounter", the normal NPC and the cutscene actor by the ship window are both 002. Each recognised 501 shape keys and 42 bindings. In game, the Handler by the ship window was confirmed to move her eyes, open her mouth and smile with closed eyes.

Over two playbacks with a diagnostic build, pairing by character identity, input batch and draw record gave 6,469 samples of the hunter and the cutscene Handler both in the bath outfit. Each was seen closing eyes and opening the mouth on their own. Sample counts are per plugin sampling batch; draws in one batch may land on different frames. In a replay the Handler was switched to the keyless Frostfang set and back to the bath outfit, confirming the old driver was removed, the new expression came back, and the hunter kept following on their own.

With the capture code removed, "A Fateful Encounter" was replayed, and "The Hope Entrusted" was used to check the normal Handler's look-up. In game used a local compatible build labelled 1.0.1; the release commit only changed the version number in running code. The Handler's 3,234 pose replays also checked automatic look-up. Other profiles were checked by key names, bindings and synthetic signals, not yet on each real outfit.

## Earlier local verification

These results come from replays, hidden windows and hardware DX12 tests in an isolated setup, using existing real traces and locally installed sample mods. The raw material, captured data and internal test programs are not in the public repository.

| Area | Checked |
| --- | --- |
| Save select and outfit changes | 38 scene checks covering character priority, loading, resource switching and stale identities |
| Hunters in the same scene | Two same-outfit traces, 646 moments; after swapping characters, 2,584 results matched the matching single-player baseline |
| Full-lobby simulation | Two traces offset in time to simulate 16 people, 300 frames each. In a fully passing round, weights, vertices and upload decisions were compared item by item, checking 4,800 separate draws and 4,800 base restores |
| NPCs | 7 NPC replays, 2,965 valid draws. Also the local hunter, a teammate and two NPCs sharing one model |
| Panel | PgDn without the Hub, platform hook-up and fallback, 80 page switches, 48 mixed colour cycles, editing while saving, outfit change interrupting a drag |
| Expression mirror | Framing switches for the bath and Frostfang sets, free and classic preview, folding 100 times at each of four widths. In 24 fixed-frame comparisons, pixel differences outside the button after folding, and after expanding back, were 0 |

**1.0.0 history**: in one release-candidate full-lobby replay, frame 37 hit a separate-draw match assertion failure. The original record didn't have enough information to find the cause. After adding diagnostics, the full regression and six back-to-back retests under the same conditions passed, without loosening the check. If it happens again, tell apart weight and vertex errors, broken draw relations, and timing changes caused by test load.

## Limits

- NPC and two-player in-game tests come from existing records. 16 people is a simulated load, not a test with 16 real players online. The plugin has no cross-client expression transfer.
- Successful matches on sample outfits don't guarantee the same result for every outfit, skeleton, mirror material or game update. Test results also don't say anything about frame rate.
- When reproducing a problem, note the game and plugin versions, set number, the mesh shown in the panel, character profile, scene and order of actions. Don't share saves, full memory dumps, account details or unprocessed online records publicly.
