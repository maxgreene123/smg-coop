# Player 2 shoots and collects star bits with Wii Remote 2 (sandbox `pointer`)

## How the game does it

- Two `StarPieceShooter`s (`StarPieceDirector::mStarPieceShooters[2]`), one per Wii Remote (`_A0` = channel). Each frame `control()` runs `tryShoot()`: pointer in screen and valid, star bits > 0, B. The goal (`calcShootGoalUsingPointingDepth`) is `MR::getStarPointerWorldPosUsingDepth(channel)` (the world point under the pointer, from the depth read back from the drawn picture), clamped by the distance from `MR::getPlayerPos()`, gravity `MR::getPlayerGravity()`. `shoot()` throws a dead `StarPiece` from `calcPosCameraShoot(channel)` (the camera's position, 300 to the right for channel 0, to the left for channel 1), checked against walls along the ray from `MR::getCamPos()`. The thrown bit (`StarPiece::exeThrow`) takes the player's gravity on its first frame and turns collisions on once it passes the player's depth from the camera (`getCamPos`, `getCamZdir`, `getPlayerCenterPos`).
- Collecting: every loose `StarPiece` runs `tryGotJudge()`: within 15000 of `MR::getPlayerCenterPos()`, `MR::isStarPointerPointing1Por2P` (either pointer, through the pointer's one camera copy) → `goToPlayer()` → nerve `ToTarget` (flies to `getPlayerCenterPos`, `touchPlayer()` on arrival: count +1) → `ToPlayerEnd` (shrinks into `getPlayerCenterPos`).
- Depth: `MR::setStarPointerDrawSyncToken` (in `GameScene::draw3D`) issues one draw-sync token; its interrupt callback (`StarPointerPeekZ::drawSyncCallback`) does `GXPeekZ` under both pointers. The next `StarPointerDirector::update` turns (x, y, z) into `mWorldPos` with the pointer's camera copy's view and the projection and viewport captured when the token was issued.

So today Wii Remote 2 is the co-star: shooter 1 aims through player 1's camera, from player 1's camera, around Mario; collected bits fly to Mario and only bits near Mario count; its depth is read after the half Wii Remote 1's pointer is in.

## Design

### 1. Depth per pointer (screenpos.cpp)

- Token per half: the star pointer's draw-sync range (`DrawSyncManager::mTokenRanges[2]`, the only low range, one token) is widened to three tokens: base = whole screen (both pointers), base+1 = after half 0, base+2 = after half 1. `setStarPointerDrawSyncToken` (already hooked) while split: issues base+1+drawHalf after a half is drawn, only if a pointer that is in the screen is in that half (60 fps: one token a frame when both pointers are in one half, as now; two when they are in different halves; 30 fps: at most one, as now). It saves the projection and viewport of that half (`MpState::pointerProj/pointerViewport[half]`).
- Callback (vtable entry of `StarPointerPeekZ::drawSyncCallback`): the token says the half; a pointer not in that half is hidden from the game's callback for that call (its info pointer swapped for an off-screen one), so only the pointers in the half just drawn are read. Records per pointer which token read it (`pointerReadHalf`). The half comes from the token, not from CPU state, because the GPU reaches a token while the CPU already builds the next half.
- World position (call of `StarPointerController::movement` in `StarPointerDirector::update`): a pointer read after a half gets that half's projection and viewport and that half's view (player 2's view for half 1, player 1's for half 0) for `invProject` (and its view distance, used by pointing tests against the depth), then the pointer camera copy is put back.

Per frame on a real Wii: one more `GXSetDrawSync` + `DrawSyncManager::pushBreakPoint` (a `GXFlush` and a message to its thread) and one more draw-sync interrupt with one `GXPeekZ` (one EFB Z read), only in 60 fps split with the two pointers in different halves. The second token's GX breakpoint stalls the GPU only until the first token's interrupt has run (microseconds). No CPU wait on the GPU is added.

### 2. Shooting (starbits.cpp)

- Shooter 1's `control` (vtable entry) while player 2 plays and Wii Remote 2's pointer is in player 2's half: CameraContext holds player 2's view (`mpUsePlayer2View`: `getCamPos` etc. and `calcWorldPositionFromScreen` are player 2's camera and half), MarioHolder holds player 2 (`mpEnterPlayer2`) with `p2Context` cleared (Wii Remotes not swapped: the shooter reads channel 1 itself). So the goal is the depth point under Wii Remote 2 in player 2's view, clamped around player 2, with player 2's gravity; the bit starts at player 2's camera (as player 1's start at player 1's camera); the charge effect is at player 2. The bit thrown in that frame (the director's first dead piece, picked before) is marked (`StarPiece::_A4`, written by the throw only and never read: a NaN pattern).
- `StarPiece` Throw nerve (execute, 8-byte function): a marked bit runs `exeThrow` with player 2's view and player 2 as the player (gravity, "passed the player" test for collisions).
- Wii Remote 2's pointer in player 1's half: unchanged (the co-star's shot through player 1's camera, around Mario). Wii Remote 1: unchanged.

### 3. Collecting (starbits.cpp, costar.cpp)

- `StarPiece::tryGotJudge` replaced: Wii Remote 1's pointer (as `isStarPointerPointing1P`) for a bit within 15000 of player 1 → to player 1; else Wii Remote 2's pointer through the camera of the half it is in (`mpPlayer2Pointing`, touch off as the game's) for a bit within 15000 of player 2 → to player 2. Without player 2 in play: the game's own (either pointer, to player 1).
- A bit going to player 2 is marked by `mTargetSensor` = player 2's body sensor (unused for bits going to a player; a spin by player 2 already sets it to player 2's sensor). Nerves `ToTarget` and `ToPlayerEnd` (execute) of a marked bit run with player 2 as the player (it flies to player 2, `touchPlayer` there). A bit player 2 touches directly (`receiveOtherMsg`'s `touchPlayer`, in player 2's message scope) is marked too, so it shrinks into player 2, not player 1.
- `mpPlayer2Pointing` swaps the pointer camera only when Wii Remote 2's half differs from Wii Remote 1's.

### 4. Feeding (giftToTarget)

Not done by the agent. The Hungry Lumas read Wii Remote 1's pointer and B (`TicoFat`: `MR::isStarPointerPointing(this, 0, ...)`, `isStarPointerPointing1PWithoutCheckZ`, `testCorePadButtonB(0)`), and `StarPieceDirector::giftToTarget` starts the bit from player 1's camera (`calcPosCameraShoot(0)`). The main session added it after the merge (commit f3c50dc, 2026-12-06): `TicoFat::updatePointing`'s two pointer questions (0x802908B4, 0x802908CC), `TicoFat::control`'s B test (0x8028FD7C) and the gift's start in `TicoFat::shootStarPiece` and `TicoGalaxy::shootStarPiece` (0x80290270, 0x80291BA8) take Wii Remote 2 through player 2's half (`MpState::feedPlayer2`).

### 5. A Hungry Luma's meter, counter and pointer guidance (2026-12-18, 2026-12-21)

How the game does it: `TicoFat::control` calls `updateGuidance`, which asks for Wii Remote 1's pointer guidance through `StarPointerGuidance::request1PGuidance`. `checkRequest1P` then shows the request's text ("Aim at the Luma and press B") while Wii Remote 1 points at the screen, and Wii Remote 1's "point at the screen" frame while it does not. The guidance is one layout, centred on the screen, across the split line.

Whose Luma it is (`lumaOfPlayer2`, starbits.cpp):
- The meter and its counter go to the feeder: when this Luma is the one a Wii Remote pointed at last (`MpState::feedLuma`), that Wii Remote's player; else the nearer player (by the Luma's own "near", its talk's: player 2 is near and player 1 is not, or both are and player 2 is nearer). The meter follows the feeder's pointer (`FullnessMeter::control`'s `li r3, 0`, 0x803571C0); the counter is drawn in the feeder's half (`banner.cpp`). Since 2026-12-18.
- The pointer guidance goes to the player the game's rule picks now: the Wii Remote that was on the Luma within its last 4 frames (its "pointed" counter, `_178`), else the nearer player. Not the last feeder: by the last feeder, a Luma player 2 had fed kept its guidance player 2's after player 2 left and player 1 came, until Wii Remote 1 pointed at it. Since 2026-12-21.

Player 2's guidance (2026-12-21; before, it was only Wii Remote 2's "2P" frame, with no text):
- `kmCall(0x8028FCC8)`, `TicoFat::control`'s call of `updateGuidance`: sets `MpState::guidanceAsk2` for the call when the guidance is player 2's.
- `kmBranch(0x80386AD0)`, `request1PGuidance`, written out with the request's player: a request of player 2's is Wii Remote 2's. While Wii Remote 2 points off the screen it is the game's own request for Wii Remote 2 (its "2P" frame); while it points at the screen it is the request with its text. `MpState::guidanceNew` collects the players whose requests carried the text since the guidance last looked (player 1: with Wii Remote 1 on the screen; player 2: always, as above), and `guidanceBy` holds those of its last look (2026-12-22; one flag for the last request's player before).
- `kmCall(0x803866B4)`, `checkRequest1P`'s `MR::isStarPointerInScreen(0)`: a request of player 2's counts as on the screen (it is made only while Wii Remote 2 points there), so it shows the text, never Wii Remote 1's frame or its sound. This call comes once a frame while a request runs: `guidanceNew` becomes `guidanceBy` here.
- Player 2's cannon (2026-12-22): `cannon.cpp`'s `requestGuidance` makes the cannon's own request (`MR::requestMarioLauncherGuidance`, "Aim with the pointer and press A") with `guidanceAsk2` set, beside Wii Remote 2's "2P" request it made before.

Drawing (`cannon.cpp`, `drawGuidance`, for cannons and Lumas alike): while split each part goes to its player's half: Wii Remote 1's frame to player 1's, the "2P" frame to player 2's, the text to the halves of `guidanceBy`'s players (player 1's when it names nobody). With both players in cannons and both pointers on the screen the text shows in each half (before 2026-12-22 a cannon's text was player 1's alone). With parts of both players up at once (two cannons, or player 1 feeding) the layout is drawn once in each half, each time with the other player's parts hidden; before 2026-12-21 the whole layout went to player 1's half. With the split off or one picture ("When close: One screen") it is drawn over the whole screen.

Tests: `f-feed2`, `f-feed1` (`feed t=1400 layouts: ... text 1 drawn in half 1 ... text of player 2`, and half 0 for player 1), `f-feed2-off` (nobody points, player 1 is nearer: player 1's frame), `f-feed2-off-away` (player 2 alone near: the "2P" frame in player 2's half), `f-feed*-split0`, `f-feed*-one`, `f-feed*-30`; for cannons `v-guide2`, `v-guide-two`. Commands: [test-recipes.md](../test-recipes.md). Pictures of the two-cannon test: `build/session12/v-guide-two-f1550.png` (each player's frame in their half), `-f1650.png` (the text in each half).

## Hooks

| Address | Kind | Replaces |
|---|---|---|
| 0x803FCC94 | kmBranch (exists) | `MR::setStarPointerDrawSyncToken`: per-half token |
| 0x805C5364 | kmWritePointer | `StarPointerPeekZ` vtable: `drawSyncCallback` |
| 0x803856C0 | kmCall | `StarPointerDirector::update`'s call of `StarPointerController::movement` |
| 0x8023F854 | kmBranch | `StarPiece::tryGotJudge` |
| 0x8023FE48 | kmCall | `StarPiece::receiveOtherMsg`'s call of `touchPlayer` |
| 0x802405B4 | kmBranch | `NrvStarPiece::HostTypeNrvToTarget::execute` |
| 0x802405A4 | kmBranch | `NrvStarPiece::HostTypeNrvToPlayerEnd::execute` |
| 0x8024059C | kmBranch | `NrvStarPiece::HostTypeNrvThrow::execute` |
| 0x8058F518 | kmWritePointer | `StarPieceShooter` vtable: `control` |

The three nerve execute functions are `lwz r3,0(r4); b StarPiece::exeX`: the hook replaces the first instruction, and the replacement calls execute+4 (the remaining `b exeX`) with the bit in r3 to run the original.

No `LiveActor::movement` fast-path change needed: the star bit and shooter hooks are below it.

## Test (`-D MP_DEBUG_STARBITS`, src/debug/debug_starbits.cpp)

EggStarGalaxy. Star bits given; players put apart; Wii Remote 2's pointer on a point in front of player 2 in player 2's half, B held: shots logged with start and goal; then a bit placed near player 2 (far from player 1), Wii Remote 2's pointer on it: count +1, bit flies to player 2; controls with Wii Remote 1 in each half.
