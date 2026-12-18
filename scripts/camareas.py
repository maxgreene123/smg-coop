#!/usr/bin/env python3
"""Camera areas (CubeCamera) and the camera each one sets, per galaxy and scenario.

    python -I scripts/camareas.py [--galaxy GALAXY] [--scenario N] [--type CAM_TYPE_...] [--count]

For each CubeCamera area a scenario loads (CameraCubeInfo tables): galaxy,
scenario, zone, area shape, position in galaxy coordinates, scale, the
camera ID (Obj_arg0), the category (Obj_arg3: -1 or 0 Normal, 1 Swim...),
switches, and the camera chunk "c:%04x" of the zone's CameraParam.bcam:
its type, angleA, angleB (radians), dist, num1. For CAM_TYPE_XZ_PARA the
camera's view direction in galaxy coordinates too (CameraParallel: the
camera sits at polarToCross(dist, angleB, angleA - 90 degrees) from the
player, turned by the zone's placement). --count: how many areas use
each camera type, over all galaxies (each area once, all layers).
"""
import argparse
import math
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stagedata  # noqa: E402
import stageobjects  # noqa: E402

BCAM_FIELDS = ["id", "camtype", "angleA", "angleB", "dist", "num1", "num2", "version", "string",
               "axis.X", "axis.Y", "axis.Z", "wpoint.X", "wpoint.Y", "wpoint.Z", "up.X", "up.Y", "up.Z"]
BCAM_NAMES = {stagedata.jmap_hash(n): n for n in BCAM_FIELDS}


def bcam(zone):
    """{chunk id: row} of a zone's CameraParam.bcam."""
    try:
        files = stagedata.rarc((stagedata.STAGEDATA / f"{zone}.arc").read_bytes())
    except FileNotFoundError:
        return {}
    data = None
    for path, content in files.items():
        if path.lower().endswith("cameraparam.bcam"):
            data = content
    if data is None:
        return {}
    chunks = {}
    for row in stagedata.bcsv(data):
        named = {}
        for key, value in row.items():
            try:
                named[BCAM_NAMES.get(int(key, 16), key)] = value
            except ValueError:
                named[key] = value
        if "id" in named:
            chunks[named["id"]] = named
    return chunks


def view_direction(chunk, rot):
    """CameraParallel's view direction (from the camera to the player) in galaxy coordinates."""
    a, b = chunk.get("angleA", 0.0), chunk.get("angleB", 0.3)
    a -= math.pi / 2
    offset = (math.cos(b) * math.sin(a), math.sin(b), math.cos(b) * math.cos(a))
    x, y, z = stagedata.rotate(offset, *rot)
    return -x, -y, -z


def offset_of(pos, r, rot):
    """The zone's offset in the galaxy: the area's galaxy position less its rotated zone position."""
    x, y, z = stagedata.rotate((r["pos_x"], r["pos_y"], r["pos_z"]), *rot)
    return pos[0] - x, pos[1] - y, pos[2] - z


