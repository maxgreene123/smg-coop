/* MP_DEBUG_PROGRESS=N (debug builds, with MP_DEBUG_STAGE): story progress
 * without a save file. Debug runs skip the file select, so the game's save
 * data (the current user file's GameDataHolder) is empty: no Power Stars, no
 * domes, no Observatory characters. Just before the debug stage is asked for
 * (debug.cpp), the stars are taken as the game's own progress test run does
 * (ScenarioProgressTestRun::tryTakeNextPowerStarPreferGalaxy, which the US
 * game does not have: rebuilt here with the functions it has): star 1 of
 * each open galaxy in the scenario data's order, then star 2, and so on;
 * after each star the galaxies it opens are opened (their event flags) and
 * the story is brought up to the flags ([同期] flags: the Butler's lectures,
 * Peach's castle). N stars, or with N=0 as many as the debug stage's galaxy
 * needs to be open. The debug stage's own star (MP_DEBUG_STAGE,
 * MP_DEBUG_SCENARIO) is never taken: its fight or star stays to be played.
 *
 * Only the game's data in memory changes: nothing is written to a save file
 * (the save sequence, SaveDataHandleSequence, is not asked for; the harness
 * profile has no save, and has none after a run).
 *
 * Log: "progress: N stars (grand G, galaxies open O), story S, stage open X".
 * Use MP_DEBUG_SCENARIO=-1 for AstroGalaxy and AstroDome: the game then picks
 * the scenario the story has (StorySequenceExecutor::calcAproposScenarioNo...).
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG
#ifdef MP_DEBUG_PROGRESS
#include "Game/System/GalaxyStatusAccessor.hpp"
#include "Game/System/GameDataFunction.hpp"
#include "Game/System/GameDataHolder.hpp"
#include "Game/System/GameDataPlayerStatus.hpp"
#include "Game/System/GameEventFlag.hpp"
#include "Game/System/GameEventFlagChecker.hpp"
#include "Game/System/GameEventFlagTable.hpp"
#include "Game/System/ScenarioDataParser.hpp"
#include "Game/Util/StringUtil.hpp"
#include <cstdio>
#include <revolution/os.h>

#define STRINGIFY(x) #x
#define PROGRESS_STAGE_NAME(x) STRINGIFY(x)

#ifndef MP_DEBUG_SCENARIO
#define MP_DEBUG_SCENARIO 1
#endif

static bool isStageStar(const char* galaxy, s32 star) {
    return MR::isEqualString(galaxy, PROGRESS_STAGE_NAME(MP_DEBUG_STAGE)) && star == MP_DEBUG_SCENARIO;
}

// ScenarioProgressTestRun::canTakePowerStar.
static bool canTake(GameDataHolder* holder, const char* galaxy, s32 star) {
    char flag[0x40];

    if (holder->hasPowerStar(galaxy, star) || isStageStar(galaxy, star)) {
        return false;
    }
    snprintf(flag, sizeof(flag), "Play%s%1d", galaxy, star);
    if (GameEventFlagTable::isExist(flag) && !holder->isOnGameEventFlag(flag)) {
        return false;
    }
    if (star == 4 || star == 5) {
        snprintf(flag, sizeof(flag), star == 4 ? "NormalComet%s" : "Coin100Comet%s", galaxy);
        if (GameEventFlagTable::isExist(flag) && !holder->isOnGameEventFlag(flag)) {
            return false;
        }
    }
    return holder->isOnGameEventFlag(galaxy);
}

// ScenarioProgressTestRun::tryTakeNextPowerStarPreferGalaxy.
static bool takeNext(GameDataHolder* holder) {
    for (s32 star = 1;; star++) {
        bool found = false;
        for (ScenarioDataIter it = MR::makeBeginScenarioDataIter(); !it.isEnd(); it.goNext()) {
            GalaxyStatusAccessor galaxy = it.makeAccessor();
            if (galaxy.getPowerStarNum() < star || !holder->isOnGameEventFlag(galaxy.getName())) {
                continue;
            }
            found = true;
            if (canTake(holder, galaxy.getName(), star)) {
                holder->setPowerStar(galaxy.getName(), star, true);
                return true;
            }
        }
        if (!found) {
            return false;
        }
    }
}

// The galaxies the stars open (their stored Type_Galaxy flags), and the story
// brought up to the flags (GameDataHolder::trySyncStoryEventByGameEventFlag).
static s32 follow(GameDataHolder* holder) {
    s32 open = 0;

    for (ScenarioDataIter it = MR::makeBeginScenarioDataIter(); !it.isEnd(); it.goNext()) {
        GalaxyStatusAccessor galaxy = it.makeAccessor();
        const char* name = galaxy.getName();
        if (galaxy.getPowerStarNum() == 0 || !GameEventFlagTable::isExist(name)) {
            continue;
        }
        if (!holder->isOnGameEventFlag(name) && holder->canOnGameEventFlag(name)) {
            holder->tryOnGameEventFlag(name);
        }
        open += holder->isOnGameEventFlag(name);
    }
    for (s32 i = 0; i < GameEventFlagTable::getTableSize(); i++) {
        const GameEventFlag* flag = GameEventFlagTable::getFlag(i);
        if (flag->mType == GameEventFlag::Type_ProgressSync && holder->isOnGameEventFlag(flag->mDependedFlagName) &&
            !holder->isPassedStoryEvent(flag->mProgressName)) {
            holder->followStoryEventByName(flag->mProgressName);
        }
    }
    return open;
}

// debug.cpp: just before the debug stage is asked for.
void mpDebugProgress() {
    GameDataHolder* holder = GameDataFunction::getCurrentGameDataHolder();
    const char* stage = PROGRESS_STAGE_NAME(MP_DEBUG_STAGE);
    bool stageIsGalaxy = GameEventFlagTable::isExist(stage);
    s32 open = follow(holder);
    s32 grand = 0;

    for (;;) {
        if (MP_DEBUG_PROGRESS > 0 ? holder->calcCurrentPowerStarNum() >= MP_DEBUG_PROGRESS
                                  : !stageIsGalaxy || holder->isOnGameEventFlag(stage)) {
            break;
        }
        if (!takeNext(holder)) {
            break;
        }
        open = follow(holder);
    }
#ifdef MP_DEBUG_LIBRARY
    // debug_library.cpp: the storybook's first chapter is there to be read
    // (the game counts new stars down to it, with grand star 3 taken).
    holder->setGameEventValue("LibraryOpenNewStarCount", 0);
    holder->tryOnGameEventFlag("PictureBookA");
    OSReport("[mp] progress: the storybook has %ld chapters, %ld read\n", holder->getPictureBookChapterCanRead(),
             holder->getPictureBookChapterAlreadyRead());
#endif
#if MP_DEBUG_LETTER == 1
    *reinterpret_cast< u16* >(reinterpret_cast< u8* >(holder->mPlayerStatus) + 0x0E) = 10;  // GameDataPlayerStatus::mPlayerLeftSupply (private): five more lives by letter
#elif MP_DEBUG_LETTER == 2
    holder->setGameEventValue("LuigiEventState", 0xFF02);  // FindingLuigiEventScheduler::STATE_DISAPPEAR
#endif
    for (s32 i = 1; i <= 7; i++) {
        grand += holder->hasGrandStar(i);
    }
    OSReport("[mp] progress: %ld stars (grand %ld, galaxies open %ld), story %d, stage open %d\n",
             holder->calcCurrentPowerStarNum(), grand, open, holder->mPlayerStatus->mStoryProgress,
             stageIsGalaxy ? holder->isOnGameEventFlag(stage) : -1);
}
#endif
#endif
