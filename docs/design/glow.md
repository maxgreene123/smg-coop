# Glow per half, and the split line on ripples: design

Agent `glow`, 2026-12-06. Written before coding; "Result" notes at the end are added after testing.

## How the game's bloom works (Petari, checked against the disassembly)

Two bloom effects are used in play (screen blur and depth of field are the other two image effects).

**Normal bloom** (`BloomEffect`, `BloomArea`, the sea under water). Runs inside `GameScene::draw3D` (`SceneFunction::executeDrawImageEffect`, 0x80344350, called from draw3D at 0x8033EFEC):
1. `preDraw`: copy the whole EFB to `_24` (640x456 RGBA8, copy filter off), fill the screen black (`MR::fillScreen`, orthographic), back to the 3D projection. Then the "bloom models" (`DrawBufferType_BloomModel`, the sea's `OceanBowlBloomDrawer`, bloom particles, spider threads) are drawn with the camera onto the black.
2. `postDraw`: copy the whole EFB, 2x box filtered, to `_28` (320x228). Then with an orthographic whole-screen projection it works in tiles of a 4x4 (and 8x8) grid of the screen: tile 0 (top left, x 0..160) gets the downsampled picture, tile 2 (x 320..480) the threshold mask, tile 3 (x 480..640) the first blur, 8x8 tile 20 (x 320..400, y 114..171) the second blur, tile 7 (x 480..640, y 114..228) both blurs added; each is copied back to a texture. Finally `_24` is drawn over the whole screen (the picture restored, tiles and black gone) and the glow `_3C` is added over the whole screen.
   10 EFB copies per run, the full-screen RGBA8 one being the expensive one; one full-screen textured redraw; one full-screen additive draw.

**Simple bloom** (`BloomEffectSimple`, `SimpleBloomArea`; draw type ImageEffect, `draw` at 0x8034B110): copies tile 0 (top-left 160x114, RGB565) to `_20` to restore it later, copies the whole EFB 2x filtered, draws it into tile 0, thresholds it there, blurs it into 8x8 tile 0 (80x57), copies the glow, restores tile 0 from `_20`, adds the glow over the whole screen. 7 EFB copies, all small but the 2x-filtered whole-screen one; tile area restored from a copy, the rest of the picture untouched.

Which effect is on: `ImageEffectDirector::movement` (once per update): automatic, by the `ImageEffectArea` at player 1's position; or set by hand (the sea's `WaterAreaHolder::movement` turns normal bloom on with fixed values while player 1's camera is under water, if the stage's water uses bloom; bosses and cutscenes turn it on or off). One effect at a time, with a 15-frame fade (`ImageEffectBase::calcAnim`).

## What goes wrong per half

The mod's viewport rule makes orthographic passes whole-screen and clips the scissor to the half being drawn (`drawHalf`). Run inside each half's `draw3D` as it is:
- The tiles of normal bloom lie in both halves: in player 1's half the tiles at x >= 320 are scissored away, in player 2's half tile 0. The chain reads garbage.
- The restore and the glow, scissored to the half, are right for the half; but the black fill is scissored too, so the downsampled source holds the other half's finished picture (60 fps half 1, 30 fps both): bright parts of it would glow across the line.
- Without the scissor, the tiles would destroy the other half's finished picture (player 1's at 60 fps, the other player's last picture at 30 fps), and the glow would be added to the other half a second time.
- In 60 fps mode both halves' runs read textures copied earlier in the same frame by the other run: the GPU texture cache can serve stale lines on a real Wii (Dolphin does not show this). The game invalidates the texture cache once per frame.

## Design: one run per half, passes told apart

The effect runs once per half, where it already runs (inside that half's `draw3D`, with that half's camera for the bloom models). The passes get different scissors:

