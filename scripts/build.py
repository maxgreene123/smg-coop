#!/usr/bin/env python3
"""Build the Super Mario Galaxy (USA, RMGE01) multiplayer mod.

    python scripts/build.py [wbfs | wbfs-shared] [-D NAME[=VALUE]]...
    python scripts/build.py --check DIR [--src FILE]... [-D NAME[=VALUE]]...

Compiles src/*.cpp and src/debug/*.cpp with the CodeWarrior compiler Nintendo used for the game
(downloaded by Petari's build) against Petari's headers, then links the
objects into the game's main.dol with Kamek, using Petari's symbol map for
the game's functions. Outputs:
    build/main.dol       patched main.dol
    build/smg1/sys/main.dol   = build/main.dol, for Dolphin test boots
With "wbfs": out/wbfs-own-save/<name> [RM1EMP]/RM1EMP.wbfs for USB Loader GX
(a save of its own). With "wbfs-shared": out/wbfs/<name> [RMGEMP]/RMGEMP.wbfs
(the original game's save).
-D defines a preprocessor macro (debug options, see src/debug/debug.cpp).
--check DIR compiles and links into DIR only (objects and main.dol there;
the extracted game is left alone), with --src adding sources (work in progress) to
src/*.cpp: a way to check code without touching a game being played.

Needs: Petari cloned and built once (python configure.py --version RMGE01;
ninja) in Petari/, the game's DATA partition extracted to build/smg1 and an
untouched copy of its sys/main.dol at build/main.orig.dol.
Runs on Windows and on Linux (docs/linux.md).
"""
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PETARI = ROOT / "Petari"
BUILD = ROOT / "build"
OBJ = BUILD / "obj"



def layout(name):
    """A memory layout address from include/mp.hpp: the mod's code sits
    where the game's heap used to start; boot.cpp moves the heap up past the
    mod's state."""
    m = re.search(rf"^#define {name} (0x[0-9A-Fa-f]+)", (ROOT / "include" / "mp.hpp").read_text(), re.M)
    return int(m.group(1), 16)


CODE_ADDR = layout("MP_CODE_ADDR")
# Where the code must end: release builds keep to 80 KB; debug builds (-D
# MP_DEBUG, Dolphin test runs) have room for a scripted test on top. Set in
# main().
STATE_ADDR = layout("MP_RELEASE_STATE_ADDR")

GAME_NAME = "Super Mario Galaxy Multiplayer"
# Target: (disc ID, folder under out/). The first four characters of the
# disc ID are the title ID, and the Wii keeps saves by title ID.
#   wbfs         RM1E: a title of its own, so a save of its own. No Wii
#                game has that code (wit's titles.txt).
#   wbfs-shared  RMGE: the original game's title, so the original game's
#                save. The image as it was until 2026-12-18, kept until
#                the first one has booted on a real Wii.
IMAGES = {"wbfs": ("RM1EMP", "wbfs-own-save"), "wbfs-shared": ("RMGEMP", "wbfs")}

# Windows and Linux (docs/linux.md). CodeWarrior and sjiswrap are Windows
# programs everywhere: on Linux they run under wibo, which Petari's own
# build downloads next to them. The other tools have native builds.
WINDOWS = sys.platform == "win32"
EXE = ".exe" if WINDOWS else ""
WRAPPER = [] if WINDOWS else [PETARI / "build" / "tools" / "wibo"]
COMPILER = PETARI / "build" / "compilers" / "GC" / "3.0a3" / "mwcceppc.exe"
SJISWRAP = PETARI / "build" / "tools" / "sjiswrap.exe"
OBJDUMP = PETARI / "build" / "binutils" / f"powerpc-eabi-objdump{EXE}"
KAMEK = ROOT / "tools" / "kamek" / f"Kamek{EXE}"
WIT = next((ROOT / "tools" / "wit").glob(f"*/bin/wit{EXE}"), None) or shutil.which("wit")


def tool_path(path):
    """A path as CodeWarrior gets it. Under wibo: relative to the project
    folder (the commands run there), as in Petari's own build."""
    return str(path) if WINDOWS else os.path.relpath(path, ROOT)

# The game code's flags from Petari's configure.py (GC/3.0a3), except:
# no small-data sections (Kamek links absolute addresses), read-only
# string literals (the mod's code blob holds no mutable data, see mp.hpp).
CFLAGS = [
    "-nodefaults", "-proc", "gekko", "-align", "powerpc", "-enum", "int",
    "-fp", "hardware", "-Cpp_exceptions", "off", "-RTTI", "off",
    "-O4,s", "-inline", "auto", "-use_lmw_stmw", "on", "-pragma", "cats off",
    "-pragma", "warn_notinlined off", "-nosyspath", "-str", "reuse",
    "-rostr", "-enc", "SJIS", "-sdata", "0", "-sdata2", "0",
    "-d", "VERSION=1", "-d", "RMGJ01=0", "-d", "RMGE01=1", "-d", "RMGP01=2",
    "-d", "RMGK01=3", "-d", "SHIELD=4",
    "-i", tool_path(ROOT / "include"),
    "-i", tool_path(PETARI / "include"),
    "-i", tool_path(PETARI / "src"),
] + [arg for lib in ("JSystem", "MSL_C++", "MSL_C", "RVLFaceLib", "RVL_SDK", "Runtime", "nw4r")
     for arg in ("-i", tool_path(PETARI / "libs" / lib / "include"))] + [
    "-i", tool_path(PETARI / "build" / "RMGE01" / "include"),
]


