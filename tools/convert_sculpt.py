"""Convert a user-provided sks.sculpt/1 JSON into an opt-in World preset."""
from pathlib import Path
import argparse
import json
import math


def name(value, limit=64):
    if not isinstance(value, str) or not 0 < len(value.encode()) < limit or any(ord(x) < 32 for x in value):
        raise ValueError(f"invalid or overlong name {value!r}")
    return json.dumps(value, ensure_ascii=False)


def convert(data, model, role="local", parts=None):
    if data.get("schema", "sks.sculpt/1") != "sks.sculpt/1":
        raise ValueError("expected sks.sculpt/1")
    if role not in ("local", "npc", "peer", "cinema", "all"):
        raise ValueError("choose a role")
    parts = parts or {}
    path = name(model.replace("\\", "/"), 256)
    rows = [f'WSK1 {name(data.get("name") or "导入造型")} {role} {path} 0']
    used = set()
    channels = 0

    def values(block, part=-1):
        nonlocal channels
        if not isinstance(block, dict):
            raise ValueError("expected a key/value dictionary")
        for key, val in block.items():
            if type(val) not in (float, int) or not math.isfinite(val) or abs(val) > 1e8:
                raise ValueError(f"invalid weight for {key}")
            if key.startswith("#") or key == "@time":
                raise ValueError(f"map hashed or reserved key {key} to the exact MOD3 name first")
            rows.append(f"key {part} * * {name(key)} {val:.9g}")
            channels += 1

    options = 0
    for group in data.get("key_groups", []):
        label = name(group["name"])
        if label in used:
            raise ValueError("duplicate group")
        used.add(label)
        opts = group["options"]
        i = group.get("value", 0)
        if type(i) is not int or i < 0 or i > len(opts) or not opts:
            raise ValueError("invalid option index")
        default = name(opts[i-1]["name"]) if i else "-"
        rows.append(f"group {label} {default} 1 180 180 1")
        names = set()
        for opt in opts:
            title = name(opt["name"])
            if title in names or opt["name"] == "-" or not opt.get("values"):
                raise ValueError("empty or duplicate option")
            names.add(title)
            rows.append(f"option {title}")
            options += 1
            values(opt["values"])
    # Lowest priority group restores the sculpt's own values under held options.
    if data.get("values") or data.get("overrides"):
        if name("RE 基础值") in used:
            raise ValueError("rename reserved group RE 基础值")
        rows += ['group "RE 基础值" On 1 0 0 0', 'option On']
        options += 1
        used.add(name("RE 基础值"))
        values(data.get("values", {}))
        for part, block in data.get("overrides", {}).items():
            if part not in parts or parts[part] not in range(5):
                raise ValueError(f"part {part!r} needs an explicit --part {part}=0..4")
            values(block, parts[part])
    result = "\n".join(rows) + "\n"
    if len(used) > 64 or options > 256 or channels > 4096 or not channels or len(result.encode()) > 1048576:
        raise ValueError("empty or oversized preset")
    return result


def unique(items):
    result = dict(items)
    if len(result) != len(items):
        raise ValueError("duplicate key in source JSON")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--model", required=True, help="World model path, * for manual use on any outfit")
    parser.add_argument("--role", default="local")
    parser.add_argument("--part", action="append", default=[], help="RE name=World slot (0..4)")
    args = parser.parse_args()
    mappings = {key: int(slot) for key, slot in (s.rsplit("=", 1) for s in args.part)}
    data = json.loads(args.source.read_text("utf-8-sig"), object_pairs_hook=unique)
    result = convert(data, args.model, args.role, mappings)
    with args.output.open("x", encoding="utf-8", newline="\n") as out:
        out.write(result)
    print(args.output.resolve())
