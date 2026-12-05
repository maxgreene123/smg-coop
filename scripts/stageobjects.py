#!/usr/bin/env python3
"""Find where objects appear in the game's galaxies, per scenario.

    python -I scripts/stageobjects.py NAME [NAME...] [--galaxy GALAXY] [--scenario N] [--all-layers]

Lists every placement of the objects named (exact object names, e.g.
FireBar FlameGun LavaGeyser) in each galaxy's scenarios: galaxy, scenario,
zone, layer, object name, position in galaxy coordinates (zone placement
applied) and the object's arguments. A scenario loads, for the galaxy and
each zone, the Common layer plus the layers its ScenarioData row names
(a bit mask per zone: bit 0 = LayerA, bit 1 = LayerB...); a zone placed in
a layer of the galaxy is only there when that layer is loaded. Without
--all-layers only what a scenario loads is listed.

The archives (Yaz0 + RARC, BCSV "JMap" tables) are read with
scripts/stagedata.py's readers.
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stagedata  # noqa: E402

SCENARIO_FIELDS = ["ScenarioNo", "ScenarioName", "PowerStarId", "AppearPowerStarObj", "Comet",
                   "LuigiModeTimer", "IsHidden", "ErrorCheck", "CometLimitTimer", "PowerStarType"]


def layer_bit(layer):
    """The scenario mask bit of a layer folder name (common: always)."""
    layer = layer.lower()
    if layer.startswith("layer") and len(layer) == 6:
        return 1 << (ord(layer[5]) - ord("a"))
    return 0


def loaded(layer, mask):
    bit = layer_bit(layer)
    return bit == 0 or bool(mask & bit)


def scenarios(galaxy):
    """[(scenario number, name, {zone: layer mask})] of a galaxy."""
    path = stagedata.STAGEDATA / galaxy / f"{galaxy}Scenario.arc"
    files = stagedata.rarc(path.read_bytes())
    zones = [list(r.values())[0] for r in stagedata.bcsv(files["zonelist.bcsv"])]
    names = {stagedata.jmap_hash(n): n for n in SCENARIO_FIELDS + zones}
    result = []
    for row in stagedata.bcsv(files["scenariodata.bcsv"]):
        named = {}
        for key, value in row.items():
            # stagedata names known fields; others are hex hashes.
            if key in SCENARIO_FIELDS or key in zones:
                named[key] = value
            else:
                try:
                    named[names.get(int(key, 16), key)] = value
                except ValueError:
                    named[key] = value
        masks = {z: named.get(z, 0) for z in zones}
        result.append((named.get("ScenarioNo"), named.get("ScenarioName", ""), masks))
    return result


def zone_rows(stage):
    """[(layer, table, row)] of a stage archive's placement tables."""
    try:
        _, tables = stagedata.placements(stage)
    except FileNotFoundError:
        return []
    rows = []
    for (group, layer, table), entries in tables.items():
        for r in entries:
            rows.append((layer, table, r))
    return rows


def galaxies():
    return sorted(p.name for p in stagedata.STAGEDATA.iterdir()
                  if p.is_dir() and (p / f"{p.name}Scenario.arc").exists())


def dump(galaxy, wanted, only_scenario, all_layers):
    galaxy_rows = zone_rows(galaxy)
    # Zones placed by the galaxy: name -> (offset, rotation, galaxy layer).
    placed = {}
    for layer, table, r in galaxy_rows:
        if table.lower() == "stageobjinfo":
            placed[r["name"]] = ((r["pos_x"], r["pos_y"], r["pos_z"]), (r["dir_x"], r["dir_y"], r["dir_z"]), layer)
    cache = {galaxy: galaxy_rows}
    for number, title, masks in scenarios(galaxy):
        if only_scenario is not None and number != only_scenario:
            continue
        for zone, mask in masks.items():
            if zone == galaxy:
                offset, rot, zone_layer = (0.0, 0.0, 0.0), (0.0, 0.0, 0.0), "common"
            elif zone in placed:
                offset, rot, zone_layer = placed[zone]
                if not all_layers and not loaded(zone_layer, masks.get(galaxy, 0)):
                    continue
            else:
                continue
            if zone not in cache:
                cache[zone] = zone_rows(zone)
            for layer, table, r in cache[zone]:
                if "pos_x" not in r or r.get("name") not in wanted:
                    continue
                if not all_layers and not loaded(layer, mask):
                    continue
                x, y, z = stagedata.rotate((r["pos_x"], r["pos_y"], r["pos_z"]), *rot)
                x, y, z = x + offset[0], y + offset[1], z + offset[2]
                args = {k: v for k, v in r.items()
                        if k.startswith(("Obj_arg", "SW_", "scale", "dir_")) and v not in (-1, 1.0, 0, 0.0)}
                print(f"{galaxy}\t{number}\t{zone}\t{layer}\t{r['name']}\t({x:.0f}, {y:.0f}, {z:.0f})"
                      f"\tlocal ({r['pos_x']:.0f}, {r['pos_y']:.0f}, {r['pos_z']:.0f})\t{args}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("names", nargs="+")
    parser.add_argument("--galaxy")
    parser.add_argument("--scenario", type=int)
    parser.add_argument("--all-layers", action="store_true")
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    for galaxy in [args.galaxy] if args.galaxy else galaxies():
        dump(galaxy, set(args.names), args.scenario, args.all_layers)


if __name__ == "__main__":
    main()
