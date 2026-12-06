#pragma once

/* Three headers define plain `static` functions (GX's vertex writers, GD's
 * GDBegin/GDEnd, MR::Functor for plain functions). CodeWarrior compiles
 * every such function into every object that includes the header, used or
 * not, and Kamek links whole objects (nothing strips dead code): 780 bytes
 * per source file, 17 KB over the mod. As `static inline` they are compiled
 * only where used. Their own includes come first, so the macro touches
 * nothing but these three headers.
 */
#include <revolution/types.h>
#include <revolution/base/PPCWGPipe.h>
#include <revolution/gd/GDBase.h>
#include <revolution/gx/GXEnum.h>
#include <revolution/gx/GXStruct.h>
#define static static inline
#include <revolution/gx/GXVert.h>
#include <revolution/gd/GDGeometry.h>
#undef static
#include "Inline.hpp"
#include <JSystem/JKernel/JKRHeap.hpp>
#define static static inline
#include "Game/Util/Functor.hpp"
#undef static

/* Include before any other Petari header (mp.hpp does).
 *
 * Petari's headers define each actor's nerve objects (NEW_NERVE) right in
 * the header, as weak data plus a static initializer. Compiled into the mod
 * they would be separate, never-initialised copies (Kamek runs no static
 * initializers) and mutable data in the mod's constant code blob. Declare
 * them only, so the mod links to the game's own nerve objects.
 */
#include "Game/LiveActor/Nerve.hpp"

#undef NEW_NERVE
#undef NEW_NERVE_ONEND

#define NEW_NERVE(name, parent_class, executor_name) \
    class name : public Nerve {                      \
    public:                                          \
        virtual void execute(Spine* pSpine) const;   \
        static name sInstance;                       \
    };

#define NEW_NERVE_ONEND(name, parent_class, executor_name, executorOnEnd_name) \
    class name : public Nerve {                                                \
    public:                                                                    \
        virtual void execute(Spine* pSpine) const;                             \
        virtual void executeOnEnd(Spine* pSpine) const;                        \
        static name sInstance;                                                 \
    };
