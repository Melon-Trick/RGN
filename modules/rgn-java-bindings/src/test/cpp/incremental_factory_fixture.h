// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RgnTestIncrementalFactory RgnTestIncrementalFactory;
typedef struct RgnTestIncrementalCounts {
    uint64_t created, advanced, mutated, copied, destroyed;
} RgnTestIncrementalCounts;
RgnTestIncrementalFactory* rgnTestIncrementalCreate(uint32_t strategy);
RgnIncrementalRegistry* rgnTestIncrementalRegistry(RgnTestIncrementalFactory*);
RgnTestIncrementalCounts rgnTestIncrementalCounts(const RgnTestIncrementalFactory*);
RgnStatus rgnTestIncrementalCloseRegistry(RgnTestIncrementalFactory*);
RgnStatus rgnTestIncrementalDestroy(RgnTestIncrementalFactory*);
#ifdef __cplusplus
}
#endif
