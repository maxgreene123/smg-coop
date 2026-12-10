#!/usr/bin/env python3
"""Name the code at addresses from a crash screen or a log.

    python -I scripts/where.py [--map MOD.MAP] ADDRESS...

For each address (hex, with or without 0x): the function it lies in and the
offset into it. Addresses from 0x806C0000 up are the mod's: they come from
the map Kamek writes with every build (default build/mod.map: the last
build in the main folder; a --check build writes DIR/mod.map). The mod's
addresses differ from build to build and with every -D option, so use the
map of the very build that crashed (for a Wii image: build it again from
the same commit with the same options). The game's own addresses come from
Petari's symbol list and never change.

The crash screen (src/crash.cpp) gives SRR0 (where it stopped), LR (who
called), and a stack trace: a column of "LR Save" values, callers from the
inside out. Pass them all.
"""
import argparse
import bisect
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MOD_START = 0x806C0000


def mod_symbols(path):
    out = []
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.match(r"\s*([0-9A-Fa-f]{8}) ([0-9A-Fa-f]{6}) (\S+)", line)
        if m and int(m.group(2), 16):
            out.append((int(m.group(1), 16), int(m.group(2), 16), m.group(3)))
    return sorted(out)


def game_symbols():
    out = []
    path = ROOT / "Petari" / "config" / "RMGE01" / "symbols.txt"
    for line in path.read_text(encoding="utf-8").splitlines():
        m = re.match(r"^(\S+) = (\S+):0x([0-9A-Fa-f]+);.*?size:0x([0-9A-Fa-f]+)", line)
        if m and (m.group(2).startswith(".text") or m.group(2).startswith(".init")):
            out.append((int(m.group(3), 16), int(m.group(4), 16), m.group(1)))
    return sorted(out)


def find(symbols, address):
    i = bisect.bisect_right(symbols, (address, 0xFFFFFFFF, "")) - 1
    if i >= 0 and symbols[i][0] <= address < symbols[i][0] + symbols[i][1]:
        return f"{symbols[i][2]} + 0x{address - symbols[i][0]:X}"
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--map", default=str(ROOT / "build" / "mod.map"))
    parser.add_argument("addresses", nargs="+")
    args = parser.parse_args()
    mod = mod_symbols(Path(args.map))
    game = game_symbols()
    for text in args.addresses:
        address = int(text.rstrip("Hh"), 16)
        if address >= MOD_START:
            where = find(mod, address)
            print(f"{address:08X}  mod   {where or '(not in the map: another build?)'}")
        else:
            print(f"{address:08X}  game  {find(game, address) or '(no function there)'}")


if __name__ == "__main__":
    sys.exit(main())
