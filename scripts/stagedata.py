#!/usr/bin/env python3
"""Read Super Mario Galaxy stage archives (StageData/*.arc): Yaz0, RARC,
and the BCSV (JMap) placement tables inside them.

    python -I scripts/stagedata.py GALAXY [--layer LAYER] [--find TEXT] [--files]

Lists the objects, areas, starts and zones a galaxy places, in galaxy
coordinates: a zone's objects are moved by the zone's placement in the
galaxy (StageObjInfo: position and rotation, applied as the game does,
rotation order X then Y then Z). Layers are the placement folders
(Common, LayerA, ...). --find keeps rows whose name contains TEXT, --files
lists the archive's files.
"""
import argparse
import math
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STAGEDATA = ROOT / "build" / "smg1" / "files" / "StageData"


def archive(stage):
    """StageData/STAGE.arc. The game looks names up without regard to case,
    and the disc has two that differ from their stage's (FloaterOtakingGalaxy,
    KoopaJrShipLV1Galaxy): on Linux the plain path misses them."""
    path = STAGEDATA / f"{stage}.arc"
    if path.exists():
        return path
    for other in STAGEDATA.glob("*.arc"):
        if other.stem.lower() == stage.lower():
            return other
    return path


def yaz0(data):
    """Decompress Yaz0 data (returned as is if it is not Yaz0)."""
    if data[:4] != b"Yaz0":
        return data
    size = struct.unpack(">I", data[4:8])[0]
    out = bytearray()
    src = 16
    while len(out) < size:
        code = data[src]
        src += 1
        for bit in range(8):
            if len(out) >= size:
                break
            if code & (0x80 >> bit):
                out.append(data[src])
                src += 1
            else:
                b1, b2 = data[src], data[src + 1]
                src += 2
                dist = ((b1 & 0x0F) << 8 | b2) + 1
                count = b1 >> 4
                if count == 0:
                    count = data[src] + 0x12
                    src += 1
                else:
                    count += 2
                for _ in range(count):
                    out.append(out[-dist])
    return bytes(out)


def rarc(data):
    """The files of a RARC archive: {path: bytes} (paths without the root)."""
    data = yaz0(data)
    assert data[:4] == b"RARC", "not a RARC archive"
    data_offset = struct.unpack(">I", data[0x0C:0x10])[0] + 0x20
    info = 0x20
    node_count, node_offset, entry_count, entry_offset, _, string_offset = struct.unpack(">6I", data[info:info + 24])
    node_offset += 0x20
    entry_offset += 0x20
    string_offset += 0x20

    def name_at(offset):
        end = data.index(b"\0", string_offset + offset)
        return data[string_offset + offset:end].decode("shift-jis", "replace")

    nodes = []
    for i in range(node_count):
        base = node_offset + i * 0x10
        _, name, _, count, first = struct.unpack(">4sIHHI", data[base:base + 0x10])
        nodes.append((name_at(name), count, first))

    files = {}

    def walk(index, prefix):
        _, count, first = nodes[index]
        for e in range(first, first + count):
            base = entry_offset + e * 0x14
            _, _, kind, name, offset, size = struct.unpack(">HHHHII", data[base:base + 0x10])
            name = name_at(name)
            if name in (".", ".."):
                continue
            if kind & 0x0200:  # a folder: offset is its node
                walk(offset, prefix + name + "/")
            else:
                files[prefix + name] = data[data_offset + offset:data_offset + offset + size]

    walk(0, "")
    return files


def jmap_hash(name):
    h = 0
    for c in name.encode("shift-jis"):
        if c >= 0x80:
            c -= 0x100
        h = (h * 31 + c) & 0xFFFFFFFF
    return h


KNOWN_FIELDS = [
    "name", "l_id", "pos_x", "pos_y", "pos_z", "dir_x", "dir_y", "dir_z", "scale_x", "scale_y", "scale_z",
    "Obj_arg0", "Obj_arg1", "Obj_arg2", "Obj_arg3", "Obj_arg4", "Obj_arg5", "Obj_arg6", "Obj_arg7",
    "SW_APPEAR", "SW_DEAD", "SW_A", "SW_B", "SW_SLEEP", "SW_AWAKE", "SW_PARAM", "AreaShapeNo", "Priority",
    "FollowId", "CameraSetId", "MessageId", "ShapeModelNo", "CommonPath_ID", "ClippingGroupId",
    "GroupId", "DemoGroupId", "MapParts_ID", "Obj_ID", "ViewGroupId", "CastId", "ParentID",
    "MarioNo", "Camera_id", "ChildObjId", "MoveConditionType", "RotateSpeed", "RotateAngle",
    "RotateAxis", "RotateAccelType", "RotateStopTime", "RotateType", "ShadowType", "SignMotionType",
    "PressType", "FarClip", "ParamScale",
]
FIELD_NAMES = {jmap_hash(n): n for n in KNOWN_FIELDS}


