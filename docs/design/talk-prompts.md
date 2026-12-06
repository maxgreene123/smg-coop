# Two "A" talk prompts (talk.cpp)

## How the game does it (one player)

- Every character's `TalkMessageCtrl` calls `TalkDirector::request` each frame
  (`MR::tryTalkNearPlayer`: `request`, then `start` if it said yes).
- `request`: if the character is within its talk distance of "the player" and
  nearer than the frame's best so far, it becomes `_40`. The director's
  `updateMessage` (its movement) rolls `_40` -> `_3C` -> `mMsgCtrl`. In Wait,
  the request of the character that is `mMsgCtrl` sets up its `TalkState`
  (`initState`) and goes to Prep.
- Prep (`exePrep`): `mTalkState->prep(mMsgCtrl)`. For a normal talk
  (`TalkStateNormal`) that places the one `IconAButton` ("A Talk") above the
  player's head (`updateButton`: `MR::getPlayerCenterPos` and the camera) and
  opens it while the player may talk (`TalkSupportPlayerWatcher`: on the
  ground, stick still...). A lost candidate (`prep` false) goes back to Wait.
- `test` / `start` accept only `mMsgCtrl`, in Prep, with A just pressed on
  Wii Remote 1 (`TalkStateNormal::test`).

talk.cpp already runs each request/test/start with the player nearer to the
character as "the player", and the director's movement (and so the prompt)
as the candidate's player, through that player's camera.

## Design: a second slot kept by the mod

1. **Per player, the nearest character offering a talk** (request hook).
   While player 2 is in play and no talk runs, each non-forced, non-short
   request is also noted for the player it runs as (the nearer player):
   `TalkMessageCtrl::isNearPlayer(mTalkDistance)` as that player (the same
   test `request` makes), nearest kept in `MpState::talkNext[player]`.
2. **The other slot** (director movement hook, once a frame, after the
   game's movement). The director's candidate (`mTalkState->_04` in Prep,
   else `_3C`) belongs to one player; the other player's noted character,
   if it is a different one, is `MpState::talkOther` (player
   `talkOtherPlayer`). `talkNext` is cleared for the next frame.
3. **Second prompt**: a second `IconAButton`, made by the mod right after the
   game's own, in `TalkDirector::init` (vtable hook): same layout, connected
   the same way (`connectToSceneTalkLayout`). Each frame, as the other
   player and through their half's camera, `TalkStateNormal::updateButton`
   places it (the game's own code, with the state's button pointer swapped
   to the mod's for the call), and it opens ("Talk" / "Read" for signs) or
   closes by the game's rule for the player (`isEnableTalkPlayerStateNormal`
   as that player). Killed at once when a talk starts; closed when there is
   no other slot.
4. **The other player's A press** (request hook, as that character's
   request comes, before the game's request runs): with the director idle,
   the character in `talkOther` and the other player's Wii Remote A just
   pressed (raw, `mpPadTrigger`), the director is switched to that
   character as `exePrep` would drop a lost candidate and `request` would
   take a new one: old state `prep(nullptr)` (closes the game's prompt and
   a compose balloon), old controller back to "none", `mMsgCtrl = _3C = _40
   = ctrl`, `mTalkState = initState(ctrl)`, nerve Prep. The game's request
   then answers yes, and the character's own `start` call tests A (as that
   player: their Wii Remote) and starts the talk: the start hook records
   whose it is, as before.
5. One conversation at a time is the game's: while one runs (`talkBusy`) no
   slot is kept, the prompt is gone, and the other player listens
   (cutscenes.cpp) or waits.
6. Found in testing: a short talk (the balloon a character shows by itself
   when a player comes near: type 1) put the director past Prep and counted
   as "busy", so player 1 standing at a penguin that keeps saying a short
   line blocked player 2's talk for good (all requests then ran as player
   1). Now `talkBusy` means a non-short talk (`isTalking`), and the other
   player's A press may also take the director from a running short talk:
   its balloon is closed (`clos`) and the talk ended (`termTalk`), as the
   game ends a short talk that lost its candidate. Only normal and compose
   talks (types 0 and 3, the ones with an A prompt) are noted for the slot:
   event talks (type 2, which start on their own) are left to the director.

## Cost

- Code: request/movement hooks grow; one new vtable hook
  (`TalkDirector::init`, `0x805A237C`). Target under 1.5 KB.
- Heap: one more `IconAButton` per stage that has characters (its
  `LayoutManager`, panes, text box buffer, nerve). Measured with a debug
  log of free heap around its creation.
- `MpState`: two ctrl pointers + two floats + one pointer + the button
  pointer + one byte (about 28 bytes).

## Stale pointers

The button and slots belong to the stage's `TalkDirector`. They are set in
its init and only read from the director's own hooks (request, movement,
start), which never run before that init in a new stage. No reset needed in
player2.cpp.

## Test: `-D MP_DEBUG_TALK -D MP_DEBUG_TALK_WHO=3` (HeavenlyBeachGalaxy)

Honeyhive's start has no usable pair: its waiting bees have short talks,
its gatekeeper bees event talks (they start on their own), plus one sign.
Beach Bowl's beach has two penguins with normal talks 2115 apart.

- t=1150: character 1 and 2 = the normal/compose talkers nearest
  `MP_DEBUG_TALK_AT1_X/_Y/_Z` and `_AT2_X/_Y/_Z` (defaults: the two
  penguins), at least 800 apart.
- t=1200: player 1 put 150 units from character 1, player 2 150 from
  character 2.
- t=1250: log which player the director chose and the mod's other slot.
- Phase 1 from t=1260: the other slot's player presses A (every 50 frames)
  until their talk has run and ended. Phase 2, 60 frames later: the first
  player presses A until theirs has run and ended. Logs every 20 frames.
