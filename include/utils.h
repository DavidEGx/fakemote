#ifndef FAKEMOTE_UTILS_H
#define FAKEMOTE_UTILS_H

#include "embedded-game-controller/utils.h"

/* EGC no longer defines FAKEMOTE's debug logging macro. */
#if DEBUG
#define LOG_DEBUG(...) printf(__VA_ARGS__)
#else
#define LOG_DEBUG(...) (void)0
#endif

#endif
