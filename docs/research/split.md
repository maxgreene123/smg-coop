# Split screen leftovers: findings and drafts (work/split)

> **Status, 2026-12-06.** Research notes of the first session. The drafts were in `work/split/` and are merged: `flare.cpp`, `marioscreen.cpp`, `waterfilter.cpp`, `falloutfield.cpp` and `talk.cpp` (the balloon's beak) into `src/splitfx.cpp`; `clipping.cpp` into `src/clipping.cpp`; the state of `splitfix.hpp` into `MpSplit` (`include/mp.hpp`). Today's `src/talk.cpp` is something else (player 2 talks to characters). "PLAN.md row 5" was a row of the remaining-work table of that day. Kept as written on 2026-12-05; the rest of this file is not updated. "Fixed in draft" now means merged into `src/`. The `--check ... --src work/...` commands no longer apply (`work/` is not in git). Check an address against `src/` before relying on it. Current state: [features.md](../features.md), [checklist.md](../checklist.md).

Drafts for PLAN.md row 5 (lens flares, talk-balloon depth, Mario's see-through forms, cold-water wobble, underwater ripple) plus the coordinator's clipping request. Written against `src/` and `include/mp.hpp` as of 2026-12-05 10:15, including the in-progress 60 fps mode (`MpSplit::drawHalf`, `everyFrame`, `drawScene3D`). Nothing here has been run in Dolphin.

Compile check (passes in release and with `-D MP_DEBUG`, no warnings from these files):

```
python scripts/build.py --check build/check-split --src work/split/flare.cpp --src work/split/clipping.cpp --src work/split/marioscreen.cpp --src work/split/waterfilter.cpp --src work/split/falloutfield.cpp --src work/split/talk.cpp
```

The files include `"../work/split/splitfix.hpp"` because CodeWarrior does not search the source file's folder; it resolves through `include/`. When moving them to `src/`, put the struct into `mp.hpp` (below) and drop that include.

## Files
| File | What |
|---|---|
| `splitfix.hpp` | Draft state (`MpSplitFix` at `MP_STATE_ADDR + 0xB00`) and `mpPlayerHalf(actor)` |
| `flare.cpp` | Lens flares fade out while split |
| `clipping.cpp` | Actors are clipped only if neither camera sees them; model detail by the nearer camera; view groups use both players' positions |
| `marioscreen.cpp` | Mario's own screen effects only in his player's half; screen box redone at draw time; `TDDraw::project2D` maps to the half |
| `waterfilter.cpp` | The underwater filter in player 2's half follows player 2's camera and centres on player 2 |
| `falloutfield.cpp` | The dark-matter void's scratch tiles are not cut off by player 2's scissor |
| `talk.cpp` | The talk balloon beak's on-screen test uses player 1's half |

## State: move into MpState when integrating
`MpSplitFix` (128 bytes). It sits at a placeholder past `MpState`, which `boot.cpp` does not clear, so the code checks values before using them. Moved into `MpState`, they start at zero, which is the right start for all of them.

| Field | Type | Used by | Meaning |
|---|---|---|---|
| `p2VolumeValid` | bool | clipping.cpp | `p2Volume` was built in this update (split active, player 2's camera valid) |
| `p2FarZ` | f32 | clipping.cpp | `MR::getFarZ()` when `p2Volume` was built (distance for clip level 0) |
| `p2Volume` | THex3f (96 bytes) | clipping.cpp | Player 2's viewing volume. Its far plane goes through the camera (distance 0) and each test moves it out |
| `p2WaterAlpha` | f32 | waterfilter.cpp | Player 2's underwater filter strength, 0..255, fading 20 per frame |
| `scissorOpened` | bool | falloutfield.cpp | The scissor was opened to the whole screen for the scratch tiles |
| `savedScissor[4]` | u32 | falloutfield.cpp | The half's scissor (`GXGetScissor`) to put back |

## Findings and fixes per item

### 1. Lens flares (BrightObj.cpp, LensFlare.cpp): off while split (fixed in draft)
How they work: `LensFlareDirector::movement` (update, player 1's view) checks the `LensFlareArea` at player 1's position, saves player 1's view and projection in `BrightCamInfo[token index]`, and places the flare models. Those are 2D models (ring, glow, glare lines) with one fade state, positioned in whole-screen coordinates (`0.5 w + 0.5 x w`). During `draw3D`, `BrightObj`/`BrightSun` draw spheres into EFB alpha with the view being drawn. `MR::setLensFlareDrawSyncToken` sets a draw-sync token, and the callback `GXPeekARGB`s 17 points per object at whole-screen positions computed from the saved view.

Split breaks it in three ways. The spheres are drawn with the half's view but peeked through player 1's whole-screen mapping. The flare's screen centre and radius are the whole screen's. The flare models are 2D and placed in whole-screen coordinates, and in 60 fps mode they are drawn once over both halves (`drawHalf = -1` in the HUD pass); the glare lines cross the whole screen.

A correct per-half flare needs a second set of models and fade state, read-back results per half for up to 16 bright objects (the `BrightInfo` 3-slot ring buffer would mix halves), and per-half clipping of the 2D model pass. That is too invasive, so the flare is off while split. `flare.cpp` makes `checkArea` return 0 while split. The flare fades out over 20 frames, exactly as when player 1 leaves the area, and comes back in cutscenes or whenever the screen is whole. The sun model and bright objects still draw.

The peeks keep running, harmlessly: their results are only read when the area is non-zero. A "player 1's half only" alternative would need about six hooks: the BrightObj `calcScreenPosition` at 0x801BA64C, skipping the token on half 1, the `getScreenWidth` in `controlFlare`, the ring scale, and hiding or scissoring the three models on player 2's passes. It is not worth it while the HUD pass is not per half.

### 2. Talk balloons (TalkDirector.cpp, TalkBalloon.cpp): works; beak test fixed in draft
- `TalkPeekZ` (GXPeekZ at the balloon position, then `invProject` into `_14`): **nothing in the game reads the result.** Verified: the only readers of `TalkDirector::mPeekZ` (+0x2C) are `updateMessage` (writes `mScreenPos`) and `MR::setTalkDirectorDrawSyncToken`. Every `getSceneObj(0x19)` site in the binary was scanned for a following `+0x2C` load, and the TalkDirector code range was scanned for loads of it. So the peek has no visible effect, split or not. split.cpp already skips it on the 60 fps second pass. It could be skipped altogether.
- Placement: `TalkMessageCtrl::updateBalloonPos` uses `MR::calcScreenPosition` during the update (player 1's view), so screenpos.cpp already puts short balloons and the A button (`TalkState`) in player 1's half. Talking is player 1's.
- `TalkBalloonEvent::updateBeak` tested `0 <= x < MR::getScreenWidth()`, so a speaker just right of player 1's view kept the beak, pointing into player 2's half. `talk.cpp` uses the half width while split.
- Not fixed (story subagent's area): the big event balloon layout is centred on the whole screen and, in 60 fps mode, drawn once over both halves.

### 3. Mario's see-through forms (screen box): fixed in draft for 60 fps mode
- The "screen box" is used when `_A08` is 3 or 7 (`decideShadowMode`: swimming with the actor's camera in water, near the surface). `calcScreenBoxRange` runs in `MarioActor::calcAnim` (0x802B3014), using `MR::calcScreenPosition` with the view in the CameraContext. `captureScreenBox` and `writeBackScreenBox` run in `drawReflectModel` (DrawType 0x24, `drawIndirect`, inside `draw3D`).
- 30 fps mode: calcAnim already has the next half's view (split.cpp swaps before calcAnim), so the box is in the half being drawn. Works.
- 60 fps mode: one calcAnim with player 1's view, then two passes. In player 2's pass the box was in player 1's half: the copy-clear touched player 1's half and the write-back quad was scissored away, so there was no see-through blend in player 2's half. `marioscreen.cpp` recomputes the box just before the copy, with the view being drawn, and cuts it to the half being drawn, keeping it even-aligned (the half edge `fbWidth/2` is even).
- Cosmetic, not fixed: an actor's `_A08` comes from its own camera, so the effect also shows on that actor in the other player's half.

### 4. Cold-water wobble and the underwater filter
- `drawColdWaterDamage` and `drawRasterScroll` copy full-width 4-row strips from the EFB and redraw them shifted, with `TDDraw::setup(…, 2)`, which is orthographic over the whole screen and scissored to the half. They are correct per half. But both MarioActors draw in every half, so one player's wobble also showed in the other player's half. Fixed: each draws only in its own player's half (`isOtherHalf`). The raster scroll comes only from `MR::setRasterScroll` (the Boo race), which targets player 1.
- The same applies to `drawScreenBlend` (DrawType CenterScreenBlur): the speed blur (`MarioSwim`, `MarioFoo` (Red Star), `MarioFpView`, or `_1C6`) and the damage or cold-water flash (`_BC4`). Fixed: the flash shows in its own player's half only, and the blur in player 1's half only. The blur's downscaled screen copy is drawn at the EFB's left edge below the picture (scissor box offset), and player 2's half scissor cuts it off, so player 2 gets no speed blur (documented limitation). The Bee wall-walk shading in the same function is world-placed and still draws everywhere.
- `WaterCameraFilter`: the capture and the quad already suit a half, and the ripple centre (`MR::calcScreenPosition` of the player centre) is in the half of the view being drawn. Two problems remained. The filter's on/off and fade follow player 1's camera (`MR::isCameraInWater`), so player 2's half got the filter whenever player 1's camera was underwater and never when only player 2's was. And in player 2's half the ripple centred on player 1. Fixed (`waterfilter.cpp`): player 1's half and the whole screen are unchanged. Player 2's half fades by whether player 2's camera is in water (`MR::isInWater` at player 2's camera position, from `p2View`, the same test `WaterAreaHolder` uses) and centres on player 2 (`_2A0`, what `MR::getPlayerCenterPos` returns for player 1). The tint stays the game's (from player 1's camera depth). The ripple turns when only player 2's camera is in water.

### 5. Other whole-screen code found
Fixed in draft:
- **FallOutFieldDraw** (Matter Splatter `DarkRoomGalaxy`, Bowser's Dark Matter Plant `KoopaBattleVs2Galaxy`, the dark room zone in Ghostly Galaxy `PhantomGalaxy`): alpha-only scratch tiles in the EFB's top-left corner (`ImageEffectLocalUtil::drawTexture` and `blurTexture` into 1/4 and 1/16 tiles) were cut off by player 2's half scissor, so player 2's edge glow came from stale alpha. Fixed: in player 2's half the scissor covers the whole screen from the first scratch tile until `setUpEdgeAndClearAlpha`.
- **`TDDraw::project2D`** (Mario's dark-mask dissolve, Bee wall-walk shading, shell search light) used the GX viewport in effect, which is the whole screen when a 2D projection is loaded (`drawDarkMask` loads one first). Fixed: while a half is drawn, it maps through that half's viewport.

Checked, fine with the current rules (2D orthographic whole-screen viewport scissored to the half, or calcScreenPosition through screenpos.cpp):
- DrawUtil: `clearZBuffer`, `clearAlphaBuffer`, `fillScreen*`, `fillSilhouetteColor`, `drawInitFor2DModel`, `J2DOrthoGraphSimple`. ClipFieldFillDraw. ParticleDrawExecutor::draw2D. CaptureScreenDirector / ScreenPreserver captures (whole EFB).
- calcScreenPosition users placing player-1 UI (CollectCounter, OneUpBoard, MeterLayout, SubMeterLayout, SuddenDeathMeter, GalaxyNamePlate, StarPointerLayout, Karikari, Petari, Butterfly, TicoFat, GCapture, AstroDomeBlueStar, SkeletalFishGuard): they land in player 1's half. Player 2 has no equivalents (HUD work, not split).
- `J3DModelX` screen texture (display list 6: texture coordinates from normals, not screen positions). CameraShaker, WPadPointer and StarPointerController: pointer and shake units, not the picture.
- Image effects (Bloom, DepthOfField, ScreenBlurEffect, ImageEffectLocalUtil): off while split (split.cpp). Movies, Odh, Overwrite, GalaxyMapController: not gameplay.

Found, not fixed:
- `NormalMapBase::indirectCapture` (`SimpleNormalMapObj`) draws and copies a scratch texture at the EFB's top-left corner during the 3D pass, so player 2's half would cut it off (same fix as FallOutFieldDraw). No stage file names `SimpleNormalMapObj` or `NormalMapTestObj` (only `ObjNameTable`), so it is probably unused.
- `StarPointerPeekZ::setDrawSyncToken` stores `GXGetViewportv` for the pointer's `invProject`. That is screenpos.cpp's domain, already verified there.
- For the coordinator to check: the collision-shadow texture pass "in the EFB's top-right corner" in 30 fps mode. On player 1's frames it draws into player 2's half, which is not redrawn that frame. If that corner is inside the visible 456 lines, it would flash in player 2's half at 30 Hz. Look at the top-right corner of player 2's half on player 1's frames.

### 6. Clipping (coordinator's request): fixed in draft
- How it works: `ClippingDirector::movement` (MovementType_ClippingDirector, update, player 1's view) calls `ClippingJudge::movement`. That builds `mFrustum` (far plane at `MR::getFarZ()`) and `mClipFrustums[1..7]` (60/50/40/30/20/10/5 thousand units) with `calcViewingVolume`, from `MR::getCameraViewMtx()`, `MR::getAspect()` (halved while split, split.cpp), `MR::getFovy()`, and near 500 (100 in first person). Then `ClippingActorHolder::movement` runs `ViewGroupCtrl::update` and `judgeClipping` for each actor: a sphere test against the actor's far-clip level, or against the far plane if player 1 is in the actor's view-group cube. A clipped actor gets `startClipped()` (no movement, no draw). Objects also call `MR::isJudgedToClipFrustum` / `100m` / `300m` directly.
- Every frustum test in the game goes through the two `ClippingJudge::isJudgedToClipFrustum` overloads (all callers of `mayIntersectBall3` were checked: only those two and the judge itself).
- Fix: `ClippingJudge::movement` also builds player 2's volume. It puts player 2's view in the CameraContext with `mpUsePlayer2View`, calls the game's own `calcViewingVolume` with far 0, and puts player 1's view back. This is skipped if player 2's view is already set. Both tests then return "clipped" only if player 2's volume also misses the sphere (far plane moved out to the level's distance). Only while `split.active`.
- `LodCtrl::calcDistanceToCamera`: the camera-Z distance is the nearer of the two cameras (from `p1View` or `p2View`, whichever the CameraContext does not hold). The by-player distance already uses the nearer player (targeting.cpp hooks `MR::calcDistanceToPlayer`).
- View groups (`ViewGroupCtrlCube`, in 98 stage files): while split, player 2's cubes also turn far clipping off and force detail for their group (more detail wins), and a group is hidden only if both players are in cubes that hide it.

## Hooks
All addresses are US (RMGE01). Each was verified three ways: the symbol in `Petari/config/RMGE01/symbols.txt`; `powerpc-eabi-objdump -d` of `Petari/build/RMGE01/main.elf` (the instruction and its surroundings, as described); and the word at that address in `build/main.orig.dol`, which matches the ELF. None of these addresses is hooked in `src/` (checked against all 72 `km*` lines at 10:15).

| File | Address | Kind | What is there (original word) | Replacement |
|---|---|---|---|---|
| flare.cpp | 0x80369D10 | kmCall | `LensFlareDirector::movement`+0x18: `bl checkArea` (0x80369E94), `48000185`. r3 = director; the result goes to `checkBrightObj` and `controlFlare` | `flareArea` |
| clipping.cpp | 0x8015FD74 | kmBranch | `ClippingJudge::isJudgedToClipFrustum(const TVec3f&, f32)` (0x2C bytes: `!mFrustum.mayIntersectBall3`), `9421FFF0` | `isJudgedToClip` (r3 judge, r4 centre, f1 radius) |
| clipping.cpp | 0x8015FDA0 | kmBranch | `isJudgedToClipFrustum(const TVec3f&, f32, s32)` (0x50: level 0 = `mFrustum`, else `mClipFrustums[level]` at +0x6C + 0x60·level), `9421FFF0` | `isJudgedToClipLevel` (+ r5 level) |
| clipping.cpp | 0x8015FCFC | kmBranch | `ClippingJudge::movement` (0x78: `calcViewingVolume(&mFrustum, getFarZ())`, then levels 1..7 with `mClipDistances` at +0x36C), `9421FFE0` | `updateJudge` |
| clipping.cpp | 0x80166C6C | kmBranch | `LodCtrl::calcDistanceToCamera` (0x20: `_1B` ? tail call `calcCameraDistanceZ(mActor->mPosition)` : `calcDistanceToPlayer(mActor)`), `8803001B` | `lodDistance` |
| clipping.cpp | 0x8015E8C0 | kmCall | `ClippingActorHolder::movement`+0x1C: `bl ViewGroupCtrl::update` (0x8016FFF4), r3 = `mViewGroupCtrl` (+0x20), `48011735`; the only caller | `updateViewGroups` |
| marioscreen.cpp | 0x802B7030 | kmCall | `drawReflectModel`+0x74: `bl captureScreenBox` (0x802C12E4), r3 = actor, `4800A2B5`; the only caller | `captureScreenBox` |
| marioscreen.cpp | 0x802B6DE8 | kmCall | `drawIndirect`+0x34: `bl drawColdWaterDamage` (0x802C2AF4), `4800BD0D` | `drawColdWaterDamage` |
| marioscreen.cpp | 0x802B6E08 | kmCall | `drawIndirect`+0x54: `bl drawRasterScroll` (0x802C2F10), f1 amplitude, r4 period (lha), f2 wavelength, `4800C109` | `drawRasterScroll` |
| marioscreen.cpp | 0x802C2330 | kmBranch + trampoline | `MarioActor::drawScreenBlend` first instruction `stwu r1,-176(r1)` (`9421FF50`); the trampoline replays it and jumps to +4 | `drawScreenBlend` |
| marioscreen.cpp | 0x80402C0C | kmCall | `TDDraw::project2D(TVec3f*, const TVec3f&)`+0x28: `bl GXGetViewportv`, `480BB855` (the TVec2f overload calls this one) | `project2DViewport` |
| waterfilter.cpp | 0x805C6214 | kmWritePointer | `__vt__17WaterCameraFilter` slot holding `control` (0x8038F9C4); the only reference to it in the DOL | `controlFilter` (calls the game's non-virtually) |
| waterfilter.cpp | 0x805C61E4 | kmWritePointer | same vtable, slot holding `draw` (0x8038FAE4); the only reference | `drawWaterFilter` |
| falloutfield.cpp | 0x801D9264 | kmCall | `FallOutFieldDraw::draw`+0x1E4: first `bl ImageEffectLocalUtil::drawTexture` (0x8036403C; screen alpha texture 2, 2 divisions, tile 0, 255, type 0), `4818ADD9` | `drawFirstTile` |
| falloutfield.cpp | 0x801D9328 | kmCall | `FallOutFieldDraw::draw`+0x2A8: `bl setUpEdgeAndClearAlpha` (0x801D8EC0), `4BFFFB99` | `setUpEdge` |
| talk.cpp | 0x8029D750 | kmCall | `TalkBalloonEvent::updateBeak`+0x50: `bl MR::getScreenWidth`, `481593F5` | `beakScreenWidth` |

Interactions with `src/` (not conflicts, but dependencies):
- falloutfield.cpp calls `GXSetScissor`+4 (0x804BE4B4) through its own trampoline (`lwz r8,0x2500(r2)`, `81022500`, as split.cpp's `GXSetScissorOriginal`), to set a scissor split.cpp does not clip. When integrating, it could share split.cpp's trampoline.
- marioscreen.cpp's `project2DViewport` reads `split.viewport` / `screenViewport` (written by split.cpp's `splitViewport`).
- clipping.cpp calls `mpUsePlayer2View` / `mpUsePlayer1View` (split.cpp) during the update, as player2.cpp does around player 2's movement.
- split.cpp already hooks `MR::setLensFlareDrawSyncToken` (0x8036A34C) and `MR::setTalkDirectorDrawSyncToken` (0x8029FBF0). These drafts do not touch them.
- Other subagents: work/areas may also want `LensFlareDirector::checkArea` (it uses player 1's position), `WaterAreaHolder`, or `ViewGroupCtrl` (player 1's position). Check for double hooks at 0x80369D10, 0x8015E8C0 and the WaterCameraFilter vtable.

## Risks
- **Clipping**: more actors stay unclipped while the players are apart, which means more CPU (movement) and GPU (draw) work per frame on a real Wii; measure frame time (work/wii). Objects that use `MR::isJudgedToClipFrustum` for off-screen behaviour (BasaBasa, Gesso, Meramera respawn, SpaceShipStep, Rock, HomingKiller…) now count "on either screen" as on screen, which is intended. Player 2's volume is one frame old (`p2View` from the last calcAnim). The CameraContext view is swapped twice per update. Any side effect of `CameraContext::setViewMtx` beyond the matrices would show up here, but split.cpp already does the same swap every frame.
- **View groups**: a group player 1's cube hides is shown when player 2 is not in a hiding cube, in both halves (one model state for both). If a level hides a group for looks rather than speed, player 1's half could show it. Watch for this in the sweep.
- **drawScreenBlend**: `mMario->_97C`, `_1C6` and `_BC4` are cleared for the duration of the game's function and restored right after (draw thread only; nothing else runs in between). Player 2 has no speed blur.
- **Water filter**: player 2's tint uses player 1's camera depth. With no image effects while split, there is no underwater bloom in either half. The ripple texture spans the whole screen, so it is twice as large relative to a half (same as player 1's half today).
- **FallOutFieldDraw**: player 2's pass writes alpha (never colour) into the left half's top-left tiles. That is invisible: the XFB copy is RGB, and player 1's half is finished (60 fps) or redrawn before it is shown again (30 fps). It would matter only if a later pass blended with destination alpha there. The 2D HUD pass does not, as far as I can see.
- **Flare off**: a visible difference from single player while split, in the stage files with a `LensFlareArea`: AstroGalaxy, AstroDome, EggStarGalaxy, HeavensDoorGalaxy, BreakDownPlanetGalaxy, OceanFloaterLandGalaxy, OceanPhantomCaveGalaxy, PhantomGalaxy, SandClockGalaxy, StarDustGalaxy, TriLegLV1Galaxy.

## Harness tests (main session, when Dolphin is free)
All with `-D MP_DEBUG`, both split modes (`MP_DEBUG_SPLIT=1` and `=2`), and frames from `Dump/Frames` (contact sheet: `scripts/frames.py`). In 30 fps mode, frames alternate halves; check both parities.

1. **Lens flare** (`MP_DEBUG_STAGE=EggStarGalaxy`, scenario 1; Good Egg has `LensFlareArea` and `BrightSun`, as does Gateway `HeavensDoorGalaxy`). Baseline with `MP_DEBUG_SPLIT=0`: during or after landing, find frames with the ring or glow when the camera faces the sun. Split: no ring, glow or glare lines in either half once the split starts (about 20 frames of fade-out after the fly-in's event camera ends). During the fly-in (split off) the flare may still show.
2. **Clipping** (Good Egg, scenario 1): add a debug step that puts player 2 about 3000 units behind player 1's camera, for example at a coin or a Goomba found from its init (as MP_DEBUG_TRAVEL records launch stars), then logs `MR::isClipped` for actors within 1500 units of player 2 for 60 frames. Expect 0 clipped with split on, and some clipped with `MP_DEBUG_SPLIT=0`. Frames: player 2's half shows those objects, and Goombas move between frames.
3. **View groups**: same stage; log `ViewGroupCtrl::mViewGroupData[i]._0.._4` once a second with player 2 parked inside a `ViewGroupCtrlCube` that player 1 is not in. Expect `_0` set for that group.
4. **Screen box, 60 fps** (`HeavenlyBeachGalaxy`, scenario 1, `MP_DEBUG_SPLIT=2`): put both players in the bowl's water just under the surface, with player 2's camera underwater (drop player 2 in and wait). In player 2's half, the swimmer near the surface should look the same as in player 1's half (the blended patch around the model), with no dark or untouched patch in player 1's half at the mirrored spot.
5. **Cold-water wobble and flash**: debug step setting `player2->mMario->_1C._3 = 1` (wobble) and `player2->_BC4 = 16` (flash) every frame for 120 frames, then the same on player 1. Expect the shifted rows and the blue flash only in the right half (then only the left). Freezing-water stages (a water area with Obj_arg1 = 1) work too, if one is reachable.
6. **Underwater filter** (Beach Bowl): player 2 dropped deep into the water, player 1 on the beach. Expect the blue tint and warped picture in the right half only, the ripple turning around player 2, and fading in over about 13 frames. Then swap: player 1 underwater and player 2 on land gives the filter in the left half only.
7. **Dark matter void** (`DarkRoomGalaxy`, Matter Splatter, scenario 1): both halves show the void with glowing edges around the splats. Compare player 2's half edges with player 1's: no edge glow copied from the other half, and no edges missing. The existing sweep sheet (`build/sweep/DarkRoomGalaxy/sheet.png`) only shows the starting platform without the void, so the players need to be moved forward to the splat area (or use `KoopaBattleVs2Galaxy`).
8. **Talk beak** (Good Egg or the Observatory, a Luma or Toad with a long talk and no camera change): turn player 1's camera so the speaker is just right of the left half. The beak should hide.
9. **Regression, split off** (`MP_DEBUG_SPLIT=0`): runs 1, 4, 6 and 7 look as in the unmodified game (every hook falls through to the game's code when `split.active` is false).
