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
} // namespace rgn_java