def run(cmd):
    result = subprocess.run([str(c) for c in cmd], cwd=ROOT)
    if result.returncode:
        sys.exit(f"failed ({result.returncode}): {' '.join(str(c) for c in cmd[:2])} ...")


def externals():
    """Petari's symbol map in Kamek's format (name=0xADDRESS)."""
    src = PETARI / "config" / "RMGE01" / "symbols.txt"
    out = BUILD / "externals.txt"
    if out.exists() and out.stat().st_mtime > src.stat().st_mtime:
        return out
    pattern = re.compile(r"^(\S+) = \S+:0x([0-9A-Fa-f]+);.*?(scope:(\w+))?")
    names = {}
    for line in src.read_text(encoding="utf-8").splitlines():
        m = pattern.match(line)
        # File-local symbols can share names; the mod only links to globals.
        if m and "scope:local" not in line and m.group(1) not in names:
            names[m.group(1)] = m.group(2)
    out.write_text("".join(f"{n}=0x{a}\n" for n, a in names.items()), encoding="utf-8")
    return out


def compile_one(source, obj, defines):
    flags = CFLAGS + [arg for d in defines for arg in ("-d", d)]
    cmd = [str(c) for c in (*WRAPPER, SJISWRAP, COMPILER, *flags, "-c", tool_path(source), "-o", tool_path(obj))]
    result = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, errors="replace")
    # CodeWarrior prints one block per message, naming the file ("In:")
    # only when it changes. Petari's headers warn a lot (e.g. unions with
    # class members); show only errors and the mod's own warnings.
    in_petari = False
    for block in (result.stdout + result.stderr).split("### mwcceppc.exe Compiler:"):
        if "In:" in block or "File:" in block:
            in_petari = "Petari" in block
        # "<string not found>": CodeWarrior's text for its warning about asm
        # functions that set up a stack frame (the trampolines do, on purpose).
        noise = (in_petari or "unions cannot have nontrivial class members" in block or
                 "<string not found>" in block)
        if block.strip() and ("Error" in block or not noise):
            print("### " + block.strip())
    if result.returncode:
        sys.exit(f"failed to compile {source.name}")


# Symbols CodeWarrior puts in .data that never change: the vtables of
# Petari's header-defined classes (MR::Functor...) and what the compiler
# makes itself ("@..." names: wide string literals, switch jump tables).
CONSTANT_DATA = ("__vt__", "@")


def check_sections(obj):
    """The mod's code blob holds only code and constants (include/mp.hpp):
    no mutable data, and no static initializers (Kamek does not run them).
    .data may only hold the constants CodeWarrior puts there."""
    out = subprocess.run([str(OBJDUMP), "-h", str(obj)], capture_output=True, text=True).stdout
    for line in out.splitlines():
        fields = line.split()
        if len(fields) > 2 and fields[1] in (".bss", ".sbss", ".sdata", ".ctors") and int(fields[2], 16):
            sys.exit(f"{obj.name}: {fields[1]} section; keep changing data in MpState")
    out = subprocess.run([str(OBJDUMP), "-t", str(obj)], capture_output=True, text=True).stdout
    for line in out.splitlines():
        fields = line.split()
        if len(fields) > 3 and fields[-3] == ".data" and fields[-1] != ".data" and not fields[-1].startswith(CONSTANT_DATA):
            sys.exit(f"{obj.name}: {fields[-1]} in .data; keep changing data in MpState")


def compile_all(defines, obj_dir=OBJ, extra=()):
    obj_dir.mkdir(parents=True, exist_ok=True)
    objects = []
    # src/debug/ holds the scripted tests and other debug-only code: every
    # file there compiles to nothing without its -D option.
    sources = sorted((ROOT / "src").glob("*.cpp")) + sorted((ROOT / "src" / "debug").glob("*.cpp"))
    for source in sources + [Path(e).resolve() for e in extra]:
        obj = obj_dir / (source.stem + ".o")
        compile_one(source, obj, defines)
        check_sections(obj)
        objects.append(obj)
    return objects


# A retail Wii's disc apploader refuses (halts on) any DOL section ending
# above this; Dolphin reports a development console and only warns.
APPLOADER_LIMIT = 0x80900000