def bcsv(data):
    """A BCSV table: a list of {field name (or hash): value}."""
    entries, fields, data_offset, entry_size = struct.unpack(">4I", data[:16])
    columns = []
    for i in range(fields):
        h, mask, offset, shift, kind = struct.unpack(">IIHBB", data[16 + i * 12:28 + i * 12])
        columns.append((FIELD_NAMES.get(h, f"{h:08X}"), mask, offset, shift, kind))
    strings = data_offset + entries * entry_size
    rows = []
    for e in range(entries):
        base = data_offset + e * entry_size
        row = {}
        for name, mask, offset, shift, kind in columns:
            at = base + offset
            if kind == 0 or kind == 3:
                value = (struct.unpack(">I", data[at:at + 4])[0] & mask) >> shift
                if value & 0x80000000:
                    value -= 1 << 32
            elif kind == 2:
                value = struct.unpack(">f", data[at:at + 4])[0]
            elif kind == 4:
                value = (struct.unpack(">H", data[at:at + 2])[0] & mask) >> shift
                if value & 0x8000:
                    value -= 1 << 16
            elif kind == 5:
                value = (data[at] & mask) >> shift
                if value & 0x80:
                    value -= 1 << 8
            elif kind == 6:
                start = strings + struct.unpack(">I", data[at:at + 4])[0]
                value = data[start:data.index(b"\0", start)].decode("shift-jis", "replace")
            elif kind == 1:
                value = data[at:at + 32].split(b"\0")[0].decode("shift-jis", "replace")
            else:
                value = None
            row[name] = value
        rows.append(row)
    return rows


def rotate(v, rx, ry, rz):
    """Rotate v by Euler angles in degrees (X, then Y, then Z, as
    MR::makeMtxTR)."""
    x, y, z = v
    a, b, c = (math.radians(t) for t in (rx, ry, rz))
    y, z = y * math.cos(a) - z * math.sin(a), y * math.sin(a) + z * math.cos(a)
    x, z = x * math.cos(b) + z * math.sin(b), -x * math.sin(b) + z * math.cos(b)
    x, y = x * math.cos(c) - y * math.sin(c), x * math.sin(c) + y * math.cos(c)
    return x, y, z


def placements(stage):
    """{(layer, table): rows} of a stage archive's jmap/Placement (and
    Start, MapParts, ChildObj...) tables."""
    files = rarc(archive(stage).read_bytes())
    tables = {}
    for path, data in files.items():
        parts = path.split("/")
        if "jmp" not in [p.lower() for p in parts] or len(parts) < 2:
            continue
        lower = [p.lower() for p in parts]
        i = lower.index("jmp")
        rest = parts[i + 1:]
        if len(rest) == 3:
            group, layer, table = rest
        elif len(rest) == 2:
            group, layer, table = rest[0], "", rest[1]
        else:
            continue
        try:
            tables[(group, layer, table)] = bcsv(data)
        except Exception:
            pass
    return files, tables


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("galaxy")
    parser.add_argument("--layer")
    parser.add_argument("--find")
    parser.add_argument("--files", action="store_true")
    args = parser.parse_args()

    files, tables = placements(args.galaxy)
    if args.files:
        for path in files:
            print(path)
        return
    # The galaxy's zones: (name, position, rotation); the galaxy itself at 0.
    zones = [(args.galaxy, (0.0, 0.0, 0.0), (0.0, 0.0, 0.0), "")]
    for (group, layer, table), rows in tables.items():
        if table.lower() == "stageobjinfo":
            for r in rows:
                zones.append((r["name"], (r["pos_x"], r["pos_y"], r["pos_z"]), (r["dir_x"], r["dir_y"], r["dir_z"]), layer))
    for zone, offset, rot, zone_layer in zones:
        if zone != args.galaxy:
            try:
                _, ztables = placements(zone)
            except FileNotFoundError:
                continue
            print(f"# zone {zone} at {tuple(round(v) for v in offset)} rot {rot} ({zone_layer})")
        else:
            ztables = tables
        for (group, layer, table), rows in sorted(ztables.items()):
            if args.layer and layer.lower() != args.layer.lower():
                continue
            for r in rows:
                if "pos_x" not in r or "name" not in r:
                    continue
                if args.find and args.find.lower() not in str(r["name"]).lower() and args.find.lower() not in table.lower():
                    continue
                x, y, z = rotate((r["pos_x"], r["pos_y"], r["pos_z"]), *rot)
                x, y, z = x + offset[0], y + offset[1], z + offset[2]
                extra = {k: v for k, v in r.items() if k.startswith(("Obj_arg", "SW_", "scale", "AreaShape", "MarioNo")) and v not in (-1, 1.0, 0)}
                print(f"{zone}\t{layer}\t{table}\t{r['name']}\t({x:.0f}, {y:.0f}, {z:.0f})\t{extra}")


if __name__ == "__main__":
    main()
