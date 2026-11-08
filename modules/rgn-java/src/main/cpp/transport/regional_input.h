// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"
#include <rgn/planning/regional_movement.h>

namespace rgn_java {
rgn::SearchSourceStatus regionalSourceStatus(RgnStatus) noexcept;
RgnStatus regionalRequest(RgnRegionalRoute*,
                          uint64_t index,
                          const RgnRevision* window,
                          uint64_t maximumLookupBytes,
                          std::optional<rgn::RegionalMovementRequest>&,
                          RgnRegionalRouteReport&);
rgn::RegionalMovementBuild buildNativeRegionalWindow(RgnRegionalNativeLoad,
                                                     void*,
                                                     const rgn::RegionalMovementRequest&,
                                                     uint64_t transferBytes,
                                                     uint64_t loadBytes,
                                                     rgn::WorkBudget&,
                                                     std::pmr::memory_resource&);
} // namespace rgn_java