def check_size(dol):
    """The code must end below the mod's state (include/mp.hpp). Kamek adds
    it to the DOL as a section at CODE_ADDR. The disc's apploader reads
    sections in 32-byte units (past the end of the file for a section that
    ends there unaligned), so the section is padded to 32 bytes."""
    data = bytearray(dol.read_bytes())
    header = data[:0xD8]
    addresses = struct.unpack(">18I", header[0x48:0x90])
    sizes = struct.unpack(">18I", header[0x90:0xD8])
    if CODE_ADDR not in addresses:
        sys.exit(f"no DOL section at {CODE_ADDR:#x}")
    index = addresses.index(CODE_ADDR)
    offset = struct.unpack(">I", header[index * 4:index * 4 + 4])[0]
    size = sizes[index]
    if size % 32:
        padded = (size + 31) & ~31
        # (Kamek may already have padded the file itself, but not the size.)
        if not offset + size <= len(data) <= offset + padded:
            sys.exit("the mod's DOL section is not 32-byte sized and not at the end of the DOL")
        data += bytes(offset + padded - len(data))
        struct.pack_into(">I", data, 0x90 + index * 4, padded)
        dol.write_bytes(bytes(data))
        size = padded
    end = CODE_ADDR + size
    if end > STATE_ADDR:
        sys.exit(f"mod code ends at {end:#x}, past the state block at {STATE_ADDR:#x}")
    if any(a and a + s > APPLOADER_LIMIT for a, s in zip(addresses, sizes)) or end > APPLOADER_LIMIT:
        sys.exit(f"a DOL section ends above {APPLOADER_LIMIT:#x}: a retail Wii's apploader refuses it")
    print(f"mod code: {CODE_ADDR:#x}-{end:#x} ({end - CODE_ADDR:#x} of {STATE_ADDR - CODE_ADDR:#x} bytes)")


# SHA-1 of the USA disc's sys/main.dol, revision 0 (Petari's
# config/RMGE01/config.yml): every hook address and Petari's symbol map are
# for this file. Another DOL (another revision or region, or a DOL already
# patched) would link without complaint and crash on the Wii.
ORIG_DOL_SHA1 = "9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd"


def check_orig_dol():
    dol = BUILD / "main.orig.dol"
    digest = hashlib.sha1(dol.read_bytes()).hexdigest()
    if digest != ORIG_DOL_SHA1:
        sys.exit(f"{dol} is not the USA revision 0 main.dol the mod is made for (SHA-1 {digest})")


def wbfs(target):
    game_id, folder = IMAGES[target]
    image = ROOT / "out" / folder / f"{GAME_NAME} [{game_id}]" / f"{game_id}.wbfs"
    image.parent.mkdir(parents=True, exist_ok=True)
    # --modify=ALL: disc header, boot.bin, ticket and TMD all take the ID
    # (ticket and TMD its first four characters); wit signs them anew.
    run([WIT, "copy", BUILD / "smg1", image, "--wbfs", f"--id={game_id}", "--modify=ALL", f"--name={GAME_NAME}", "--overwrite", "-q"])
    print(f"wrote {image}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("targets", nargs="*", help="wbfs")
    parser.add_argument("-D", dest="defines", action="append", default=[])
    parser.add_argument("--check", metavar="DIR", help="compile and link into DIR only")
    parser.add_argument("--src", action="append", default=[], help="extra source (with --check)")
    args = parser.parse_args()
    if set(args.targets) - set(IMAGES):
        parser.error("the targets are wbfs and wbfs-shared")
    if args.check and args.targets or args.src and not args.check:
        parser.error("--check builds no wbfs; --src needs --check")
    # The WBFS goes onto the real Wii: release builds only, with the
    # on-screen frame timing (MP_PROFILE) or the fault-finding aids
    # (MP_DIAG, src/crash.cpp) at most, never debug or test options.
    if args.targets and any(d.split("=")[0] not in ("MP_PROFILE", "MP_DIAG") for d in args.defines):
        parser.error("wbfs is for the real Wii: no -D options (except MP_PROFILE and MP_DIAG)")

    if any(d.split("=")[0] == "MP_DEBUG" for d in args.defines):
        global STATE_ADDR
        STATE_ADDR = layout("MP_DEBUG_STATE_ADDR")

    check_orig_dol()
    ext = externals()
    out = Path(args.check).resolve() if args.check else BUILD
    objects = compile_all(args.defines, out / "obj" if args.check else OBJ, args.src)
    run([KAMEK, *objects, f"-static={CODE_ADDR:#x}", f"-externals={ext}",
         f"-input-dol={BUILD / 'main.orig.dol'}", f"-output-dol={out / 'main.dol'}", f"-output-map={out / 'mod.map'}"])
    check_size(out / "main.dol")
    if args.check:
        return
    # The extracted game always holds the latest build: Dolphin test runs
    # boot it directly, and "wbfs" packs it.
    shutil.copyfile(BUILD / "main.dol", BUILD / "smg1" / "sys" / "main.dol")
    for target in args.targets:
        wbfs(target)


if __name__ == "__main__":
    main()
