# Player 2's own voice: investigation (sandbox `voice`, 2026-12-06)

Decision (user, 2026-12-06): **Luigi gets no voice of his own.** The text boxes of his talks are enough. The options at the end of this note are not taken.

Verdict: **not safe; not implemented.** Loading the second character's voice
does not fit the game's audio memory in most stages (in about 30 of the
roughly 45 stage sound sets it is 70-740 KB short). Where it does not fit, the
stage hangs while loading on a Wii as in Dolphin (shown in a run, below). The
release build is unchanged. `src/voice.cpp` holds debug-only logs
(`-D MP_DEBUG_VOICE`) that prove the numbers and the voice mechanism.

## 1. How the game voices a player

| What | Where (Petari / RMGE01) |
|---|---|
| Voice sounds are sound group 1 (`SE_PV_*`, IDs `0x10000-0x10056`). The **same IDs** serve Mario and Luigi. The names have no `SE_PV_L_*` variants. | `include/Game/AudioLib/AudSoundId.hpp` |
| After every `AudSystem::startSound` (0x80026D54; it calls `switchToLuigi` at 0x80026EA8), `AudSystem::switchToLuigi` (0x80027024) checks the save's mode (`AudSceneMgr::mPlayerMode`, not `gIsLuigi`) and the group (1). It then writes **20 to track port 12** of the new sound. `startLevelSound` (0x80026EC8) never switches. | `AudSystem.cpp` |
| The voice sequence adds port 12 to its program. Mario's voice notes use programs 0, 1, ... with waves in arc 1. Luigi's use programs 20, 21, ... with waves in arc 2. Measured (`noteOn` log): jump/land → prog 0, damage → prog 1, both arc 1 with no port write. With port 20: prog 20 → arc 2. | bank 34, `JASBank::noteOn` 0x80033238 (called by `JASTrack::channelStart` at 0x80033568) |
| One wave bank holds both voices: **wave bank 34** = `B70kawa`. Arc 0 `B70kawa_0.aw`: 160 waves, 1,268,448 B. It is both voices in one file (1,265,958 = 636,534 + 629,424 bytes of wave data) and is never loaded. Arc 1 `B70kawa_1.aw`: **Mario**, 80 waves, **637,760 B**. Arc 2 `B70kawa_2.aw`: **Luigi**, 80 waves, **630,688 B**. | `AudioRes/SMR.szs` → `SMR.baa` (`ws` 34, WSYS id 70), `AudioRes/Waves/` |
| `AudSceneMgr::loadPlayerResource` (0x80031FD4) loads only the save's arc: `loadWaveArc(34, 2)` for Mario (mask bit 1 = arc 1), `loadWaveArc(34, 4)` for Luigi. It runs inside `loadStageResource` (0x8003190C) only when the mode changes, after the old stage's sets are erased and before the new ones are loaded. The arc then stays loaded from stage to stage. `isPlayerResourceLoaded` (0x80032018) checks the one arc. The mode comes from `AudSystemWrapper::loadStageWaveData(..., MR::isPlayerLuigi())` in `GameSystemSceneController::exeChangeWaveBank`. | `AudSceneMgr.cpp`, `GameSystemSceneController.cpp:362` |
| Wave arcs load whole files, by DVD, into the **audio ARAM heap** `JASKernel::audioAramHeap` (0x8064D804). It is `AudParams::aramSize` = 0xE00000 = **14,680,064 B**, emulated ARAM (ARAM addresses from 0x4000), reserved once at boot from MEM2's arena low end. Its size is fixed and the same on a Wii (any IOS/cIOS) as in Dolphin. It is not a scene heap, so `MP_DEBUG_CIOS_MEM2` does not change it. `JASHeap::alloc` is best-fit and synchronous. A failed alloc leaves the arc at status 0. | `AudParams.cpp`, `JASHeapCtrl.cpp`, `JASWaveArcLoader.cpp`, `OverwriteJAudio.cpp` |
| Where player voice sounds start. (1) `Mario::playSoundJ` → `MR::startSound(mActor, id)` on **the player's own** `AudAnmSoundObject` (`LiveActor::mSoundObject`). (2) Animation sounds: `AudAnmSoundObject::updateAnimSound` → `JAUSoundAnimator::getFreeHandle`, which uses the same object's handles. (3) Objects: `MR::startSoundPlayer` (MarioHolder's actor) or `MR::startSound(mRider, ...)`. (4) A few `playSoundJ` table entries use the **system** SE object (`startSystemSE`). So "whose sound" is the handle's sound object for (1)-(3). For (4) it is the scope: `gIsLuigi` differs from `player1Luigi` only inside player 2's `movement`/`calcAnim`/`mpEnterPlayer2` scopes. | `MarioSound.cpp:1742`, `AudAnmSoundObject.cpp`, `SoundUtil.cpp`, `PlayerUtil.cpp:681` |

## 2. Memory: the ARAM budget

Permanently in ARAM:
- banks 7, 0-6, 8, 11 (the "static" sets): 12,209,888 B;
- two stream buffers (`JAUStreamStaticAramMgr`, 2 × 36 × 0x2760): 725,760 B;
- the save's voice arc: 637,760 B (Mario) or 630,688 B (Luigi).

Per stage, `AudSceneMgr`'s tables add an SE set and a BGM set (`cWaveSetInfo`, `cSeWaveSet`, `cBgmWaveSet`), plus a scenario set in 6 galaxies (`cScenarioNoToWaveSet`). `research/budget2.py` computes the free ARAM per stage sound set from the tables and the file sizes (Mario save, largest scenario set); output in `research/budget.txt`. Measured runs (`MP_DEBUG_VOICE`, ARAM walked at t=1450, Mario save) give the **same bytes** as the model:

| Galaxy (scenario) | Free ARAM, measured | Model | After also loading Luigi's arc (630,688) |
|---|---|---|---|
| EggStarGalaxy 1 | 299,744 | 299,744 | **-330,944** |
| HoneyBeeKingdomGalaxy 1 / 3 | 519,168 / 151,712 | 519,168 / 151,712 | -111,520 / **-478,976** |
| OceanRingGalaxy 1 | 130,400 | 130,400 | **-500,288** |
| KoopaBattleVs1Galaxy 1 | 319,168 | 319,168 | **-311,520** |
| KoopaBattleVs3Galaxy 1 | 54,752 | 54,752 | **-575,936** |
| AstroGalaxy 1 | 489,120 | 489,120 | **-141,568** |
| CosmosGardenGalaxy 1 | 302,848 | 302,848 | **-327,840** |
| BattleShipGalaxy 1 | 76,960 | 76,960 | **-553,728** |
| AstroDome / LibraryRoom (least free, model) | - | 45,920 | **-584,768** |

The model's smallest margin with the game alone is AstroDome and LibraryRoom: 45,920 B. The second voice fits (model, Mario save, Luigi arc) only in: PeachCastleGardenGalaxy (+2,560 B: too thin; the Mario arc on a Luigi save would be -4,512), HoneyBeeExGalaxy (+40,896), EpilogueDemoStage, FloaterOtaKingGalaxy, SandClockGalaxy, KoopaJrShipLv1/KoopaJrDriverGalaxy, TamakoroExLv1/Lv2/BeltConveyerExGalaxy, TransformationExGalaxy, DarkRoomGalaxy, and the stages without a sound entry ("dummy": CocoonEx, TeresaMario2D, BreakDownPlanet, CubeBubbleEx 1/2, FlipPanelEx, SnowCapsule). It does not fit in the Comet Observatory or in any main galaxy except Peach's Castle Garden.

MEM1/MEM2 scene heaps (`MP_DEBUG_MEMORY`) are untouched: wave data lives only in ARAM. The ARAM is the only budget that matters here.

### What running out does (shown)

`-D MP_DEBUG_VOICE_SWAP` (an experiment, never for use) loads Luigi's arc at t=10 in EggStarGalaxy 1. At that point the stage's sets are loaded and the scenario set is not yet: the free ARAM was 702,080 and 71,392 was left. Then the scenario set `B84kawa` (402,336 B) could not be allocated. `GameScene::init` spins in `while (!isLoadDoneScenarioWaveData())` forever: the stage never starts (stuck in the opening camera, no "player 2 joins" in 1500 frames). The error count stays 0, and this would freeze a Wii the same way. Loading at the start of the stage load (next to `loadPlayerResource`) is worse: the stage's own SE/BGM sets would fail. `isLoadDoneStageResource` would wait forever, so the game hangs in the loading screen.

## 3. What would work, and what it costs

1. **Both voices always** (replace `loadPlayerResource` with mask 6, voice by owner). Not possible: short in most stages, and the result is a hang. Rejected.
2. **Second voice only where it fits.** The design:
   - after the scenario set is requested (hook `AudSceneMgr::loadScenarioResource`'s end, or `GameScene::init`'s call), check that the ARAM's largest gap is at least the arc plus a margin, and only then `loadWaveArc(34, other)`;
   - before the next stage's loads, erase it (hook `loadStageResource`'s entry). The game's own layout and fragmentation are then exactly as in the unmodded game;
   - pick the voice per sound in a `switchToLuigi` replacement (below).

   About 300-400 B of code, no `MpState` field (the arc status is the state). It is safe only if nothing else allocates ARAM after the scenario set. Petari shows no other user: wave arcs only through `AudSceneMgr`, streams static. It is also safe against a stage change during the DVD load: the JASDvd queue is FIFO and `loadSetup` drops a stale completion. Benefit: about 18 small or bonus stages only. In all the main galaxies and the Observatory player 2 keeps the save character's voice. So a feature that works in 1 stage in 3 and is "missing" in the rest. Not recommended unless the user wants it that way.
