#!/usr/bin/env python3
"""Where a map object's collision has a wall, floor or sound code.

    python -I scripts/collision.py MODEL --wall Fur [--at X Y Z] [--limit N]
    python -I scripts/collision.py MODEL              # the codes it has, counted
    python -I scripts/collision.py --find --wall Fur  # every model that has it

Reads the KCL (triangles) and PA (their attributes, a BCSV) in
ObjectData/MODEL.arc. --at: the object's place in the galaxy (its rotation
is not applied). Lists triangles: a corner, the normal, the codes. Honey
walls a Bee can walk on have the wall code Fur.
"""
import argparse
import struct
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stagedata  # noqa: E402

OBJECTDATA = stagedata.ROOT / "build" / "smg1" / "files" / "ObjectData"
WALLS = ["Normal", "NotWallJump", "NotWallSlip", "NotGrab", "GhostThroughCode", "NotSideStep", "Rebound", "Fur", "NoAction"]


def codes(rows):
    keys = {"%08X" % stagedata.jmap_hash(n): n for n in ("Wall_code", "Floor_code", "Sound_code", "Camera_through", "camera_id")}
    return [{keys.get(k, k): v for k, v in r.items()} for r in rows]


def triangles(kcl):
    """[(corner, normal, attribute)] of a KCL."""
    pos_at, nrm_at, prism_at, block_at = struct.unpack(">4I", kcl[:16])
    vec = lambda base, i: struct.unpack(">3f", kcl[base + 12 * i:base + 12 * i + 12])
    out = []
    for at in range(prism_at + 16, block_at - 15, 16):
        _, p, n, _, _, _, attr = struct.unpack(">f6H", kcl[at:at + 16])
        out.append((vec(pos_at, p), vec(nrm_at, n), attr))
    return out


def model(name):
    """[(file, triangles, attribute rows)] of an ObjectData archive."""
    files = stagedata.rarc((OBJECTDATA / f"{name}.arc").read_bytes())
    lower = {k.lower(): v for k, v in files.items()}
    return [(k, triangles(v), codes(stagedata.bcsv(lower[k[:-4] + ".pa"])))
            for k, v in lower.items() if k.endswith(".kcl") and k[:-4] + ".pa" in lower]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("model", nargs="?")
    parser.add_argument("--find", action="store_true")
    parser.add_argument("--wall", choices=WALLS)
    parser.add_argument("--floor", type=int)
    parser.add_argument("--at", nargs=3, type=float, default=[0.0, 0.0, 0.0])
    parser.add_argument("--limit", type=int, default=30)
    args = parser.parse_args()

    def wanted(row):
        return (args.wall is None or row.get("Wall_code") == WALLS.index(args.wall)) and \
               (args.floor is None or row.get("Floor_code") == args.floor)

    if args.find:
        for arc in sorted(OBJECTDATA.glob("*.arc")):
            files = {k.lower(): v for k, v in stagedata.rarc(arc.read_bytes()).items()}
            for name, data in files.items():
                if name.endswith(".pa"):
                    rows = codes(stagedata.bcsv(data))
                    hits = sum(map(wanted, rows))
                    if hits:
                        print(f"{arc.stem}\t{name}\t{hits} of {len(rows)}")
        return
    if args.model is None:
        parser.error("give a model, or --find")
    for name, tris, rows in model(args.model):
        if args.wall is None and args.floor is None:
            print(name, len(tris), "triangles")
            for (wall, floor), n in Counter((r.get("Wall_code"), r.get("Floor_code")) for r in rows).most_common():
                print(f"  wall {WALLS[wall] if wall is not None and wall < len(WALLS) else wall} floor {floor}: {n}")
            continue
        shown = 0
        for corner, normal, attr in tris:
            if attr < len(rows) and wanted(rows[attr]) and shown < args.limit:
                shown += 1
                place = tuple(round(c + a) for c, a in zip(corner, args.at))
                print(name, place, "normal", tuple(round(n, 2) for n in normal), "wall", rows[attr].get("Wall_code"),
                      "floor", rows[attr].get("Floor_code"))


if __name__ == "__main__":
    main()