| Pass | Scissor |
|---|---|
| EFB copies (whole screen, tiles) | none applies to copies |
| Normal bloom's black fill (`preDraw`'s `MR::fillScreen`) | whole screen: the other half is black too, so it adds no glow |
| Bloom models | the half (unchanged) |
| Tile work (from the first tile draw on) | whole screen |
| Restore (`_24` over the screen; simple bloom's tile 0 from `_20`) | whole screen: the other half's picture comes back exactly as it was copied at the start of the run |
| Glow (the last additive draw) | the half |

Why the other half survives: normal bloom copies the whole EFB (RGBA8, copy filter off) before touching anything and draws it back 1:1 (point-exact texel centres, no blending, dither off), as the game does for its own picture every frame. Simple bloom only touches tile 0 and puts it back from its RGB565 copy, as it does in single player (the top-left corner of player 1's picture is quantised to RGB565 when player 2's half runs simple bloom; the game does the same to its own corner).

For simple bloom the source is the whole screen with the other half's picture in it: after the picture is drawn into tile 0, the other half's part of tile 0 (80x114) is drawn black, so nothing from the other half glows across the line. Normal bloom gets this from the whole-screen black fill.

Every image-effect EFB copy while split is followed by `GXInvalidateTexAll` (hook on `ImageEffectLocalUtil::capture`, which every effect's copy goes through): no stale texels from the other half's run, on a real Wii.

Same rules in 60 fps and 30 fps mode: at 30 fps each frame runs the effect once, for the half it draws, and the other half (the other player's last picture) is copied and put back. 60 fps runs it twice per frame.

### Which effect in which half

As built (the first draft below was cut for code size, see "Result"):
- Both halves show the game's effect (player 1's decision: player 1's area, bosses and cutscenes that set it by hand).
- Except the sea's bloom, in the two stages whose sea uses it (`WaterAreaHolder::mUseBloom`: Beach Bowl, Sea Slide): player 2's half shows normal bloom with the sea's values (255, 128, 40, 20) while player 2's camera is under water (`MpSplit::p2CameraInWater`), fading in and out over 15 frames like the game's, and not while only player 1's camera is. While it shows, the simple bloom (the area's) is hidden in that half. An override around player 2's half's `executeDrawImageEffect` (visibility, fade and values set for the call, put back after).
- Screen blur and depth of field stay off while split (whole-screen blurs); one still visible when the split starts is forced off at once, as before.

First draft, not built: player 2's half from the `ImageEffectArea` at player 2's position (with its values and its own fade). It cost about 800 bytes more; players are near each other almost always, and bloom areas cover whole sections. Left out: with the players in different bloom areas, player 2's half shows player 1's area's bloom.

Drawn back exactly: the game draws its copies back with linear filtering; the GPU's pixel centre is at 7/12 (Dolphin emulates it), so each redraw blends 1/12 of the neighbouring texel in. Once per frame on a fresh picture that is invisible; done to the other half's finished picture at every run it blurred and shifted that half frame by frame (30 fps: the undrawn half changed every frame, mean 1.0-1.4 per channel). While split the redraws (normal bloom's whole picture, simple bloom's tile 0) use nearest texels (the texture's sampler changed for the one draw and put back): the undrawn half now stays bit-identical (measured).

`-D MP_DEBUG_GLOW_OFF`: the old behaviour (no image effect while split), for A/B runs.

### Cost on a real Wii

- 30 fps mode: the same EFB copies and draws as single player (one run per frame), plus one black quad (simple bloom) and up to 10 texture-cache invalidations (a few BP writes each).
- 60 fps mode: two runs per frame. Normal bloom: 20 EFB copies per frame instead of 10, two of them full-screen RGBA8 (640x456, about 1.2 MB written each) and two 2x-filtered full-screen ones; two full-screen restore draws. Simple bloom: 14 copies (two 2x-filtered whole-screen reads, the rest at most 160x114). These run only while an effect is visible in a half. The 60 fps split already draws the scene twice; bloom stages (the Star Festival, the sea, Gusty Garden...) will be heavier. The Auto mode falls back to 30 fps on slow frames. To be measured with `-D MP_PROFILE` on a Wii.

### Risks

- EFB alpha: the black fill writes colour only? (`fillScreen` does not turn alpha update on; the game's state there has alpha update off). The other half's alpha is not read again before it is shown.
- A bloom model that draws outside the half's viewport: scissored to the half as before.
- Player 2's area values are applied directly (no 0.1-per-frame easing of the game's normal bloom values when moving between two bloom areas).

## Part 2: the split line on ripples

What refracts samples the screen capture (`CaptureScreenDirector`'s 640x456 RGB565 texture, copied inside each half's draw3D) up to a few pixels beside where it is drawn; at the split line it reaches the other half's part of the capture.

Today (60 fps, player 1's half only): before the capture, the last 32 columns of player 1's half are drawn mirrored into player 2's half, which is drawn over later.

New, for every half and both modes: after the game's capture, patch the capture texture itself.
1. `GXInvalidateTexAll` (the capture was just written; the texture may be cached from the other half's run).
2. Draw the half's 32 columns at the split line, mirrored, from the capture texture (nearest filtering) into a spare band of the EFB below the picture (rows 464..527: the EFB is 640x528, the picture 456 rows; `FullScreenBlur` uses the same band as scratch): the strip, 32x456, cut into 8 pieces of 32x64 side by side (256x64).
3. Copy each piece into the capture texture at the columns across the line (8 EFB copies of 32x64). An EFB copy writes the texture row by row with the stride `GXSetTexCopyDst` derives from the width: given the whole texture's width (640) and the address of the first 4x4 block of the piece, the copy writes exactly that sub-rectangle of the texture. The last piece is cut to the texture's height (456 = 7x64 + 8), nothing is written past its end.
4. `GXInvalidateTexAll` again, then the GX state the 3D pass needs back (as today).

The same patch is applied to the underwater filter's own screen copy (`WaterCameraFilter::draw`'s capture, and splitfx.cpp's player 2 version): its ripple warps the copy and drew a deep blue line along the split line in player 1's half (60 fps, both cameras under water), found while testing.

Nothing visible is drawn over: the band is below the picture, the copies only write the texture. The half's water near the line then samples its own picture mirrored.

Cost per capture: 1 draw of 8 small quads, 8 EFB copies of 32x64 (about 32 KB written in all), 2 texture-cache invalidations. 60 fps: twice per frame; 30 fps: once. Only while split.

Risks: Dolphin's "store EFB copies to texture only" has to merge these copies into the capture texture (its partial-update path). If Dolphin does not show it, testing with EFB copies to RAM (closer to the hardware) decides. On a real Wii the strided copy is the hardware's own behaviour (the stride register is all `GXSetTexCopyDst`'s width sets).

`-D MP_DEBUG_BAND_OFF` keeps its meaning: no patch (the old A/B switch).

## Result (2026-12-06)

- Both parts built and kept. Release code 0xa640 -> 0xaf40 (+2304 bytes; the player-2 bloom-area lookup was dropped to get there).
- Glow: per-half glow in 60 and 30 fps matches the no-split look (Star Festival lamps, the sea under water); the half not drawn at 30 fps stays bit-identical frame to frame; the sea's bloom follows each camera.
- Split line: blue/purple band gone in player 1's half (sea 60/30 fps, ice in Freezeflame: a 24-column band), player 2's half's first columns no longer take player 1's picture, the underwater filter's blue line gone. Frames and logs in `out/` (not merged).
