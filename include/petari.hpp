#pragma once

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
