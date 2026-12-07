"""Check every Kamek hook in src/ against the untouched USA main.dol.

    python -I scripts/check_hooks.py [--all]

For each hook: the original word at the address (build/main.orig.dol), the
original instruction decoded as far as needed, and a verdict:
  kmCall        original must be "bl" (flagged otherwise: look at the site;
                "bctrl" and a few "li"/"lwz" sites are known and safe, see
                docs/research/wii.md)
  kmBranch      address must be the start of a function (symbols.txt)
  kmWritePointer original word must point at the start of a function (vtable slot)
  kmWrite32     printed for a look
"""
import bisect
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
dol = (ROOT / "build" / "main.orig.dol").read_bytes()
offs = struct.unpack(">18I", dol[0:0x48])
addrs = struct.unpack(">18I", dol[0x48:0x90])
sizes = struct.unpack(">18I", dol[0x90:0xD8])


def word(a):
    for o, s, z in zip(offs, addrs, sizes):
        if s <= a < s + z:
            return struct.unpack(">I", dol[o + a - s:o + a - s + 4])[0]
    return None


syms = {}
starts = []
for line in (ROOT / "Petari" / "config" / "RMGE01" / "symbols.txt").read_text(encoding="utf-8").splitlines():
    m = re.match(r"^(\S+) = (\S+):0x([0-9A-Fa-f]+);.*?size:0x([0-9A-Fa-f]+)", line)
    if m:
        a = int(m.group(3), 16)
        if m.group(2).startswith(".text") or m.group(2).startswith(".init"):
            syms.setdefault(a, m.group(1))
starts = sorted(syms)


def func_of(a):
    i = bisect.bisect_right(starts, a) - 1
    return f"{syms[starts[i]]}+{a - starts[i]:#x}" if i >= 0 else "?"


def describe(a, w):
    """The original instruction at a, as far as the check needs it."""
    if w >> 26 == 18:  # b, bl
        li = w & 0x03FFFFFC
        if li & 0x02000000:
            li -= 0x04000000
        target = li if w & 2 else a + li
        return f"{'bl' if w & 1 else 'b'} {target:#x} <{func_of(target)}>"
    if w == 0x4E800421:
        return "bctrl"
    if w == 0x4E800021:
        return "blrl"
    return f".long {w:#010x}"


hook = re.compile(r"^\s*(kmBranch|kmCall|kmWritePointer|kmWrite32)\((0x[0-9A-Fa-f]+),\s*([^)]*)\)")
include_debug = "--all" in sys.argv
bad = 0
n = 0
src_dir = Path(next((a for a in sys.argv[1:] if not a.startswith("--")), str(ROOT / "src")))
sources = sorted(src_dir.glob("*.cpp"))
if include_debug:
    sources += sorted((src_dir / "debug").glob("*.cpp"))
for src in sources:
    for lineno, text in enumerate(src.read_text(encoding="utf-8").splitlines(), 1):
        m = hook.match(text)
        if not m:
            continue
        kind, a, target = m.group(1), int(m.group(2), 16), m.group(3).strip()
        w = word(a)
        d = describe(a, w) if w is not None else "?"
        verdict = "ok"
        if w is None:
            verdict = "NOT IN DOL"
        elif kind == "kmCall":
            if not d.startswith("bl "):
                verdict = "NOT A bl"
        elif kind == "kmBranch":
            if a not in syms:
                verdict = "not a function start (" + func_of(a) + ")"
        elif kind == "kmWritePointer":
            if w not in syms:
                verdict = f"slot holds {w:#x}, not a function start"
            else:
                d = f".long {w:#x} -> {syms[w]}"
        n += 1
        if verdict != "ok":
            bad += 1
        where = func_of(a) if kind != "kmWritePointer" else ""
        print(f"{src.name}:{lineno} {kind} {a:#x} [{w:#010x}] {d} | {where} | {verdict}")
print(f"{n} hooks, {bad} flagged", file=sys.stderr)
