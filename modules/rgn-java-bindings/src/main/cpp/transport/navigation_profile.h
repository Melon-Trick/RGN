// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"
#include <rgn/navigation/profile.h>
#include <cmath>

struct RgnNavigationProfile {
    const std::thread::id owner = std::this_thread::get_id();
    const rgn::NavigationProfile value;
    const rgn::SourceRevision orientationFrame{};
    // External grants are distinct from the native permissions used to derive
    // the incremental snapshot internally. A request never grants these bits.
    const uint32_t allowedRequestSections{};
};

struct RgnGroundProfile {
    const RgnGroundProfileSource source;
    const RgnNavigationProfile resolved;
};

namespace rgn_java {
RgnNavigationSectionOrigins navigationSectionOrigins(const rgn::NavigationConfiguration&) noexcept;
uint32_t requestedSections(const RgnNavigationSections&,
                           const RgnSteeringChoice* = nullptr,
                           const RgnSearchKey* = nullptr) noexcept;
RgnStatus readNavigationSections(const RgnNavigationSections&,
                                 const RgnNavigationResolutionLimits&,
                                 rgn::SourceRevision frame,
                                 rgn::NavigationOverrides&,
                                 rgn::WorkBudget&,
                                 const RgnSteeringChoice* = nullptr,
                                 bool useFollowingProgram = false,
                                 const RgnSearchKey* = nullptr);
RgnStatus catalogueStatus(rgn::MovementCatalogueStatus) noexcept;
uint32_t movementIssue(rgn::MovementCatalogueStatus) noexcept;
RgnStatus profileKey(RgnSteeringKey, uint64_t limit, std::string_view&) noexcept;
RgnStatus access(const RgnNavigationProfile*) noexcept;
RgnStatus refuseProfileOpen(RgnStatus, RgnPlan**, RgnPlanReport*) noexcept;
RgnStatus refuseSessionOpen(RgnStatus, RgnPlan**, RgnSessionReport*) noexcept;
RgnStatus profileFollowingStatus(const RgnNavigationProfile&,
                                 const RgnOrientedFollowingHost*) noexcept;
RgnGroundInput profileGroundInput(const RgnGroundProfileRequest&,
                                  const RgnGroundProfileSource&,
                                  const rgn::NavigationConfiguration&) noexcept;

inline bool validProfileGroundSpacing(double edgeSpacing, double projectionDistance) noexcept {
    return std::isfinite(edgeSpacing) && edgeSpacing > 0 && std::isfinite(projectionDistance)
           && projectionDistance >= 0;
}

void applyProfilePhysics(auto& input, const rgn::NavigationConfiguration& profile) noexcept {
    const auto& values = profile.values();
    input.positionError = values.execution.positionTolerance;
    input.velocityError = values.execution.velocityTolerance;
    input.timeError = values.execution.timeTolerance;
    input.maximumStep = values.execution.maximumStep;
    input.samplingBytes = values.execution.maximumSamplingBytes;
    input.checkBytes = values.checks.maximumBytes;
}
}
