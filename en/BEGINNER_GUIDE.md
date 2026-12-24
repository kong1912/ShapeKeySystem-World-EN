# Beginner guide: ShapeKey System for Monster Hunter: World

This page is new in the English fork. It's written for people who have never modded before. For every detail, see the [full user guide](USER_GUIDE.md).

## What does this plugin do?

Normally a costume mod's face can only move with bones, so anime faces look stiff in game. Many anime models (MMD, VRoid, game rips) come with **shape keys**: saved face poses such as "blink", "smile" or "mouth A".

This plugin reads your hunter's real face movement in game (blinking, talking, looking around) and plays the matching shape keys on the costume. So the costume's own face blinks, smiles and talks with your hunter.

It only works on costumes that **have shape keys saved inside the model file** in the plugin's format (called MHWKEYS). A normal costume mod won't change.

## What you need

| Thing | Why |
| --- | --- |
| Monster Hunter: World / Iceborne on Steam, version 15.23.00 | The plugin is made for this game version only |
| DirectX 12 turned on in the game options | The plugin only works with DX12 |
| A plugin loader | Stracker's Loader is what the author tests. Astera Loader with its Stracker's compatibility plugin also worked in our test (see below) |
| The plugin zip | From the [original release page](https://github.com/moon135246/ShapeKeySystem-World/releases/latest), file `ShapeKeySystem-World-v1.1.3.zip` (or newer) |
| A costume made for this plugin | The costume's author must have saved shape keys into it |
| HelmFace (only for HelmFace costumes) | If the costume puts its face in the helmet, you still need MHWI-HelmFace as before. The plugin recognises it |

## Install, step by step

1. Close the game.
2. Unzip the plugin zip. Inside is a `nativePC` folder.
3. Merge that `nativePC` into your game folder, the one with `MonsterHunterWorld.exe`. After this you should have `nativePC\plugins\WorldShapeKeys.dll`. (If you use a mod manager, you can also add the zip there as a mod.)
4. Install the costume with shape keys as its author says.
5. Start the game and wear the costume. Look at the face in the save-select screen or in Astera. It should blink and move on its own. You don't need to open any panel.

To uninstall, move `nativePC\plugins\WorldShapeKeys.dll` out of the game folder.

## The panel (optional)

Press **Page Down** in game to open or close the panel. It's in Chinese for now. The most useful parts:

| Chinese | English | What it does |
| --- | --- | --- |
| 表情 | Expression | Main page. Shows the costume's keys with sliders |
| 当前装备 | Current equipment | Which costume and mesh the plugin found |
| 自动识别角色 | Auto-detect character | Picks the right key profile (for MMD models, the "MMD" profile) |
| 打开表情镜 | Open expression mirror | A small window showing your face from the front |
| 恢复跟随 | Resume follow | Gives a key back to automatic after you moved its slider |
| 展开高级设置 | Show advanced settings | Extra settings, including blink strength |
| 眨眼幅度 | Blink strength | Makes blinks close more (raise it if eyes close only halfway) |
| 保存方案 | Save profile | Keeps your changes for next time |
| 中文 ⇄ | Chinese ⇄ | Switches key names between original, both, and Chinese |

Important: moving a slider takes that key over by hand, even at 0. Click **Resume follow** to make it automatic again.

## Show English key names without rebuilding

The plugin lets you add your own names for keys. You can use English:

1. Copy [examples/english_names_mmd.json](examples/english_names_mmd.json) to `nativePC\plugins\WorldShapeKeys\user\names\` in your game folder. (Make the `user\names` folders if they don't exist.)
2. In game, open the panel, go to Face edit (捏脸) and click Rescan (重扫).
3. Set the name display to Chinese mode with the "中文 ⇄" button. Your English names now show instead of the Chinese ones.

The example covers the common MMD face keys. You can add more lines in the same style: `"original key name": "English name"`. This only changes what the panel shows, not how anything works. We checked the plugin's code to make sure it accepts English text here, but haven't tested it in game yet.

## If the face doesn't move

Check in this order:

1. Is DX12 on?
2. Is the plugin installed? Look for `nativePC\plugins\WorldShapeKeys\runtime.log`. If there's no log, the loader didn't start the plugin.
3. Are you wearing the shape key version of the costume, and is the face part (often the helmet) equipped and visible?
4. Open the panel (Page Down). Does "Current equipment" show the costume? If not, the model file has no shape keys the plugin can read.
5. Did you move a slider? Click "Resume follow".

If you report a problem to the author, include the game version, plugin version, costume set number and `runtime.log`. Hide your Windows user name and character name first.

## What we found when testing it (Dec 2026)

We tested v1.1.3 on one HelmFace anime costume (a character on the Rajang Alpha slot):

- **Works with Astera Loader**: the plugin started and the Page Down panel opened with Astera Loader and its Stracker's compatibility plugin, even though the author tests with Stracker's Loader.
- **Works with HelmFace**: the face in the helmet was recognised and expressions played.
- **Cutscenes**: no face spikes in the end-of-battle cutscene. Bone-based anime faces had problems there before.
- **Problems we hit, both from how the costume was built, not the plugin**:
  - Blinks closed only halfway. Raise **Blink strength**, or save a stronger blink in the model.
  - The whole eye, including the white, turned with the gaze and covered the eyelids. Only the iris and pupil should follow the game's eye bones; the eye white should stay on the head bone.

## For costume makers (short version)

- The plugin reads shape keys saved at the end of a `.mod3` file in the MHWKEYS format. v1 = shapes only, v2 = shapes plus moving normals. Full format: [MHWKEYS](docs/MHWKEYS.md).
- The author's Blender exporter is a fork of MHW Model Editor: [MHW-Model-Editor-ShapeKeys](https://github.com/moon135246/MHW-Model-Editor-ShapeKeys). It has the **same add-on name** as the normal MHW Model Editor, so install it in a separate Blender (or separate Blender user folder). Don't replace your normal one.
- Keep the model's original key names. The plugin matches profiles by name (MMD, ARKit 52, VRoid-style names and others).
- For MMD models, the MMD profile drives these Japanese names: ウィンク２, ｳｨﾝｸ２右, まばたき, びっくり, じと目, 下瞼上げ, あ, う, 口角上げ (and left/right), 口角下げ (and left/right), 口横広げ, 口横狭く, 口上, 口下, 上, 下, 困る, 怒り. There are no gaze keys; the eyeballs keep following the game's eye bones.
- Test one key that isn't left-right symmetric first, to check the right area moves.

## Credits

The plugin is by **明月别枝 (moon)**: [ShapeKeySystem-World](https://github.com/moon135246/ShapeKeySystem-World), GPL-3.0-only. Character profiles build on [Dimcirui / ShapeKeySystem](https://github.com/Dimcirui/ShapeKeySystem). This guide and the English translation are by kong1912.
