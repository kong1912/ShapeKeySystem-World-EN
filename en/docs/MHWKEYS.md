# MOD3 shape key data · MHWKEYS v1 / v2

> English translation of [docs/MHWKEYS.md](../../docs/MHWKEYS.md). The Chinese original is the reference.

[User guide](../USER_GUIDE.md) · [Real reading and evaluation code](../../src/形态模型.hpp) · [Smallest triangle mesh sample](../../tools/test_offline.cpp)

From 1.0.4 the plugin reads both v1 and v2; releases 1.0.3 and older read only v1. Models with static normals can keep exporting as v1. For moving normals, a Blender exporter that supports v2 writes target directions, and you need a game plugin that supports v2. With only an old game plugin, the shape keys of a v2 model won't work. The format uses little-endian integers, IEEE 754 single floats and UTF-8 strings. All offsets are in bytes; indices start at 0.

## Where the extension goes

For MOD3 v237. From the file header read the mesh count (offset 8, u16) and the starts of the mesh table, vertex area, index area and tail (offsets 72, 80, 88, 96, all u64). The four areas must stay in this order. Each mesh table row is 80 bytes. Files up to 512 MiB are read.

Counting from the tail start, keep the original 24 bytes. Then store the items below one after another, with no padding.

| Relative offset | Type | Content |
| --- | --- | --- |
| +24 | 8 bytes | ASCII `MHWKEYS` plus one zero byte |
| +32 | u32 | Version 1 or 2 |
| +36 | u64 | Payload length, from +48 to the end of the file |
| +44 | u32 | CRC-32 of the payload only, same as `zlib.crc32` |
| +48 | u32 | Number of keyed mesh records, not more than the mesh table rows |
| +52 | variable | The keyed mesh records, one after another |

A normal file without the extension gives no shape keys. If a recognised extension fails its check, is cut short, has an unsupported version or has extra undeclared data, the plugin refuses the extension. Don't chain several extensions.

## Each mesh record

Read five u32 in order, `ordinal, count, keyCount, maskCount, relative`, and one f32 time value. v2 follows with one u8 normal mode. Then read all masks and all keys. The key count includes the basis key.

| Field | Rule |
| --- | --- |
| `ordinal` | Row number in the MOD3 mesh table; each row at most once |
| `count` | Above 0, equal to the u16 vertex count at +2 of that row |
| `keyCount` | 1 to 32767 |
| `maskCount` | Not more than the key count |
| `relative` | 1 = relative keys, 0 = absolute keys |
| time value | Default evaluation time for absolute keys; must be finite |

Shape keys use the **vertex order after the final export**. The stride at +14 in the row is at least 12 bytes, and each vertex starts with 12 bytes of XYZ. Sub-start at +16, byte offset inside the vertex area at +20, first index at +28 and index count at +32 are u32; base vertex at +36 is a non-negative i32. The byte offset in the vertex area of the first controlled vertex is `byte offset + (sub-start + base vertex) × stride`.

Ranges must not overlap or run into the index area. Normal meshes need valid indices: each u16 index minus the sub-start must fall in `[0, count)`. Checked NPC variant caches may have hidden rows with 0 indices; those rows are ignored after parsing.

## Masks and keys

A name is a u16 **byte count** followed by 1 to 63 bytes of UTF-8. No zero bytes; case-sensitive. Within one mesh, key names must not repeat, and mask names must not repeat. All float fields must be finite.

- Each mask writes its name, then `count` f32 weights from 0 to 1.
- Each key writes, in order: name, parent key index u32, mask index i32 (-1 if none), time frame f32, minimum f32, maximum f32, default weight f32, curve type u8, mute flag u8, offset count u32.
- Each offset is a vertex index inside the mesh, u32, and the XYZ offset from the basis position (3 f32). Vertex indices must strictly increase and be below `count`. Key 0 is the basis key; its offset count must be 0.

Relative keys add "this key's offset minus the parent key's offset" times the weight and optional mask. The weight is clamped to the min and max. Muted keys add no offset by default; drivers or manual control that are explicitly turned on can use them. Absolute keys are evaluated by strictly increasing frames, don't use relative key masks, and interpolation includes frames marked muted. Curve types 0 to 3 are linear, Cardinal, Catmull-Rom and B-spline.

## Base face sculpt and automatic expressions

From 1.0.6 automatic expressions keep the base face sculpt set by the outfit author. v1 and v2 both store relative keys' default weights. As long as the needed values were saved at export, the new game plugin is enough. If the author already baked a shape into the basis mesh, don't also give the same shape a base weight.

