#!/usr/bin/env python3
"""Count the game's object placements over every stage archive, to rank
which enemies and objects matter most for co-op.

    python -I scripts/stagesurvey.py [--find TEXT] [--top N] [--reads] [--galaxies]

Reads every StageData/*.arc (Yaz0 + RARC + BCSV placement tables, with
scripts/stagedata.py's reader) and counts each object name in the
placement tables (ObjInfo, MapPartsInfo, ChildObjInfo). Each zone is
counted once per galaxy that places it (StageObjInfo). Names map to the
game's classes through Petari's NameObjFactory table.

--reads adds, per class, the calls in Petari's source (src/Game/*/CLASS*.cpp)
that read player 1's position or facing directly (MR::getPlayerPos,
MR::getPlayerCenterPos, MR::getPlayerFrontVec, ...; the actor movement
helpers src/targeting.cpp already aims are left out), "-" when Petari has
no source for the class. --galaxies lists the galaxies of each name.
"""
import argparse
import collections
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stagedata  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
GAME_SRC = ROOT / "Petari" / "src" / "Game"
FACTORY = GAME_SRC / "NameObj" / "NameObjFactory.cpp"
OBJECT_TABLES = ("objinfo", "mappartsinfo", "childobjinfo")

# Direct reads of player 1's place or facing (what targeting.cpp leaves).
READS = re.compile(
    r"MR::getPlayer(Pos|CenterPos|HeadPos|UpVec|FrontVec|SideVec|Velocity|LastMove|Rotate|GroundPos|Gravity)\b|"
    r"MR::calcDistanceToPlayer\(\s*\*|MR::calcDistanceToPlayer\(\s*m|MarioAccess::getPlayerActor|"
    r"MR::(isNearPlayer\(\s*[a-z]|isNearPlayerPose|isNearPlayerHorizontal|isClockwiseToPlayer|isPlayerLeftSide|"
    r"isLeftSideFromPlayer|isPlayerExist(Side|Up|Down)|addVelocityClockwiseToPlayer|setVelocityJumpAwayFromPlayer|"
    r"turnDirection(To|From)PlayerDegreeHorizon|turnDirectionFromPlayerDegree|flyAndTurnAlongRailSearchingPlayer|"
    r"escapeFromPlayer)\b")


def factory():
    """{placement name: class name (or creator function)}."""
    text = FACTORY.read_text(encoding="utf-8", errors="replace")
    names = {}
    for m in re.finditer(r'\{\s*"(\w+)",\s*(?:createNameObj<\s*(\w+)\s*>|([\w:]+))\s*,', text):
        names.setdefault(m.group(1), m.group(2) or m.group(3))  # the creation table comes first
    return names


def class_reads(cls):
    """Direct position reads in the class's source files, or None."""
    if not cls or "::" in cls:
        return None
    files = [p for p in GAME_SRC.rglob(f"{cls}.cpp")]
    if not files:  # a class defined in another class's file
        files = [p for p in GAME_SRC.rglob("*.cpp")
                 if re.search(r"(^|[^A-Za-z0-9_])" + cls + "::" + cls + r"[(]", p.read_text(encoding="utf-8", errors="replace"))]
    if not files:
        return None
    return sum(len(READS.findall(p.read_text(encoding="utf-8", errors="replace"))) for p in files)


def galaxies():
    """{galaxy: [zone names]}: galaxies are StageData folders with a
    scenario archive; their StageObjInfo lists the zones."""
    out = {}
    for folder in sorted(p for p in stagedata.STAGEDATA.iterdir() if p.is_dir()):
        if not (folder / f"{folder.name}Scenario.arc").exists() or not (stagedata.STAGEDATA / f"{folder.name}.arc").exists():
            continue
        _, tables = stagedata.placements(folder.name)
        zones = set()
        for (_, _, table), rows in tables.items():
            if table.lower() == "stageobjinfo":
                zones.update(r["name"] for r in rows)
        out[folder.name] = sorted(zones)
    return out


def stage_counts(stage):
    """Counter of object names placed by one stage archive (all layers)."""
    counts = collections.Counter()
    _, tables = stagedata.placements(stage)
    for (_, _, table), rows in tables.items():
        if table.lower() in OBJECT_TABLES:
            counts.update(r["name"] for r in rows if "name" in r)
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--find", help="only names or classes containing TEXT")
    parser.add_argument("--top", type=int, default=0, help="only the N most placed")
    parser.add_argument("--reads", action="store_true", help="add direct player-position reads per class")
    parser.add_argument("--galaxies", action="store_true", help="list each name's galaxies")
    args = parser.parse_args()

    names = factory()
    per_stage = {}
    total = collections.Counter()
    where = collections.defaultdict(set)
    for galaxy, zones in galaxies().items():
        for stage in [galaxy] + zones:
            if stage not in per_stage:
                try:
                    per_stage[stage] = stage_counts(stage)
                except FileNotFoundError:
                    per_stage[stage] = collections.Counter()
            for name, n in per_stage[stage].items():
                total[name] += n
                where[name].add(galaxy)

    rows = sorted(total.items(), key=lambda kv: (-kv[1], kv[0]))
    if args.find:
        f = args.find.lower()
        rows = [(n, c) for n, c in rows if f in n.lower() or f in str(names.get(n, "")).lower()]
    if args.top:
        rows = rows[:args.top]
    print("placements\tgalaxies\tname\tclass" + ("\treads" if args.reads else "") + ("\tin" if args.galaxies else ""))
    for name, count in rows:
        cls = names.get(name, "?")
        line = f"{count}\t{len(where[name])}\t{name}\t{cls}"
        if args.reads:
            reads = class_reads(cls)
            line += "\t" + ("-" if reads is None else str(reads))
        if args.galaxies:
            line += "\t" + ",".join(sorted(where[name]))
        print(line)


if __name__ == "__main__":
    main()
