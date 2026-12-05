# Drafts

Written, compile-checked at the time, not merged, not tested in the game. Check against current `src/` before use: hook addresses, `MpState` fields, code size.

| File | What | Needs |
|---|---|---|
| `profile.cpp` | Frame timing shown in the pause menu (`-D MP_PROFILE`), for a real Wii | `MpProfile` struct in `MpState` (see the file and `docs/research/wii.md`) |
| `memwatch.cpp` | Free heap per stage, log only (`-D MP_DEBUG_MEMORY`) | Debug state fields; see `docs/research/wii.md` |
| `banner.cpp` | "Welcome to the Galaxy!" drawn once per half | See `docs/research/story.md` |

Compile-check a draft without touching the build: `python scripts/build.py --check build/check-draft --src drafts/FILE.cpp`.