Each mesh takes the current model's defaults on its own. Automatic expressions first go through the original character formula, look-up correction and signal decay. For keys whose default automatic drive is full at 1 with range 0 to 1, with base `b` and same-direction signal `s`, the output is `b + (1 - b) × s`. Values come from the model every frame, and the face goes back to its original look when the expression ends.

| Same-direction signal | 0 | 0.25 | 0.5 | 1 | back to 0 |
| --- | --- | --- | --- | --- | --- |
| Base 0.3 | 0.3 | 0.475 | 0.65 | 1 | 0.3 |
| Base 0 | 0 | 0.25 | 0.5 | 1 | 0 |

- **Pupil look-up** keeps the soft limit of 0.42. For keys from 0 to 1, with base `b` between 0 and 0.42, the look-up result is `b + (0.42 - b) × s / 0.42`, where `s` has already been through the look-up curve. With base 0.3 and a 13° look-up the final value is about 0.406. With base at or above 0.42 the author's value is kept and automatic look-up adds nothing. Both-eye averages and per-eye profiles use their own signals; manual preview and linear inputs set in `control.txt` keep their original ranges.
- For clear opposite directions, the opposite signal first releases the base contribution on the same side. Left mouth corner up with base 0.3: at 50% left pull-down, the up base drops to 0.15 and the right side keeps its value. Up/down gaze, wide-open and half-closed and so on are recognised by their bound signal. Unbound keys such as face shape or body keep their defaults.
- Automatic signals keep the original unit range. A maximum above 1 doesn't stretch a full automatic expression to the slider's maximum, and a positive base already above 1 isn't pushed down by a same-direction move. A positive maximum below 1 keeps the old saturation point. A default crossing zero can move from negative toward a positive target; a purely negative range moves toward its own limit. All values stay within the model's valid range, and muted keys don't bring back the saved base weight.
- Manual values (including 0), animation tracks and combination presets follow their original control rules. After temporary control is released, the key follows the blend at that moment. Unbinding only removes the automatic driver; pause still restores the basis mesh. Absolute keys keep using their evaluation time.
- The mirror's left eye, right eye and mouth-open readings take the real weight of those keys. When both eyes share one close key, they can show the same reading. Visual changes made by several keys together are judged on the model.

## v2 moving normals

The version applies to the whole file. When static and moving meshes are mixed, every keyed record is written as v2. No padding is added; the fields below count toward the payload length and checksum.

| Position | Field written |
| --- | --- |
| After the 24-byte mesh record header, before masks | u8 normal mode. 0 = stay static, 1 = turn custom normals along the surface, 2 = use Blender's evaluated normals |
| After each key's offset list, including the basis key | u8 fixed-normal flag (0 or 1), u32 normal count |
| Each normal record | u32 vertex index in the mesh, then 3 signed i8 for the target direction in MOD3 space, 7 bytes in all |

Modes 1 and 2 both have the exporter compute directions. Unit vector components are multiplied by 127 and rounded. −128 is not allowed, and at least one component's absolute value must reach 70. Indices strictly increase and are below the vertex count; a vertex may change only its normal. The basis key, fixed-normal keys and meshes in mode 0 must have a normal count of zero. Moving meshes need a vertex stride of at least 20 bytes.

Relative keys blend the difference between target and parent direction with the same weight and mask. A missing record uses the basis direction; fixed-normal keys only affect offsets. Absolute keys keep time interpolation. After blending the normal is normalised, and the original tangent is projected onto its perpendicular plane. Only the direction components at vertex +12 to +14 and +16 to +18 are updated. The original +15 and +19 values, UVs, skinning and vertex colour are kept. Once the shape returns to neutral, the original vertex bytes are used.

The game and the mirror use the same submitted offsets, normals and tangents. The free and classic mirrors use different lighting and materials, so brightness can differ. Old v1 files keep their original normals; moving normals are not generated automatically.

## Checks before releasing an outfit

1. Check key names, vertex counts, indices and offsets with the final installed file. After splitting UVs, reordering meshes or re-triangulating, check the vertex mapping again.
2. Test the slider with one key that is not left-right symmetric first, and confirm only the target area changes. Then resume follow and check the character profile. Automatic character matching only applies to relative keys.
3. Test different detail levels of the same part, mixed outfits and hidden meshes. Tell users the set number, which mesh holds the face and the recommended profile.
