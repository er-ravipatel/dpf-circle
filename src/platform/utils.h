#ifndef _UTILS_H_
#define _UTILS_H_

#include <circle/types.h>
#include <circle/timer.h>
#include "logger.h"

// Simple assertion
#define ASSERT(cond) \
    if (!(cond)) { \
        LOG_ERROR("ASSERT FAILED: %s at %s:%d", #cond, __FILE__, __LINE__); \
        while (1) {} \
    }

// Time helpers
inline unsigned GetTicks() {
    return CTimer::Get()->GetClockTicks();
}

inline void DelayMs(unsigned ms) {
    CTimer::Get()->MsDelay(ms);
}

#endif
