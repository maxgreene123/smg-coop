# Real Wii review: hardware differences, memory, frame time (2026-12-05)

> **Status, 2026-12-06.** Review notes of the first session. The drafts were in `work/wii/` and are merged: `powerup_archives.cpp` into `src/powerups.cpp`, `memwatch.cpp` into `src/debug/debug_memory.cpp`, `profile.cpp` into `src/profile.cpp`, the `SPLIT_AUTO` draft (6.4) into `src/split.cpp`. Code sizes quoted here are of that day (the current size: [WIP.md](WIP.md), "Limits to watch"), and debug builds have their own 80 KB. The current real Wii list is [WIP.md](WIP.md), "Real Wii checks", and the first session's order is [wii-first-session.md](wii-first-session.md); section 7 here is longer (its points 5, 7 and 9 are not in that list).

> **Corrected, 2026-12-06 evening (real-Wii audit, agent `wii`).** The MEM2 claim of the first review was wrong: a Wii running the game from USB Loader GX has the same MEM2 as Dolphin, not 2 MB less. Corrected in summary row 4 and sections 1.3 to 1.5 below; why the old claim was wrong: [history.md](history.md), "Session 5". The audit's memory table is section 1.6. Summary row 2 is done: the default split mode is Auto since that day. Summary row 3 is still open (§3.5). Kept as written on 2026-12-05; the rest of this file is not updated. "Fixed in draft" now means merged into `src/`. The `--check ... --src work/...` commands no longer apply (`work/` is not in git). Check an address against `src/` before relying on it. Current state: [features.md](features.md), [checklist.md](checklist.md).

Scope: the mod as of 2026-12-05 ~10:45 (src/ including the new 60 fps split mode and
bosses.cpp), the release WBFS `out/wbfs/.../RMGEMP.wbfs` (10:18), Petari for
the game side. Nothing was run in Dolphin; evidence comes from the DOL/apploader
bytes, Petari source, and the existing logs (`build/dolphin-user`,
`play/dolphin-testplay`, `build/sweep`).

Drafts here (all compile with `python scripts/build.py --check build/check-wii --src work/wii/<file>.cpp`,
together and with/without their defines; with all three the mod code is 0x7ce0 bytes in a release build, 0x8dd8 with `MP_PROFILE` and the memory options, of 0x10000):

| File | What | Define |
|---|---|---|
| `powerup_archives.cpp` | fixes a crash (§2) | always |
| `memwatch.cpp` | scene heap / file request log; MEM2 like a USB-loader Wii | `MP_DEBUG_MEMORY`, `MP_DEBUG_CIOS_MEM2` |
| `profile.cpp` | frame timing on the Wii, shown in the pause menu | `MP_PROFILE` |

None of their hook sites is used by src/ or by the other work/ drafts (checked by address).

## Summary

