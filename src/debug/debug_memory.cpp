/* Memory checks for the real Wii (see docs/wii-audit.md, section 1).
 *
 *   -D MP_DEBUG_MEMORY
 *       log each scene's heaps once it is set up and when it ends:
 *         [mp] memory EggStarGalaxy 1 start: MEM1 scene 812/9012 KB free, MEM2 scene 2301/4710 KB free, file cache ...
 *       MEM1 (Napa) holds the actors, both MarioActors and player 2's Luigi
 *       archives; MEM2 (GDDR3) the stage's archives. A scene heap that runs
 *       out stops the game (HeapMemoryWatcher::memoryErrorCallback: OSPanic,
 *       a frozen screen on a Wii). Also the scene's file requests: FileLoader
 *       has room for 320 (FileLoader::addRequest does not check); player 2
 *       adds its Luigi archives (4) and powerup_archives.cpp up to 5. Also
 *       the scene's objects: the list of them has room for 4864.
 *   -D MP_DEBUG_CIOS_MEM2
 *       a stress test only: end MEM2's arena 2 MB lower, at 0x933E0000
 *       (the layout of IOS 4 to 22). It is NOT what a Wii running the game
 *       from USB Loader GX has: IOS 30 to 80, so the d2x cIOS bases 56, 57
 *       and 58 as well as the disc's own IOS33, end it at 0x935E0000, as
 *       Dolphin does (Dolphin's per-IOS memory table, Core/IOS/VersionInfo.cpp,
 *       taken from hardware). The unmodified game (-D MP_DEBUG_NO_PLAYER2)
 *       runs out of MEM2 with it in Good Egg (HeapMemoryWatcher.cpp line 537,
 *       the bloom textures): the Dolphin sweep without it is the Wii's budget.
 *   -D MP_DEBUG_NO_PLAYER2 (player2.cpp)
 *       no player 2: the game's own memory use, to compare.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG_MEMORY
#include "Game/NameObj/NameObjHolder.hpp"
#include "Game/System/GameSystem.hpp"
#include "Game/System/GameSystemSceneController.hpp"
#include "Game/System/HeapMemoryWatcher.hpp"
#include "Game/Util/MemoryUtil.hpp"
#include "Game/Util/FileUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/SystemUtil.hpp"
#include "Game/System/FileLoader.hpp"
#include <JSystem/JKernel/JKRHeap.hpp>
#include <JSystem/JKernel/JKRSolidHeap.hpp>
#include <revolution/os.h>

#define GAME_SYSTEM_INSTANCE 0x806A1228  // SingletonHolder<GameSystem>::sInstance

static u32 freeKB(JKRHeap* heap) {
    return heap != nullptr ? static_cast< u32 >(heap->getFreeSize()) / 1024 : 0;
}

static u32 sizeKB(JKRHeap* heap) {
    return heap != nullptr ? heap->mSize / 1024 : 0;
}

static void logSceneHeaps(const char* when, JKRHeap* napa, JKRHeap* gddr, JKRHeap* fileCache) {
    OSReport("[mp] memory %s %d %s: MEM1 scene %u/%u KB free, MEM2 scene %u/%u KB free, file cache %u/%u KB free, "
             "MEM2 arena end %p\n",
             MR::getCurrentStageName(), MR::getCurrentScenarioNo(), when, freeKB(napa), sizeKB(napa), freeKB(gddr),
             sizeKB(gddr), freeKB(fileCache), sizeKB(fileCache), OSGetMEM2ArenaHi());
    // (NameObjHolder::add does not check: 0x1300 fit.)
    OSReport("[mp] objects: %d of %d\n",
             reinterpret_cast< const s32* >((*reinterpret_cast< GameSystem** >(GAME_SYSTEM_INSTANCE))->mSceneController->mObjHolder)[2], 0x1300);
}

// Replaces GameSystemSceneController::initializeScene's call to
// HeapMemoryWatcher::checkRestMemory (empty), at the end of a scene's setup
// (on the scene setup thread).
static void reportSceneStart(HeapMemoryWatcher* watcher) {
    logSceneHeaps("start", watcher->mSceneHeapNapa, watcher->mSceneHeapGDDR, watcher->mFileCacheHeap);
    watcher->checkRestMemory();
}

kmCall(0x8039CF4C, reportSceneStart);

#define FILE_LOADER_INSTANCE 0x806A2488  // SingletonHolder<FileLoader>::sInstance (US)
#define FILE_REQUESTS_MAX 0x140         // FileLoader::FileLoader: new RequestFileInfo[0x140]

// Replaces initializeScene's call to MR::clearFileLoaderRequestFileInfo:
// how many file requests the scene made.
static void reportFileRequests(bool reset) {
    const FileLoader* loader = *reinterpret_cast< FileLoader* const* >(FILE_LOADER_INSTANCE);

    if (loader != nullptr) {
        OSReport("[mp] memory %s %d: %d of %d file requests%s\n", MR::getCurrentStageName(), MR::getCurrentScenarioNo(),
                 loader->mRequestedFileCount, FILE_REQUESTS_MAX,
                 loader->mRequestedFileCount > FILE_REQUESTS_MAX - 16 ? " (nearly full)" : "");
    }
    MR::clearFileLoaderRequestFileInfo(reset);
}

kmCall(0x8039CF44, reportFileRequests);

// Replaces GameSystemSceneController::destroyScene's
// MR::removeResourceAndFileHolderIfIsEqualHeap(scene heap MEM1): the scene
// is gone, its heaps not yet (what it used while playing).
static void reportSceneEnd(JKRHeap* napa) {
    logSceneHeaps("end", napa, MR::getSceneHeapGDDR3(), nullptr);
    MR::removeResourceAndFileHolderIfIsEqualHeap(napa);
}

kmCall(0x8039CFD4, reportSceneEnd);

// Around something the mod creates in a stage (hud.cpp, lives.cpp): what it
// took from the scene heaps.
void mpDebugMemoryMark(u32* mark) {
    JKRHeap* napa = MR::getSceneHeapNapa();
    JKRHeap* gddr = MR::getSceneHeapGDDR3();

    mark[0] = napa != nullptr ? napa->getFreeSize() : 0;
    mark[1] = gddr != nullptr ? gddr->getFreeSize() : 0;
}

void mpDebugMemoryCost(const char* what, const u32* mark) {
    u32 now[2];

    mpDebugMemoryMark(now);
    OSReport("[mp] memory: %s costs %u KB MEM1, %u KB MEM2\n", what, (mark[0] - now[0]) / 1024, (mark[1] - now[1]) / 1024);
}

// debug.cpp, at the test's end: the heaps while the stage still runs (both
// players in play; a test run stops before the scene's end is logged).
void mpDebugMemoryNow() {
    logSceneHeaps("now", MR::getSceneHeapNapa(), MR::getSceneHeapGDDR3(), nullptr);
}
#endif

#ifdef MP_DEBUG_CIOS_MEM2
extern "C" void OSSetMEM2ArenaHi(void* hi);

#define CIOS_MEM2_ARENA_HI 0x933E0000

// Replaces OSInit's call to OSSetMEM2ArenaHi.
static void setMem2ArenaHi(void* hi) {
    if (reinterpret_cast< u32 >(hi) > CIOS_MEM2_ARENA_HI) {
        hi = reinterpret_cast< void* >(CIOS_MEM2_ARENA_HI);
    }
    OSSetMEM2ArenaHi(hi);
}

kmCall(0x804A178C, setMem2ArenaHi);
#endif

#ifdef MP_DEBUG
#include "Game/System/DrawBufferGroup.hpp"
#include "Game/System/DrawBufferHolder.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include <revolution/os.h>

/* Every debug build: a draw buffer group given more models than the scene
 * made room for (SceneNameObjListExecutor's cDrawBufferListInitTable; the
 * game writes past the group's array unchecked). Player 2 adds models of
 * the other character; the Boo skin's group had room for one
 * (powerups.cpp). Logs "draw buffer group T overflows: ...".
 */
static s32 registerDrawBufferChecked(DrawBufferHolder* holder, LiveActor* actor, s32 type) {
    DrawBufferGroup* group = &holder->mBufferGroups[type];
    s32 index = group->registerDrawBuffer(actor);

    if (group->mExecutors.size() > group->mExecutors.capacity()) {
        OSReport("[mp] draw buffer group 0x%lx overflows: %d models, room for %d (%s)\n", type, group->mExecutors.size(),
                 group->mExecutors.capacity(), MR::getModelResName(actor));
    }
    return index;
}

kmBranch(0x80396F74, registerDrawBufferChecked);  // DrawBufferHolder::registerDrawBuffer (debug builds: the check above)
#endif
