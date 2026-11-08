// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"
#include <rgn/navigation/regional_route.h>

struct RgnRegionalWorld {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<rgn_java::HostWorld> adapter;
};

namespace rgn_java {
struct RegionalRepairGuide {
    std::shared_ptr<HostWorld> world;
    std::shared_ptr<rgn::WorkBudget> work;
    std::shared_ptr<rgn::RegionalRouteRepair> repair;
    const rgn::NavigationConfiguration& configuration;
    const RgnRegionalPlanInput& physical;
    rgn::SearchReport search;
    std::span<const rgn::SearchPathStep> path;
    rgn::MovementBody body;
};
RgnGroundInput regionalPlanInput(const RgnRegionalPlanInput&) noexcept;
RgnStatus regionalRepairGuide(RgnRegionalRoute*,
                              uint64_t index,
                              const RgnRevision*,
                              std::optional<RegionalRepairGuide>&,
                              RgnRegionalRouteReport&);
RgnStatus updateRegionalAttempt(RgnPlan&, uint64_t expansions);
rgn::RegionalRouteRefinement refineNativeRegionalAttempt(const rgn::NavigationBuilder&,
                                                         const RegionalRepairGuide&,
                                                         uint64_t index,
                                                         rgn::SourceRevision window,
                                                         RgnRegionalNativeLoad,
                                                         void*,
                                                         rgn::RegionalMovementStatistics&);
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
