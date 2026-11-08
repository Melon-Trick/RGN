// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"
#include <rgn/navigation/regional_route.h>

namespace rgn_java {
rgn::SearchSourceStatus regionalSourceStatus(RgnStatus) noexcept;
RgnStatus regionalRequest(RgnRegionalRoute*,
                          uint64_t index,
                          const RgnRevision* window,
                          uint64_t maximumLookupBytes,
                          std::optional<rgn::RegionalMovementRequest>&,
                          RgnRegionalRouteReport&,
                          RegionalDestination* = nullptr);
rgn::NavigationBuild buildNativeRegionalPlan(const rgn::NavigationBuilder&,
                                             RgnRegionalNativeLoad,
                                             void*,
                                             const rgn::RegionalMovementRequest&,
                                             uint64_t transferBytes,
                                             uint64_t loadBytes,
                                             rgn::WorkBudget&,
                                             std::pmr::memory_resource&,
                                             rgn::RegionalMovementStatistics&,
                                             const rgn::RegionalStopOrigin*);
} // namespace rgn_java
