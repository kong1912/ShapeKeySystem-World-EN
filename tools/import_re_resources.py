"""Build optional *local* World animation samples from a trusted RE installation.

Python 3.10+. No Lua execution, network or live game access. The Chinese
dictionary is already compiled into the World DLL and does not use this tool.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re

BRIDGES = {
    "ifm_bridge.py": "db695f7abf9a66514c6ba72a6de577c8de7cefc1107e21775cff706e824eaa15",
    "rhylive_bridge.py": "f76d9940a41d9e01c50373383c80895da2cd8cd123c1940b99744f9f5c4e01fd",
}


def load(path, schema):
    if path.stat().st_size > 4 * 1024 * 1024:
        raise ValueError(path)
    obj = json.loads(path.read_text(encoding="utf-8-sig"))
    if obj.get("schema") != schema:
        raise ValueError(f"Unsupported schema in {path}")
    return obj


def decode(clip, catalog, signals):
    # d contains one-based column / new value pairs, not increments. The
    # columns are not necessarily the same as the original fcParam numbers.
    if clip["encoding"] != "quantized-delta":
        raise ValueError("Unsupported recording encoding")
    hashes = {p["param"]: p["hash"] for p in catalog["params"]}
    cols = {}
    for col, item in enumerate(clip["params"]):
        param = item["param"]
        if param in cols or param not in hashes or hashes[param] != item["hash"]:
            raise ValueError(f"Unknown or duplicate raw channel {param}")
        cols[param] = col
    scale = clip["raw_scale"] * signals["full"]
    if not math.isfinite(scale) or scale <= 0:
        raise ValueError("Invalid scale")
    sources = {s["name"]: cols[s["raw"]] for s in signals["signals"]
               if isinstance(s["raw"], int) and s["raw"] in cols}
    raw = []
    rows = []
    for frame in clip["frames"]:
        if "raw" in frame:
            raw = list(frame["raw"])
        if len(raw) != len(cols):
            raise ValueError("Missing full frame")
        delta = frame.get("d") or []
        if len(delta) % 2:
            raise ValueError("Truncated delta")
        for col, val in zip(delta[::2], delta[1::2]):
            if type(col) is not int or not 1 <= col <= len(raw):
                raise ValueError("Invalid column")
            raw[col - 1] = val
        if any(type(val) is not int for val in raw):
            raise ValueError("Invalid raw value")
        ms = round(1000 * frame["t"])
        if not 0 <= ms <= 3600000 or (rows and ms <= rows[-1][0]):
            raise ValueError("Invalid frame time")
        rows.append((ms, {s: raw[i] / scale for s, i in sources.items()}))
    if len(rows) < 2 or rows[0][0] != 0:
        raise ValueError("Expected recording starting at 0 ms")
    return rows


def evaluate(node, sample):
    if "s" in node:
        value = sample.get(node["s"], 0.0)
    elif "const" in node:
        value = node["const"]
    else:
        # Head pose, gaze and bone fallback are not in the raw recordings.
        for op, fn in (("sum", sum), ("max", max), ("min", min),
                       ("mul", math.prod), ("sub", lambda v: v[0] - v[1])):
            if op in node:
                value = fn([evaluate(child, sample) for child in node[op]])
                break
        else:
            return 0.0
    value *= node.get("k", 1.0)
    if "curve" in node:
        c = node["curve"]
        dz = min(0.95, max(0.0, c.get("deadzone", 0)))
        value = (max(0.0, (value - dz) / (1 - dz)) ** c.get("gamma", 1)) * c.get("gain", 1)
    if not math.isfinite(value):
        raise ValueError("Non-finite weight")
    return value


def convert(profile, rows, title):
    rig = profile["id"]
    if not re.fullmatch("[a-z0-9_]{1,24}", rig):
        raise ValueError("Invalid profile id")
    lines = [f'WSK1 "{title} · {rig}" local * 0', "group 动画 播放 1 100 160 1", "option 播放"]
    for channel in profile["channels"]:
        name = channel["name"]
        if not name or len(name.encode()) > 63 or any(ord(c) < 32 for c in name):
            raise ValueError(f"Invalid shape name in {rig}")
        values = [round(min(1, max(0, evaluate(channel, sample))), 6) for _, sample in rows]
        if not any(values):
            continue
        points = " ".join(f"{ms} {v:g}" for (ms, _), v in zip(rows, values))
        key = json.dumps(name, ensure_ascii=False)
        lines.append(f"track -1 * * {key} 0 0 {points}")
    data = ("\n".join(lines) + "\n").encode()
    if not 0 < (len(lines) - 3) * len(rows) <= 32768 or len(data) > 1024 * 1024:
        raise ValueError(f"Track limits for {rig}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Local RE ShapeKeySystem checkout")
    parser.add_argument("output", type=Path, help="New or empty staging directory")
    parser.add_argument("--bridges", action="store_true", help="Copy verified standalone Python tools, never run them")
    args = parser.parse_args()
    if args.output.exists() and any(args.output.iterdir()):
        parser.error("Use an empty output directory outside the game")
    base = args.source / "reframework/data/ShapeKeySystem/builtin"
    wilds = base / "mhwilds"
    meta = load(wilds / "recording_catalog.json", "sks.recording.catalog/1")
    signals = load(wilds / "signals.json", "sks.signals/2")
    profiles = [load(path, "sks.profile/1") for path in sorted((base / "profiles").glob("*.json"))]
    if not profiles or len({p["id"] for p in profiles}) != len(profiles):
        raise ValueError("Missing or duplicate profiles")
    outputs = {}
    for clip, title in (("Speak", "说话"), ("CampMeals", "进食")):
        rows = decode(load(wilds / "recordings" / f"{clip}.json", "fcparam.recording/2"), meta, signals)
        for prof in profiles:
            outputs[f"animations/{prof['id']}/{clip}.wsk"] = convert(prof, rows, title)
        print(clip, len(rows), "frames,", len(profiles), "profiles")
    if args.bridges:
        for name, digest in BRIDGES.items():
            data = (base / "mocap" / name).read_bytes()
            if hashlib.sha256(data).hexdigest() != digest:
                raise ValueError(f"Unreviewed bridge version: {name}")
            outputs[f"mocap/{name}"] = data
    for rel, data in outputs.items():
        dest = args.output / "builtin" / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        with dest.open("xb") as out:
            out.write(data)
    print("Staged", len(outputs), "files in", args.output.resolve())


if __name__ == "__main__":
    main()
