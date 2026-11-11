// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RgnTestIncrementalFactory RgnTestIncrementalFactory;
typedef struct RgnTestIncrementalCounts {
    uint64_t created, advanced, mutated, copied, destroyed;
    uint64_t common, profile, request;
} RgnTestIncrementalCounts;
RgnTestIncrementalFactory* rgnTestIncrementalCreate(uint32_t strategy);
RgnIncrementalRegistry* rgnTestIncrementalRegistry(RgnTestIncrementalFactory*);
RgnTestIncrementalCounts rgnTestIncrementalCounts(const RgnTestIncrementalFactory*);
RgnStatus rgnTestIncrementalCloseRegistry(RgnTestIncrementalFactory*);
RgnStatus rgnTestIncrementalDestroy(RgnTestIncrementalFactory*);
/* Test declarations over the production API; no navigation/search calculation. */
RgnStatus rgnTestRepairLayersAssemble(const RgnNavigationProfileAssembly*,
                                      const RgnProfileMovementExtensions*,
                                      const RgnNavigationProfilePolicies*,
                                      const RgnNavigationProfileSearchKeys*,
                                      uint32_t role,
                                      uint64_t scratchBytes,
                                      uint64_t changedStates,
                                      RgnNavigationProfile**,
                                      RgnNavigationCompositionReport*);
#ifdef __cplusplus
}
#endif