3. **Pitch-shifted voice for player 2** (no memory). In the same `switchToLuigi` replacement, for player 2's voice sounds set the sound's pitch (e.g. ×1.12, about two semitones up, via the sound's auxiliary params). Luigi would sound like a higher Mario (on a Luigi save, Mario like a lower Luigi). About 150-250 B, no ARAM, works everywhere. Not the real voice. Needs a listen on hardware to choose the factor.
4. **A subset of player 2's voice** (e.g. jump S/M/L, damage, down, spin: some of the 80 waves, average 7.9 KB each). Steps: a custom ARAM block, DVD range reads of the chosen waves, rewritten wave offsets in bank 34's wave info, and invalidated handles for the waves not loaded (otherwise they would play garbage, since the arc counts as "loaded"). About 2-3 KB of code and a small ARAM block (still over the 45,920 B minimum if more than a few waves). Fragile; not recommended.

### The voice choice, if 2 or 3 is done (tested in debug)

`kmBranch(0x80027024, ...)`, replacing `AudSystem::switchToLuigi`. Only for group 1 and an attached handle. The sound is player 2's when:
- the handle lies in `player2->mSoundObject`'s handle array (`JAISoundHandles::mHandles`, `mNumHandles`): own sounds and animation sounds, wherever they start from (no reliance on `gIsLuigi`); or
- the handle belongs to no player and `gIsLuigi != player1Luigi`: system-object voices started inside player 2's update.

Then the voice is `!player1Luigi`, else the save's mode (unchanged). Port 12 = 20 for Luigi, no write for Mario.

Log proof (EggStarGalaxy 1, `MP_DEBUG_INPUT` + `MP_DEBUG_VOICE`, Mario save, `research/eggstar-input-voice.txt`):
```
[mp] voice t=973 10031 by p1 (luigi flag 0) port 0      <- both land after the fly-in
[mp] voice t=973 10031 by p2 (luigi flag 1) port 0      <- player 2's: Mario's voice today
[mp] voice note: bank 34 prog 0 -> arc 1
[mp] voice t=1220 10000 by p2 (luigi flag 1) port 0     <- player 2's real jump (MP_DEBUG_INPUT)
[mp] voice note: bank 34 prog 0 -> arc 1
[mp] voice t=1330 10000 by p2 (luigi flag 0) port 0     <- started outside the scope: the handle still says p2
[mp] voice t=1390 10009 by p2 (luigi flag 0) port 0     <- damage voice
[mp] voice note: bank 34 prog 1 -> arc 1
[mp] voice t=1420 10008 by p0 (luigi flag 1) port 0     <- system object in player 2's scope
```
With the swap (`research/eggstar-swap.txt`): `10000 by p2 ... port 20`, `10009 by p2 ... port 20`, `10008 by p0 (luigi flag 1) port 20` → `voice note: bank 34 prog 20 -> arc 2`. The routing works. The memory does not.

## 4. Files in this sandbox

- `src/voice.cpp`: debug only (`#ifdef MP_DEBUG_VOICE`). It contains the ARAM walk (t=10, t=1450), the bank 34 arc states, the scripted voices (t=1300-1420), the `switchToLuigi` replacement with logs (0x80027024, `kmBranch`) and the `noteOn` wrapper (0x80033568, `kmCall`). `MP_DEBUG_VOICE_SWAP` is the hang demonstration. The release build compiles none of it.
- `src/debug/debug.cpp`: calls `mpDebugVoiceFrame` under `MP_DEBUG_VOICE`.
- `research/`: `yaz0.py`, `baa.py` (reads `SMR.baa`'s wave systems), `budget2.py` / `budget.txt` (ARAM per stage), `aram-sweep.sh` and `aram/` (measured runs), and the logs quoted above.
- No `MpState` fields, no release hooks. Release `--check`: 0xb4c0 (46.3 KB), the same as before.
- Regression (`MP_DEBUG_FEATURES` + `MP_DEBUG_VOICE`, EggStarGalaxy): all six steps pass, 0 errors (`research/eggstar-features-voice.txt`). Every ARAM sweep run had 0 errors and player 2 joined.

Commands:
```sh
python scripts/build.py -D MP_DEBUG -D MP_DEBUG_STAGE=EggStarGalaxy -D MP_DEBUG_INPUT -D MP_DEBUG_VOICE -D MP_DEBUG_END=1500
UNTIL='test done' FRAMES=0 sh scripts/dolphin-test.sh run 200
sh research/aram-sweep.sh EggStarGalaxy AstroGalaxy ...   # GALAXY[:SCENARIO]; ARAM at t=10 and t=1450
python -I research/budget2.py                              # the model, all stages
```

`MP_DEBUG_CIOS_MEM2` note: every build with it panics in EggStarGalaxy's scene setup (`HeapMemoryWatcher.cpp line 537`), with or without these changes. The `wii` sandbox saw the same (`agents/wii/memsweep/out/cios_EggStarGalaxy_1.errors.txt`). It is about the MEM2 scene heap, not audio. It does not affect the ARAM numbers here.