| # | Severity | Issue | Fix |
|---|---|---|---|
| 1 | **crash** (Wii; Dolphin logs an invalid read then jumps to 0) | Player 2 touching a Bee, Boo, Spring, Ice or Rainbow item: player 2 has no model for that form (the stage only loads the save character's), `MarioActor::setPlayerMode` calls through a null pointer | `powerup_archives.cpp` (load both characters' archives) |
| 2 | **risk: frame rate** (high) | Default split mode is `SPLIT_EVERY_FRAME`: 3D view calc + draw + mirrors twice per frame. Dolphin cannot show GPU cost; a Wii will often fall to 30 fps (estimate below) | default `SPLIT_ALTERNATE` for the WBFS, or the `SPLIT_AUTO` diff (§6.4); measure with `profile.cpp` |
| 3 | risk (low, 60 fps mode only) | J3D double-buffers model draw/normal matrices and swaps at each view calc. Two view calcs per frame flip the parity: calcAnim's view calc writes the buffer player 1's half was drawn from, while the GPU may still be on it (GPU-bound frames). Symptom: models in the left half jump/tear for a frame | test on the Wii; if seen, `GXDrawDone()` before calcAnim when both halves were drawn (§3.5) |
| 4 | risk (memory) | (Corrected 2026-12-06 evening.) MEM1 and MEM2 on a Wii running the game from USB Loader GX match Dolphin: the IOS writes the MEM2 arena end, and every IOS a loader uses (the d2x cIOS bases 56 to 58, the disc's IOS33) ends it at 0x935E0000, as Dolphin does. Player 2 costs about 1.0 MB of MEM1 scene heap per stage and 41-158 KB of MEM2. The audit swept all 44 galaxies (§1.6): room in every one | the Dolphin sweep with `-D MP_DEBUG_MEMORY` is the Wii's budget; `MP_DEBUG_CIOS_MEM2` is a stress test only; if MEM1 gets tight, mount Luigi's archives elsewhere (§1.5) |
| 5 | risk (low) | DOL section size 0x6828 not a multiple of 32; the disc's apploader rounds it up and reads 0x18 bytes past the end of main.dol. Harmless today. The apploader also refuses, **on retail consoles only**, any section ending above 0x80900000 (Dolphin reports an NDEV console and only warns) | build.py: pad to 32, assert end <= 0x80900000 (§1.1) |
| 6 | risk (low) | Per-frame mod code (hud, split) runs on the main thread while the stage is destroyed/created on the async scene thread, and can touch the dying stage's MarioMeter/PlayerLeft/CameraContext. Harmless now (scene memory is freed only after `mScene = null`, the scene thread has lower priority) | clear HUD/split pointers in `forgetPlayer2` (§3.7) |
| 7 | fine | Boot/arena hook, USB Loader GX patches, GX trampolines, video modes (480i/480p, PAL50/60, EuRGB60, 4:3/16:9), FPU/frsqrte, alignment, EFB persistence (30 fps mode), OSReport on retail, debug code in release | see sections |
| 8 | fine (tooling) | `build.py` does not check `.data` (mp.hpp says it does): objects have `.data` with only weak `MR::Functor` vtables and wide string literals (constant). `wbfs` accepts `-D` (a test build could end up on the Wii) | build.py diff (§5) |

Related, not hardware-specific and already drafted by the split work: clipping judged with player 1's view only (actors near player 2 frozen, invisible and intangible: `LiveActor::startClipped` disconnects them and invalidates their sensors), `work/split/clipping.cpp`. Once it lands, CPU time grows while the players are apart (§6.1).

## 1. Boot and memory

### 1.1 The DOL (parsed from `build/main.dol`, `build/main.orig.dol`, and `sys/main.dol` extracted read-only from the 10:18 WBFS)
- Original: T0 0x80004000+0x24E0, T1 0x800070A0+0x5261E0, D0-D7 (last ends 0x806ADF60), bss 0x805F5A40-0x806ADF90, entry 0x8000403C. Startup code sets r1 = 0x806BDF90 (64 KB stack above bss), 8 KB more to `__ArenaLo` 0x806BFFA0.
- Kamek adds **D10** (last data slot): file offset 0x5FE000, 0x806C0000, size 0x6828 in the WBFS (0x6CE0 in the 10:18 MP_WARP test build). BSS and all other sections unchanged. Code in a data section is fine: loaders copy text and data the same way and flush/invalidate.
- The WBFS's main.dol is a release build: no `Warp` row (UTF-16 string absent), no `debug:` strings.
- Disc apploader (`build/smg1/sys/apploader.img`, "2007/08/29", runs at 0x81200000), disassembled:
  - 0x81200D70 / 0x81200E94: each section length is rounded up to 32 bytes before the read (`addi r0,r3,31; clrrwi r0,r0,5`). D10 is read as 0x6840 bytes: 0x18 bytes past the end of main.dol land at 0x806C6828-0x806C6840 (unused). Harmless, but a padded section avoids depending on what follows the DOL on the disc.
  - 0x81200C44-0x81200CD4: if the console type (0x8000002C) is retail (top nibble 0), `0x81200470(0x80900000)` fails the boot ("halt") when any section ends above 0x80900000; on development consoles it only prints. **Dolphin reports "Console Type : NDEV 2.1"** (log), so Dolphin can never catch this. D10 ends at 0x806C6840: OK.
  - 0x81200BA8: DOL size limit from bi2 (+0x28) is 0 on this disc: no limit.
- Proposed `scripts/build.py` change (after Kamek, in `check_size`, which already parses the header):

```diff
 def check_size(dol):
-    """The code must end below the mod's state (include/mp.hpp). Kamek adds
-    it to the DOL as a section at CODE_ADDR."""
-    header = dol.read_bytes()[:0xD8]
+    """The code must end below the mod's state (include/mp.hpp). Kamek adds
+    it to the DOL as a section at CODE_ADDR. Real Wii: the disc's apploader
+    reads sections in 32-byte units and, on retail consoles (not in Dolphin,
+    which reports a development console), refuses sections ending above
+    0x80900000; pad the section to 32 bytes."""
+    data = bytearray(dol.read_bytes())
+    header = data[:0xD8]
     addresses = struct.unpack(">18I", header[0x48:0x90])
     sizes = struct.unpack(">18I", header[0x90:0xD8])
     if CODE_ADDR not in addresses:
         sys.exit(f"no DOL section at {CODE_ADDR:#x}")
-    end = CODE_ADDR + sizes[addresses.index(CODE_ADDR)]
+    index = addresses.index(CODE_ADDR)
+    offset = struct.unpack(">I", header[index * 4:index * 4 + 4])[0]
+    size = sizes[index]
+    if offset + size == len(data) and size % 32:
+        padded = (size + 31) & ~31
+        data += bytes(padded - size)
+        struct.pack_into(">I", data, 0x90 + index * 4, padded)
+        dol.write_bytes(bytes(data))
+        size = padded
+    end = CODE_ADDR + size
     if end > STATE_ADDR:
         sys.exit(f"mod code ends at {end:#x}, past the state block at {STATE_ADDR:#x}")
+    if end > 0x80900000:
+        sys.exit(f"mod code ends at {end:#x}: a retail Wii's apploader refuses sections above 0x80900000")
```

### 1.2 Arena hook (boot.cpp)
- OSInit (Petari `src/RVL_SDK/os/OS.c:470-540`): MEM1 arena low comes from 0x8000310C, else BootInfo->arenaLo (0x80000030), else the debugger stack end (`_stack_addr`, 0x806BDFA0, when bi2's debug flag < 2), else `__ArenaLo`; every path ends in the single `bl OSSetMEM1ArenaLo` at 0x804A16D4 that boot.cpp replaces, so whatever a loader leaves in low memory (USB Loader GX clears the boot info's arena low), the result is raised to 0x806D1000. `ClearArena()` (later in OSInit, cold boots) clears from the raised value, so MpState survives; `initState` runs before any game code (static constructors run after OSInit). **Fine.**
- If the game restarts (HOME menu Reset, when the loader supports it), OSInit runs again and MpState is re-initialised (settings back to defaults). Fine.

### 1.3 USB Loader GX options
USB Loader GX runs the disc's apploader, patches each loaded section (video mode tables, ocarina hook patterns, "002 fix" low-memory IOS fields, country/lang strings, deflicker), then flushes caches. None of these target the mod's hook sites (GXSetViewport/Projection/Scissor entries, MR helpers, vtables) or its section (no SDK patterns in it). Recommended per-game settings: Video mode "Disc default" or "System default", Video patch off, Ocarina off (a cheat hooking a function the mod hooks would silently override one of them), Alternate DOL off (it would replace main.dol), any Game IOS (249/d2x is fine: its MEM2 layout is Dolphin's, §1.4). A forced video mode with a taller EFB (480 rows) leaves no room for the split-line patch on ripples; `splitfx.cpp` then skips it (2026-12-06 evening): keep "Disc default".

### 1.4 Heaps (Petari `HeapMemoryWatcher.cpp`, `GameSystemSceneController.cpp:113-170`, `MemoryUtil.cpp:50-80`)
- MEM1 root (arena 0x806D1000-0x817EC260 = 17.1 MB): system 256 KB, audio 1.875 MB, stationed 9 MB (shrunk to fit after loading), game heap = the rest; per scene a solid **scene heap (MEM1)** takes all of the game heap. Actors are `new`ed in the current heap = scene heap MEM1 (`setCurrentHeapToSceneHeap`).
- MEM2 root: arena low + 14 MB (ARAM emulation) to arena high: WPAD, HOME menu 512 KB, stationed 20 MB (shrunk), game heap; per scene a **16.25 MB file cache** (solid, stage archives go there via `getAproposHeapForSceneArchive`) and a **scene heap MEM2** with the rest.
- Out of memory = `memoryErrorCallback` -> `OSPanic` -> PPCHalt (frozen screen on a Wii). In Dolphin it prints `in "HeapMemoryWatcher.cpp" on line 537` (the sweep's grep for `panic` would not match it; it would show as "player 2 joins" missing).
- **What the mod costs:**
  - fixed: 0x11060 bytes (68 KB) of MEM1 below the arena.
  - per stage, MEM1 scene heap: player 2's MarioActor instance about **507 KB** (pointer gap between player 1 0x810C9E18 and player 2 0x81145CB8, `play/dolphin-testplay/Logs/dolphin.log`, PeachCastleGarden), plus Luigi's archives, which a Mario save never stations, so `ResourceHolderManager::createAndAddInner` mounts them synchronously into the *current* heap (MEM1): Luigi.arc 238 KB, LuigiFace.arc 174 KB, BoneLuigi.arc 44 KB, LuigiShadow.arc 20 KB decompressed = **476 KB** + ResourceHolder/J3DModelData. LuigiTornado is not loaded (initTornadoMario skips it; guarded). Total about **1.0-1.1 MB MEM1 per stage**, plus the second MarioMeter/PlayerLeft layouts (tens of KB). With `powerup_archives.cpp`: player 2's power-up models (MEM1 instances, Ice adds 20 IceStep actors) and the Luigi power-up archives (MEM2 file cache, up to ~210 KB per kind present).
  - MEM2: small (two JUTTextures in MarioActorDraw, MarioShadow).
  - Extra disc reads per stage: 301 KB (compressed Luigi archives), a fraction of a second over USB.
- **Dolphin vs Wii (corrected 2026-12-06 evening):** MEM1 is identical (same DOL, same apploader-placed FST: arena 0x806D1000-0x817EC260 in both). MEM2 is identical too. OSInit takes the MEM2 arena end from low memory word 0x80003128, which the IOS writes when it starts (Petari `src/RVL_SDK/os/OS.c`, `OSSetMEM2ArenaHi`); the game prints it (`MEM2 Arena : 0x90000800 - 0x935e0000`). Dolphin's per-IOS table, taken from hardware dumps (`Source/Core/Core/IOS/VersionInfo.cpp`, `mem2_arena_end`), gives 0x935E0000 for IOS 30, 31, 33-38, 40-62, 70, 80 and 257: the d2x cIOS bases 56, 57 and 58 and the disc's own IOS33. A d2x cIOS keeps its base's kernel, so it writes the base's value. Only IOS 4, 9, 11-15, 17 and 20-22, which no loader uses, end MEM2 at 0x933E0000. Proof that 0x933E0000 is not the Wii's: the unmodified game (`-D MP_DEBUG_NO_PLAYER2`) runs out of MEM2 with it in Good Egg 1 (`HeapMemoryWatcher.cpp line 537`, while making bloom textures), and earlier builds ran on the user's Wii. So the Dolphin figures are the Wii's budget (§1.6).
- Long sessions: all mod allocations live in per-stage solid heaps destroyed with the stage; nothing accumulates. Fine.
- File requests: `FileLoader` has 320 request slots per scene (`FileLoader::FileLoader`: `new RequestFileInfo[0x140]`) and `FileLoader::addRequest` does not bounds-check; player 2 adds 4, `powerup_archives.cpp` up to 5. Deterministic (Dolphin would show it), but only scenario 1 was swept. `memwatch.cpp` logs the count.

### 1.5 Proposed
- Run the sweep with `-D MP_DEBUG_MEMORY` (and a few other scenarios: comets, Cosmic Mario races, Bowser fights): log lines `[mp] memory STAGE N start/end: MEM1 scene a/b KB free, MEM2 scene ...` and `[mp] memory STAGE N: k of 320 file requests`. Keep >= ~256 KB free in each heap. Done by the audit (§1.6). (Corrected 2026-12-06 evening: not with `-D MP_DEBUG_CIOS_MEM2`, a stress test only, see §1.4.)
- The `[mp] memory: player 2 costs ...` log below is in `src/player2.cpp` since 2026-12-06 evening, with the cost of each HUD part and of the second pull star beam.
- To measure player 2 exactly, in `player2.cpp` `initPlayers` (debug only):

```diff
     state->player2 = nullptr;
+#ifdef MP_DEBUG_MEMORY
+    u32 freeMem1 = MR::getSceneHeapNapa()->getFreeSize();
+    u32 freeMem2 = MR::getSceneHeapGDDR3()->getFreeSize();
+#endif
     player2 = new MarioActor("Player2");
     ...
     state->creatingPlayer2 = false;
+#ifdef MP_DEBUG_MEMORY
+    OSReport("[mp] memory: player 2 costs %u KB MEM1, %u KB MEM2\n",
+             (freeMem1 - MR::getSceneHeapNapa()->getFreeSize()) / 1024,
+             (freeMem2 - MR::getSceneHeapGDDR3()->getFreeSize()) / 1024);
+#endif
```
(needs `Game/Util/MemoryUtil.hpp`, `<JSystem/JKernel/JKRSolidHeap.hpp>`)
- Only if some stage's MEM1 gets tight: mount Luigi's four archives in MEM2 before `player2->init2` (saves ~0.55 MB MEM1 per stage; models then read from MEM2 like most stage objects):

```diff
+    static const char* const cLuigiArchives[] = { "/ObjectData/Luigi.arc", "/ObjectData/LuigiFace.arc",
+                                                  "/ObjectData/LuigiShadow.arc", "/ObjectData/BoneLuigi.arc" };
+    for (u32 i = 0; i < 4; i++) {
+        MR::mountAsyncArchive(cLuigiArchives[i], MR::getSceneHeapGDDR3());  // createAndAddInner then finds them mounted
+    }
     player2 = new MarioActor("Player2");
```
(player 1 = Luigi needs the Mario names; `Game/Util/FileUtil.hpp`.)

### 1.6 Measured per galaxy (real-Wii audit, 2026-12-06 evening)

Debug builds with `-D MP_DEBUG_MEMORY` in Dolphin, whose MEM1 and MEM2 are the Wii's (§1.4). The release has about 16 KB more MEM1 free everywhere (its code block is smaller). Sorted by the lower of MEM1/MEM2 free. Columns: stage scenario | MEM1 scene KB free (of 8472) | MEM2 scene KB free (of 3826) | file cache KB free (of 16640) | file requests (of 320) | player 2 MEM1/MEM2 KB | Dolphin-clock CPU at 60 fps split, average/max µs (a Broadway is 1.5-3 times slower in real time, and the GPU comes on top).

```
EggStar 1 2053|687|1534|120|994/41|7114/7204      EggStar 4 2136|687|2098|118|994/41|7102/7159
EggStar 5 2252|687|3316|98|994/41|10892/10901     EggStar 6* 3365|687|4242|90|994/41|7253/8042
SurfingLv1 1 732|2888|13372|35|994/41|5732/5739   KoopaBattleVs3 1 846|1459|4703|111|994/41|8493/8646
CosmosGarden 2 1454|1033|897|112|1038/41|9487/9493 CosmosGarden 4 3626|1033|1833|82|994/41|-
Factory 3 1137|2031|1565|135|1019/41|8658/8927    OceanRing 3 1616|1159|7154|86|1014/158|7879/7928
OceanRing 5 1724|1234|9353|61|1014/158|7781/8122  HoneyBeeKingdom 1 1373|2810|6216|89|1059/158|11732/11920
EggStar 2 1898|1388|3533|103|994/41|9797/10128    EggStar 3 1538|1388|1557|125|1038/41|8321/8646
PeachCastleGarden 1 1425|2029|10801|40|994/41|6196/6348
OceanPhantomCave 1-5 MEM1 1512-2056 | MEM2 1435 | fc 3227-6122 | req 104-137 | 994-1149/41
HeavenlyBeach 1-5 MEM1 1803-3040 | MEM2 1459 | fc 6045-7652 | req 78-97 | 1104-1129/41 | to 10029
FishTunnel 1 2458|1459|13813|38   OceanFloaterLand 1 3393|1459|10058|73   OceanRing 1/2/4 2885/2839/3223|1459
SkullShark 1 4566|1459|11364|30   CosmosGarden 1 1491|3458|790|105|994/41|8484/8686
SurfingLv2 1 1526|2888|14019|35   TransformationEx 1 4399|1804|11886|49|1079/158   Phantom 1 2489|1828|3820|104|1059/41
CubeBubbleExLv2 1 1844|3458|14103|43   DarkRoom 1 4186|1921|12425|28   KoopaBattleVs2 1 3880|1921|9653|71
IceVolcano 1-5 MEM1 1937-3058 | MEM2 2817-2888 | fc 4443-6264 | 994-1104/41
PeachCastleFinal 1 3596|1954|10474|42   FlipPanelEx 1 4937|1958|15732|21   StarDust 1 2939|1973|8362|71
HellProminence 1-5 MEM1 2152-3934 | MEM2 1958-2029 | fc 1800-3316 | req 88-105 | max CPU 11290
KoopaBattleVs1 1 2799|2029|9102|56   SandClock 1 2975|2029|7034|85   HeavensDoor 1 3562|2029|6768|60 (no join: bunny talk)
BattleShip 1 3797|2029|10016|64   TriLeg 1 4040|2029|8750|57   FloaterOtaKing 1 4531|2029|11801|36
Factory 1/2/4/5 2115/2138/3052/2531|2031 (Factory 5: CPU 12481)   KoopaJrShipLv1 1 3689|2031|9160|75
HoneyBeeKingdom 2-5 MEM1 2169-3753 | MEM2 2863-3458   CosmosGarden 3 2224|3458|1828|108 (CPU 13372)  CosmosGarden 5 2975|3458|2796
ReverseKingdom 1 2530|3163|5469|96|1059/158   Astro 1 2941|2806|13076|17   CannonFleet 1 3486|2888|8790|81
TearDrop 1 4174|2888|13760|32   HoneyBeeEx 1 3117|3233|14329|28   CocoonEx 1 3830|3458|15527|26 (CPU 12369)
SnowCapsule 1 4476|3458|15211|23 (CPU 10278)   CubeBubbleExLv1, Tamakoro 1/2, TeresaMario2D, BeltConveyerEx, BreakDownPlanet: MEM1 3674-4608, MEM2 3458
```

- Tightest: MEM1 in Loopdeeloop 1 (`SurfingLv1`, 732 KB; release about 748), Bowser's Galaxy Reactor (846), Bowser's Factory 3 (1137); MEM2 in Good Egg 1, 4, 5 and 6 (687; 728 without the mod); file cache in Gusty Garden 1 (790); file requests at most 137 of 320.
- What the mod adds per stage: player 2 (the MarioActor and Luigi's four archives, mounted into MEM1) 994 KB MEM1 and 41 KB MEM2 (1017 KB since 2026-12-22: a camera of the game's of their own; the table above is from before); with player 2's power-up models 1014-1149 KB MEM1 and 41-158 KB MEM2 (Bee: 158). The other character's power-up archives: 228-694 KB of file cache, only in stages with that power-up. Life meter 23 KB, lives counter 10 KB, air meter 8 KB, second pull star beam 6 KB, second "A" prompt 4.3 KB (all MEM1). Fixed: 68 KB of MEM1 below the arena (release code and the 4 KB state).
- Free memory does not shrink during play: the heaps at t=1300 and t=1600 equal those at the end of the scene's set-up in every run.
- `*` Scenario 6 runs could not be judged: several never finish loading or log invalid reads, the same without player 2 where tried (loading them from the title with no save). See [checklist.md](checklist.md), "Galaxy sweep".
- Could be smaller if MEM1 gets tight: Luigi's four archives (about 476 KB) into the file cache when it has room (not the MEM2 scene heap: Good Egg has 687 KB free there); needs a "fits?" check at run time, since Gusty Garden 1's file cache is tight.
- Player 2's voice is a different memory: the audio heap (ARAM), 14 MB fixed at boot, the same on any IOS. A second voice bank does not fit there in most stages, so Luigi has no voice of his own (decided: [WIP.md](WIP.md), "Left as they are (decided)").

## 2. Crash: power-ups taken by player 2 (also in Dolphin, untested so far)
- `MarioActor::initBeeMario/initHopperMario/initIceMario/initInvincibleMario/initTeresaMario` (Petari `MarioActorDraw.cpp:139-325`) return early unless `MR::isLoadedObjectOrLayoutArchive("BeeLuigi")` etc. The stage loads only one character's: `MorphItemObjNeo::makeArchiveList` (`MorphItemObjNeo.cpp:37-85`, 0x8020094C) asks `MR::isPlayerLuigi()`. So player 2 (the other character) has `_9E4` (Bee), `_9A4` (Boo), `_A00` (Spring), `_9C0` (Ice), `_9C8` (Rainbow) = null.
- lives.cpp `changePlayerItemStatus` gives the item to the player touching it, then `MarioActor::setPlayerMode` (`MarioActorMorph.cpp:225-250`: `_9E4->appear()`, `MR::showModel(_9E4)`; `MarioActor.cpp:1936` `_9A4->appear()`) uses the null model: virtual call through address 0. **On a Wii: DSI exception, the game freezes.** Dolphin (no MMU emulation) logs `Invalid read from 0x00000000` and then fetches code at 0.
- Fix: `work/wii/powerup_archives.cpp` replaces the ten character-specific `addArchive` calls in `makeArchiveList` (0x802009AC/BC Hopper, 0x802009F4/0x80200A04 Bee, 0x80200A30/40 Teresa, 0x80200A84/94 Ice, 0x80200AD8/E8 Invincible; strings checked in the DOL) with one that adds the name and its Mario<->Luigi partner. Works both ways (player 1 Luigi -> player 2 gets the Mario models). Test: Luigi takes a Bee Mushroom (Honeyhive), a Boo Mushroom, a Spring Mushroom, an Ice Flower, a Rainbow Star.
- Alternative if memory is short: in `changePlayerItemStatus`, give the item to player 1 when player 2's model for it is null.

## 3. Code on hardware

### 3.1 Trampolines and hook sites
The first instruction each asm trampoline re-executes matches the original DOL: GXSetViewport `lwz r3,0x2500(r2)`, GXSetProjection `lwz r5,0x2500(r2)`, GXSetProjectionv `lfs f1,0x25E8(r2)`, GXSetScissor `lwz r8,0x2500(r2)`, MarioActor::forceKill `stwu r1,-80(r1)`, the three `isStarPointerPointing2P*` and `setStarPointerDrawSyncToken` `stwu r1,-32/-16(r1)` (`build/main.orig.dol`). r2 is the game's SDA2 base (0x806A4CA0) in all game code. `GXSetViewportJitter` does not exist in this DOL (no bypass). **Fine.**

### 3.2 FPU, frsqrte, denormals
- `split.cpp` `rsqrt`: `frsqrte` then two Newton steps: 12-bit estimate -> full single precision on Broadway; Dolphin emulates the hardware table. Inputs are checked (> 1e-6 or > 0). OSInit sets non-IEEE mode (denormals flushed): no effect on camera math (values are game units). **Fine.**
- No floating point in anything that could run in interrupt context (no hook is a GX/VI/WPAD callback). Paired-single code from Petari headers uses GQR0 (0 = float). **Fine.**

### 3.3 Alignment, uninitialised memory
- A Wii raises alignment exceptions for FP/paired-single loads/stores that are not 4-byte aligned and for `lmw/stmw`; Dolphin does not. All mod floats are 4-aligned struct members (MpSplit matrices at 4-aligned offsets; PSMTXCopy is fine with 4). Keep it so in new MpState fields (no `#pragma pack`, no casting char buffers to float).
- MpState is zeroed at boot; the game's heaps are cleared at cold boot and then hold old stage data, identically in Dolphin. **Fine.**

### 3.4 GX state order
In this SDK (disassembled at 0x804BE434 and 0x804BE0E8) GXSetViewport and GXSetProjection only store their values in `__GXData` and set dirty bits (0x10000000, 0x08000000); the registers are written at the next draw. GXSetScissor writes its two registers into the FIFO at once. So the order of the hooked calls cannot matter, only the state at each draw, and the extra viewport set when the projection type changes costs nothing. **Fine.** Readers of the viewport (`GXGetViewportv`: TalkPeekZ, StarPointerPeekZ, TDDraw::project2D, RFL) see the half-viewport; same in Dolphin (split agent's area).

### 3.5 GPU-read memory (60 fps mode)
- The mod itself writes nothing the GPU reads (texture matrix and views are copied into the FIFO; MpState is CPU-only).
- But `drawScene3D` (split.cpp:453) runs `CategoryList::entryDrawBuffer3D` a second time per frame. `J3DModel::viewCalc` (Petari `J3DModel.cpp:339`) swaps the model's two draw/normal matrix buffers on every call and stores the matrices for the GPU (`DCStoreRange`), and draws read them by index from RAM (`GXSetArray(GX_POS_MTX_ARRAY, ...)`, `J3DSys.hpp:121`). Vanilla: frame k draws buffer A, calcAnim(k) writes B while the GPU is still drawing. 60 fps split: pass 1 draws A, pass 2 draws B, then calcAnim(k) swaps back and writes **A** while the GPU may still be on pass 1. Only matters if the GPU has not finished player 1's half by the time the CPU has submitted pass 2 and run the whole update (GPU-bound frames, which are already dropping). The same applies to anything else double-buffered per view calc (MarioActor's `mDL[mCurrDL]`, differed material DLs).
- Mitigation if the Wii shows jitter in the left half (frame.cpp, before `mpSplitBeforeCalcAnim`, where `everyFrame`/`p2CameraValid` still describe the frame just drawn, as `isDrawingBothHalves` read them). `JUTVideo::drawDoneCallback` only acts with one XFB (SMG uses three), so an extra draw-done is safe there; the wait is usually zero because the update ran in between. Test that it never hangs (the game also uses GX breakpoints in DrawSyncManager):

```diff
 static void calcAnimFrame(GameSystem* system) {
+    const MpSplit* split = &mpState()->split;
+    if (split->everyFrame && split->p2CameraValid) {
+        GXDrawDone();  // the GPU is past player 1's half before calcAnim rewrites its matrices
+    }
     mpSplitBeforeCalcAnim();
```

### 3.6 EFB persistence (30 fps "alternate" mode)
- SMG uses three XFBs (`GameSystemObjHolder.cpp:174`): `MainLoopFramework::copyXfb_triple` copies with `GXCopyDisp(xfb, GX_FALSE)` (no clear on copy). The per-frame clear is a quad (`MainLoopFramework::clearEfb`, whole-screen viewport + `GXSetScissor(0,0,640,456)`), which `splitScissor` keeps inside the half drawn. The EFB pixel format is set once per frame and never changed mid-frame (only THP movies, full screen). Texture copies with clear (`MarioActor::captureScreenBox`, RFL Mii icons) clear only their own rectangle; bloom is off while split. The real EFB keeps its contents between frames. **Fine** (as in Dolphin).
- Worth a look on the TV: the HOME menu and pause menu over a split screen (in 30 fps mode they are clipped to the half drawn each frame, so they build up over two frames).

### 3.7 Threads
- `GameSystemSceneController` runs `initializeScene` and `destroyScene` through `MR::startFunctionAsyncExecute(..., 17, ...)` (`GameSystemSceneController.cpp:347, 378`): on the async executor thread at priority 17; the frame loop (main thread, 16) keeps running and calls `mpSplitBeforeCalcAnim`/`mpHudFrame` every frame. `MR::isExistSceneObj` reads `mScene->mSceneObjHolder` (`GameSystemSceneController.cpp:264-270`), which stays set during `delete mScene` (RMGE01 order: clearSceneCallback -> delete -> mScene = null -> heaps destroyed). So for a few frames the main thread can call `meter2->deactivate()`, `counter2->kill()`, `context->updateProjectionMtx()` on destructed-but-not-freed objects. Harmless today; timing differs on the Wii (slower destroy = more frames in that state). Hardening (player2.cpp `forgetPlayer2`, which runs first in destroyScene):

```diff
 static void forgetPlayer2(DrawSyncManager* manager) {
-    mpState()->player2 = nullptr;
+    MpState* state = mpState();
+
+    state->player2 = nullptr;
+    // The stage goes away (on the scene thread): per-frame code must not
+    // touch its objects. The next stage's HUD sets these again.
+    state->hud.meter1 = nullptr;
+    state->hud.meter2 = nullptr;
+    state->hud.lives1 = nullptr;
+    state->hud.lives2 = nullptr;
+    state->hud.shown = false;
+    state->split.active = false;    // no updateProjectionMtx on the old CameraContext
+    state->split.p2ViewSet = false;
     mpDebugSceneEnd();
     manager->clearSceneCallback();
 }
```
(`mpHudFrame` already returns when `holder->mMarioMeter != hud->meter1`, and `mpLivesFrame` when `lives2` is null.) `initPlayers` sets `state->player2` last, so the main thread never sees a half-built player 2. **Fine otherwise.**

## 4. Video modes
- All of SMG1's render modes (`RenderMode.cpp`: NTSC 480i/480p, PAL50 (xfbHeight 542), EuRGB60 480i/480p, 4:3 and 16:9) have fbWidth 640 and efbHeight 456. split.cpp uses `MR::getFrameBufferWidth()` and the game's own viewport; no height assumption anywhere. PAL50 only scales vertically on the copy. **Fine.**
- 16:9: `MR::getScreenWidth()` is 832 instead of 608, but layout space stays 608 units wide (`LayoutManager::calcAnim` adjusts by 0.75), so `LAYOUT_HALF_WIDTH 304` is right in both; `screenpos.cpp` uses `MR::getScreenWidth()`; `splitAspect` is the game's `CameraContext::getAspect` halved. The Dolphin profiles' SYSCONF says 16:9 (IPL.AR = 1), so 4:3 has not been seen yet: check it once on the TV.
- USB Loader GX "force" video modes keep fbWidth 640: still fine; prefer disc/system default.

## 5. OSReport and debug code
- Retail Wii: `OSReport` formats the text, then the UART write gives up because the console type is retail (Dolphin prints it because it reports NDEV 2.1). Cost ~10-40 us per call, no EXI traffic, safe from the scene thread. Release builds report only events (boot, player 2 created/joins, respawn, fly-in). **Fine**, but nothing the mod logs is visible on a Wii: use `profile.cpp`'s on-screen numbers, and the checklist below.
- debug.cpp is entirely `#ifdef MP_DEBUG`; frame.cpp's timing too. `MP_WARP` is separate and also unlocks the spin for both (`player2.cpp` `_EEB = true`): keep it out of WBFS builds. The 10:18 WBFS is clean. Proposed guard in build.py `main()`:

```diff
     if args.check and args.targets or args.src and not args.check:
         parser.error("--check builds no wbfs; --src needs --check")
+    if "wbfs" in args.targets and args.defines and not all(d.startswith("MP_PROFILE") for d in args.defines):
+        parser.error("wbfs is for the real Wii: release builds only (or -D MP_PROFILE)")
```
- `check_sections` does not look at `.data` (contrary to mp.hpp's comment). Today `.data` holds only weak `MR::FunctorV0F`/`FunctorBase` vtables (0x20 bytes per object) and settings.cpp's wide strings: constant. Either fix the comment or reject `.data` symbols other than `__vt__*` and `@wstringBase*`.

## 6. Frame time

### 6.1 Estimates (Broadway 729 MHz; budget 16.7 ms at 60 Hz, 20 ms at 50 Hz)
| Work | CPU per frame | Notes |
|---|---|---|
| Player 2's MarioActor (movement: state machine, Binder/map collision, many line/sphere checks, gravity; calcAnim: two Xanime players, J3D joints/envelopes; view calc, effects, sensors, area checks, shadow) | **~1-3 ms, most likely 1.5-2 ms** | the single most expensive actor; parked player 2 costs almost nothing (`MarioActor::calcAnim` returns on `_482`, movement is skipped) |
| 60 fps split: second `entryDrawBuffer3D` (all models' view matrices) + second `draw3D` (GX command building) + second mirror pass | **+3-7 ms CPU**, GPU 3D work x1.5-1.9 (fill halves, geometry and state doubles) | the dominant risk; Dolphin cannot show the GPU part (its GPU is the PC's) |
| 30 fps split | ~0.1 ms | one view per frame as in vanilla; GPU fills half the screen per frame |
| Chase camera incl. `MR::getFirstPolyOnLineToMap` (split.cpp:236) | 0.02-0.1 ms | once per frame |
| Hit-sensor hooks (interaction.cpp: every `HitSensor::receiveMessage`, every collision `attackSensor`), `LiveActor::setNerve` hook (respawn.cpp:82, every nerve change of every actor), GX hooks, targeting helpers | < 0.2 ms together | 10-30 instructions per call, hundreds to ~1000 calls |
| `work/split/clipping.cpp` (once integrated) | + whatever the actors near player 2 cost | actors near player 2 stop being clipped: correct, but CPU grows with distance between the players |

Vanilla SMG1 already uses most of the frame in busy stages; Luigi alone may push some stages to occasional 30 fps frames, the 60 fps split very likely does in many. The `[mp] cpu per frame` debug log (frame.cpp) uses Dolphin's emulated clock, which counts about one cycle per instruction and no cache misses: real Wii CPU times are typically 1.5-3x higher.

### 6.2 Measuring on the Wii: `profile.cpp`
`python scripts/build.py wbfs -D MP_PROFILE` (with the build.py guard above). Hooks only frameLoop call sites nobody else uses (beginRender 0x80399B08, endRender 0x80399B18, captureIfAllowForScreenPreserver 0x80399B30, endFrame 0x80399B38) and PauseMenu's calcAnim vtable slot (0x805C3334, LayoutActor's; verified vtable 0x805C3318). Pause to read, in place of the scenario name:
`2P cpu 10.9/14.8 draw 3.1/4.0 gpu 2.0 ms slow 3% split 60` / `1P ...` (avg/max of the last 4 s of play; "slow" = frames that missed a retrace). Toggle "Player 2" and "Split screen" in the Multiplayer page to get each cost by difference. Integration: move `MpProfile` into MpState (it now sits at MP_STATE_ADDR+0xC00 with a magic number; a typedef checks it fits).

### 6.3 Optimisations worth doing
1. Ship the WBFS with `SPLIT_ALTERNATE` as the default (boot.cpp:28), keep 60 fps as an option, or add `SPLIT_AUTO` (6.4).
2. Chase camera wall check every other frame in 30 fps mode (only the frames before player 2's half is drawn need a fresh one; controls can use the last pull): halves 0.02-0.1 ms. Low value.
3. Nothing needed in the hooks (all small). Parked player 2 is already cheap.
4. Memory, not time: Luigi's archives in MEM2 (§1.5) if MEM1 turns out tight.

### 6.4 Draft: `SPLIT_AUTO` (60 fps while the Wii keeps up)
```diff
 // include/mp.hpp
 #define SPLIT_EVERY_FRAME 2  // both halves every frame: 60 fps each (twice the drawing)
+#define SPLIT_AUTO 3         // 60 fps while frames keep up with the TV, else 30 fps for a while
 struct MpSplit {
     ...
+    u32 lastRetrace;      // SPLIT_AUTO: VIGetRetraceCount at the last calcAnim
+    u8 slowScore;         // +16 per frame that missed a retrace, -1 per frame that did not
+    u16 fallbackFrames;   // frames left in 30 fps mode

 // split.cpp (needs <revolution/vi.h>)
+// SPLIT_AUTO: both halves every frame while frames keep up; after about three
+// missed retraces close together, one half per frame for 10 seconds.
+static bool autoEveryFrame(MpSplit* split) {
+    u32 retrace = VIGetRetraceCount();
+    bool missed = retrace - split->lastRetrace > 1;
+
+    split->lastRetrace = retrace;
+    if (split->fallbackFrames != 0) {
+        split->fallbackFrames--;
+        return false;
+    }
+    if (missed) {
+        split->slowScore += 16;
+    } else if (split->slowScore != 0) {
+        split->slowScore--;
+    }
+    if (split->slowScore >= 48) {
+        split->slowScore = 0;
+        split->fallbackFrames = 600;
+        return false;
+    }
+    return true;
+}
 ...
-    split->everyFrame = split->active && state->settings.splitScreen == SPLIT_EVERY_FRAME;
+    split->everyFrame = split->active && (state->settings.splitScreen == SPLIT_EVERY_FRAME ||
+                                          (state->settings.splitScreen == SPLIT_AUTO && autoEveryFrame(split)));

 // settings.cpp: values { L"Off", L"30 fps", L"60 fps", L"Auto" }, count 4 (values[4]); boot.cpp default SPLIT_AUTO
```

## 7. What only the real Wii can tell (checklist)
1. Boots from USB Loader GX (video "Disc default", ocarina off, IOS 249/d2x) with both Wii Remotes; title, file select, a galaxy load.
2. `-D MP_PROFILE` build: in Good Egg, Gusty Garden, Toy Time, Bowser's Star Reactor, Melty Molten, Deep Dark: pause and note the 2P/1P lines for Split "60 fps", "30 fps", "Off". Anything with slow > 5% at 60 fps -> default to 30 fps/auto.
3. 60 fps split in a heavy stage: watch Mario's half for one-frame jumps or torn models (§3.5).
4. Luigi takes each power-up (Bee, Boo, Spring, Ice, Rainbow, Fire, Red Star, Life Mushroom) - after integrating `powerup_archives.cpp`; before it, expect a freeze.
5. 30 fps split: HOME menu and pause menu draw completely over both halves and the screen comes back clean; no flicker in the corners of Luigi's half (collision-shadow texture pass).
6. TV settings: 4:3 and 16:9 (HUD halves and meters in place), 480p if the cable allows; on a PAL Wii, 50 Hz and 60 Hz.
7. Wii Remote 2: let it switch itself off (5 min idle) and back on; take the Nunchuk out and back in; low battery: Luigi parks and comes back.
8. Long session (1-2 h, many galaxies, comets, a Bowser fight, back and forth to the Observatory): no freeze. A freeze while loading a stage = out of memory (§1.4).
9. Reset via HOME menu -> Reset: the mod's settings return to defaults, the game restarts normally.
