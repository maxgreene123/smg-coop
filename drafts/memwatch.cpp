/* Memory checks for the real Wii (draft for src/, see work/wii/NOTES.md).
 *
 *   -D MP_DEBUG_MEMORY
 *       log each scene's heaps once it is set up and when it ends:
 *         [mp] memory EggStarGalaxy 1 start: MEM1 scene 812/9012 KB free, MEM2 scene 2301/4710 KB free, file cache ...
 *       MEM1 (Napa) holds the actors, both MarioActors and player 2's Luigi
 *       archives; MEM2 (GDDR3) the stage's archives. A scene heap that runs
 *       out stops the game (HeapMemoryWatcher::memoryErrorCallback: OSPanic,
 *       a frozen screen on a Wii). Also the scene's file requests: FileLoader
 *       has room for 320 (FileLoader::addRequest does not check); player 2
 *       adds its Luigi archives (4) and powerup_archives.cpp up to 5.
 *   -D MP_DEBUG_CIOS_MEM2
 *       give the game the MEM2 a Wii running it from USB Loader GX has:
 *       the cIOS (d2x 249, base 56/57/58; any IOS from 37 up) ends MEM2's
 *       arena at 0x933E0000, while Dolphin, emulating the IOS33 the disc
 *       asks for, ends it at 0x935E0000 (2 MB more). With this, Dolphin
 *       sweeps see the Wii's MEM2 budget.
 */
#include "kamek.h"
#include "mp.hpp"

#ifdef MP_DEBUG_MEMORY
#include "Game/System/HeapMemoryWatcher.hpp"
#include "Game/Util/MemoryUtil.hpp"
#include "Game/Util/FileUtil.hpp"
#include "Game/Util/SceneUtil.hpp"
#include "Game/Util/SystemUtil.hpp"
#include "Game/System/FileLoader.hpp"
#include <JSystem/JKernel/JKRHeap.hpp>
#include <JSystem/JKernel/JKRSolidHeap.hpp>
#include <revolution/os.h>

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
