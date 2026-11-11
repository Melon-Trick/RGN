// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RgnTestSearchFactory RgnTestSearchFactory;
typedef struct RgnTestSearchCounts {
    uint64_t created, advanced, copied, destroyed;
} RgnTestSearchCounts;
RgnTestSearchFactory* rgnTestSearchCreate(void);
RgnSearchRegistry* rgnTestSearchRegistry(RgnTestSearchFactory*);
RgnTestSearchCounts rgnTestSearchCounts(const RgnTestSearchFactory*);
RgnStatus rgnTestSearchDestroy(RgnTestSearchFactory*);
#ifdef __cplusplus
}
#endif
