/* MP_DEBUG_LIBRARY (debug builds, with MP_DEBUG_STAGE=LibraryRoom and
 * MP_DEBUG_PROGRESS): Rosalina's storybook read with Wii Remote 2 (player 2
 * has no character in the Library: input.cpp, talk.cpp). f: system frames
 * since the Library was asked for. Wii Remote 1 presses nothing but the one
 * A that opens the book on its stand, which is Mario's.
 *   0  Rosalina reads (a chapter not read yet, with the progress): Wii
 *      Remote 2's A every 40 frames turns her pages and the book's
 *   1  Mario is free: put at the book, Wii Remote 1's A opens it
 *   2  the list of chapters: Wii Remote 2's B closes the book
 *   3  as 1
 *   4  the list again: Wii Remote 2's pointer on chapter 1 and its A
 *   5  Wii Remote 2's A turns the pages, to page 2: "test done: library"
 * Lines "library f=N: ..." for each step, and a page's number whenever it
 * changes.
 *
 * MP_DEBUG_RESULT (with MP_DEBUG_STORY=3): the result screens in the dome
 * after a star, put away with Wii Remote 2's A alone (every 40 frames; no
 * player 2 there either): "result f=N: the screens show", "gone", and "test
 * done: result".
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#if !defined(MP_DEBUG_LIBRARY) && !defined(MP_DEBUG_RESULT)
void mpDebugLibraryInput() {
}
#else
#include "Game/LiveActor/AllLiveActorGroup.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioHolder.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Util/DemoUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include <revolution/kpad.h>
#include <revolution/os.h>

#define STAR_RETURN_VTABLE 0x80563AD0  // __vt__21StarReturnDemoStarter
#define ROSETTA_READING_VTABLE 0x8059E970  // __vt__14RosettaReading
#define PICTURE_BOOK_VTABLE 0x80589370     // __vt__18RosettaPictureBook
#define NRV_OPEN_VTABLE 0x805C394C         // PictureBookLayoutNrvOpen
#define NRV_CONTENTS_VTABLE 0x805C393C     // PictureBookLayoutNrvContentsSelect: the list of chapters

enum { STEP_READING, STEP_OPEN, STEP_CLOSE, STEP_OPEN_AGAIN, STEP_CHAPTER, STEP_PAGES, STEP_DONE };

static LiveActor* findActor(u32 vtable) {
    AllLiveActorGroup* group = MR::getAllLiveActorGroup();

    for (s32 i = 0; i < group->getObjNum(); i++) {
        LiveActor* actor = group->getActor(i);
        if (*reinterpret_cast< u32* >(actor) == vtable) {
            return actor;
        }
    }
    return nullptr;
}

static void press(s32 channel, u32 button, bool trigger) {
    u32* buttons = mpPadButtons(channel);

    if (buttons != nullptr) {
        buttons[1] |= button;
        if (trigger) {
            buttons[2] |= button;
        }
    }
}

static void pressA(s32 channel, u32 since) {
    if (since % 40 < 4) {
        press(channel, KPAD_A, since % 40 == 0);
    }
}

#ifdef MP_DEBUG_RESULT
// After the Wii Remotes are read, every frame of the system.
void mpDebugLibraryInput() {
    MpDebug* debug = &mpState()->debug;
    const LiveActor* starter;
    const LayoutActor* screens;

    if (debug->titleFrame != 0xFFFFFFFF || !mpDebugSceneRuns() || !MR::isEqualStageName("AstroDome")) {
        return;
    }
    starter = findActor(STAR_RETURN_VTABLE);
    if (starter == nullptr) {
        return;
    }
    debug->selectTicks++;
    screens = *reinterpret_cast< LayoutActor* const* >(reinterpret_cast< const u8* >(starter) + 0x90);  // mStageResultInformer
    if (MR::isDead(screens) == (debug->selectStep == 1)) {
        debug->selectStep++;
        OSReport("[mp] result f=%u: the screens %s, player 2 %p\n", debug->selectTicks, debug->selectStep == 1 ? "show" : "are gone",
                 mpState()->player2);
        if (debug->selectStep == 2) {
            mpDebugTestDone("result");
        }
    }
    if (debug->selectStep == 1) {
        pressA(1, debug->selectTicks);
    }
}
#else
// Both actors keep their PictureBookLayout at +0x8C.
static const LayoutActor* bookOf(const LiveActor* actor) {
    const LayoutActor* book = actor != nullptr ? *reinterpret_cast< LayoutActor* const* >(reinterpret_cast< const u8* >(actor) + 0x8C) : nullptr;

    return book != nullptr && !MR::isDead(book) ? book : nullptr;
}

// PictureBookLayout's private words: chapter, page and text (+0x2C).
static const s32* pageOf(const LayoutActor* book) {
    return reinterpret_cast< const s32* >(reinterpret_cast< const u8* >(book) + 0x2C);
}

static u32 bookState(const LayoutActor* book) {
    return *reinterpret_cast< const u32* >(book->mSpine->getCurrentNerve());
}

static void step(MpDebug* debug, u8 next, const char* what) {
    debug->selectStep = next;
    debug->selectFrame = debug->selectTicks;
    OSReport("[mp] library f=%u: step %d, %s\n", debug->selectTicks, next, what);
}

// After the Wii Remotes are read, every frame of the system.
void mpDebugLibraryInput() {
    MpDebug* debug = &mpState()->debug;
    LiveActor* stand;
    LiveActor* reading;
    const LayoutActor* book;
    const LayoutActor* story;
    MarioActor* mario;
    u32 since;

    if (debug->titleFrame != 0xFFFFFFFF || !mpDebugSceneRuns() || !MR::isEqualStageName("LibraryRoom") ||
        !MR::isExistSceneObj(SceneObj_MarioHolder)) {
        return;
    }
    mario = MR::getMarioHolder()->getMarioActor();
    if (mario == nullptr) {
        return;
    }
    debug->selectTicks++;
    since = debug->selectTicks - debug->selectFrame;
    stand = findActor(PICTURE_BOOK_VTABLE);
    reading = findActor(ROSETTA_READING_VTABLE);
    book = bookOf(stand);
    story = bookOf(reading);

    if (debug->selectTicks % 200 == 1) {
        OSReport("[mp] library f=%u: step %d, player 2 %p | Rosalina reads %d, her book %d | the book open %d | cutscene %d | mario (%d %d %d)\n",
                 debug->selectTicks, debug->selectStep, mpState()->player2, reading != nullptr && !MR::isDead(reading),
                 story != nullptr, book != nullptr, MR::isDemoActive(), (int)mario->mPosition.x, (int)mario->mPosition.y,
                 (int)mario->mPosition.z);
    }
    // The page shown (chapter * 10000 + page * 100 + text), on each change.
    if (story != nullptr || book != nullptr) {
        const s32* page = pageOf(story != nullptr ? story : book);
        u32 now = page[0] * 10000 + page[1] * 100 + page[2];
        if (now != debug->libraryPage) {
            debug->libraryPage = now;
            OSReport("[mp] library f=%u: %s chapter %ld page %ld text %ld\n", debug->selectTicks,
                     story != nullptr ? "Rosalina's story," : "the book,", page[0], page[1], page[2]);
        }
    }

    switch (debug->selectStep) {
    case STEP_READING:
        pressA(1, debug->selectTicks);
        if (MR::isDemoActive() || story != nullptr) {
            debug->selectFrame = debug->selectTicks;
        } else if (since == 120) {
            step(debug, STEP_OPEN, "Mario is free: Wii Remote 1's A at the book");
        }
        break;
    case STEP_OPEN:
    case STEP_OPEN_AGAIN:
        if (book != nullptr) {
            step(debug, debug->selectStep + 1, "the book is open");
            break;
        }
        if (since == 1 || since == 30) {
            mpWarpPlayer(mario, TVec3f(stand->mPosition.x + 40.0f, stand->mPosition.y + 60.0f, stand->mPosition.z + 110.0f));
        }
        if (since >= 90) {
            pressA(0, since);
        }
        break;
    case STEP_CLOSE:
        if (book == nullptr) {
            step(debug, STEP_OPEN_AGAIN, "the book is closed: by Wii Remote 2's B");
        } else if (bookState(book) != NRV_CONTENTS_VTABLE) {
            debug->selectFrame = debug->selectTicks;
        } else if (since == 60) {
            OSReport("[mp] library f=%u: Wii Remote 2's B\n", debug->selectTicks);
            press(1, KPAD_B, true);
        }
        break;
    case STEP_CHAPTER:
        if (book == nullptr) {
            break;
        }
        if (bookState(book) == NRV_CONTENTS_VTABLE) {
            bool found = mpDebugPointAt(book, "BoxButton1", 1);
            if (since % 40 == 0) {
                OSReport("[mp] library f=%u: Wii Remote 2's pointer on chapter 1 found %d\n", debug->selectTicks, found);
            }
            if (since >= 120) {
                pressA(1, since);
            }
        } else if (since >= 120 && bookState(book) != NRV_OPEN_VTABLE) {
            step(debug, STEP_PAGES, "chapter 1 picked: Wii Remote 2's A turns the pages");
        }
        break;
    case STEP_PAGES:
        if (book != nullptr) {
            pressA(1, since);
            if (pageOf(book)[1] == 2) {
                step(debug, STEP_DONE, "page 2");
                mpDebugTestDone("library");
            }
        }
        break;
    }
}
#endif
#endif
#endif