def areas(galaxy, only_scenario, all_layers):
    """Yield (scenario, zone, layer, row, galaxy position, zone rotation, chunk)."""
    galaxy_rows = stageobjects.zone_rows(galaxy)
    placed = {}
    for layer, table, r in galaxy_rows:
        if table.lower() == "stageobjinfo":
            placed[r["name"]] = ((r["pos_x"], r["pos_y"], r["pos_z"]), (r["dir_x"], r["dir_y"], r["dir_z"]), layer)
    cache = {galaxy: galaxy_rows}
    cams = {}
    for number, title, masks in stageobjects.scenarios(galaxy):
        if only_scenario is not None and number != only_scenario:
            continue
        for zone, mask in masks.items():
            if zone == galaxy:
                offset, rot, zone_layer = (0.0, 0.0, 0.0), (0.0, 0.0, 0.0), "common"
            elif zone in placed:
                offset, rot, zone_layer = placed[zone]
                if not all_layers and not stageobjects.loaded(zone_layer, masks.get(galaxy, 0)):
                    continue
            else:
                continue
            if zone not in cache:
                cache[zone] = stageobjects.zone_rows(zone)
            if zone not in cams:
                cams[zone] = bcam(zone)
            for layer, table, r in cache[zone]:
                if table.lower() != "cameracubeinfo":
                    continue
                if not all_layers and not stageobjects.loaded(layer, mask):
                    continue
                x, y, z = stagedata.rotate((r["pos_x"], r["pos_y"], r["pos_z"]), *rot)
                pos = (x + offset[0], y + offset[1], z + offset[2])
                chunk = cams[zone].get("c:%04x" % (r.get("Obj_arg0", 0) & 0xFFFF))
                yield number, zone, layer, r, pos, rot, chunk


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--galaxy")
    parser.add_argument("--scenario", type=int)
    parser.add_argument("--type")
    parser.add_argument("--count", action="store_true")
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    counts = Counter()
    for galaxy in [args.galaxy] if args.galaxy else stageobjects.galaxies():
        seen = set()
        for number, zone, layer, r, pos, rot, chunk in areas(galaxy, None if args.count else args.scenario, args.count):
            camtype = chunk.get("camtype") if chunk else "(no chunk: CAM_TYPE_XZ_PARA defaults)"
            category = r.get("Obj_arg3", -1)
            if args.count:
                key = (zone, layer, r.get("l_id"), r.get("Obj_arg0"), pos)
                if key in seen:
                    continue
                seen.add(key)
                counts[(camtype, "normal" if category in (-1, 0) else f"category {category}")] += 1
                continue
            if args.type and camtype != args.type:
                continue
            line = (f"{galaxy}\t{number}\t{zone}\t{layer}\t{r['name']}\t({pos[0]:.0f}, {pos[1]:.0f}, {pos[2]:.0f})"
                    f"\tscale ({r.get('scale_x', 1):g} {r.get('scale_y', 1):g} {r.get('scale_z', 1):g})"
                    f" dir ({r.get('dir_x', 0):g} {r.get('dir_y', 0):g} {r.get('dir_z', 0):g})"
                    f"\tid {r.get('Obj_arg0')} cat {category} prio {r.get('Obj_arg2')} SW_A {r.get('SW_A')} SW_B {r.get('SW_B')}"
                    f"\t{camtype}")
            if chunk:
                line += (f" angleA {chunk.get('angleA', 0):.3f} angleB {chunk.get('angleB', 0):.3f}"
                         f" dist {chunk.get('dist', 0):.0f} num1 {chunk.get('num1', 0)}")
            if camtype.startswith("CAM_TYPE_XZ_PARA") or not chunk:
                d = view_direction(chunk or {}, rot)
                line += f" view ({d[0]:.3f} {d[1]:.3f} {d[2]:.3f})"
            if chunk and camtype in ("CAM_TYPE_TOWER", "CAM_TYPE_TOWER_POS", "CAM_TYPE_EYEPOS_FIX", "CAM_TYPE_POINT_FIX"):
                # The tower's axis point (or the fixed point) and axis, in galaxy coordinates.
                w = stagedata.rotate((chunk.get("wpoint.X", 0.0), chunk.get("wpoint.Y", 0.0), chunk.get("wpoint.Z", 0.0)), *rot)
                a = stagedata.rotate((chunk.get("axis.X", 0.0), chunk.get("axis.Y", 1.0), chunk.get("axis.Z", 0.0)), *rot)
                o = offset_of(pos, r, rot)
                line += (f" wpoint ({w[0] + o[0]:.0f} {w[1] + o[1]:.0f} {w[2] + o[2]:.0f})"
                         f" axis ({a[0]:.3f} {a[1]:.3f} {a[2]:.3f})")
            print(line)
    for (camtype, category), n in counts.most_common():
        print(f"{n}\t{camtype}\t{category}")


if __name__ == "__main__":
    main()
