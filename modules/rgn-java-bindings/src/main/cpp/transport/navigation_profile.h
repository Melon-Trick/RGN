// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"
#include <rgn/navigation/profile.h>
#include <cmath>

struct RgnNavigationProfile {
    const std::thread::id owner = std::this_thread::get_id();
    const rgn::NavigationProfile value;
    const rgn::SourceRevision orientationFrame{};
};

namespace rgn_java {
// Format conversion only; permission inclusion lives in the native profile.
std::optional<rgn::Vec3> optionalProfileVector(const RgnVec3*) noexcept;
rgn::SteeringSettings steeringSettings(const RgnNavigationSteering&) noexcept;
rgn::NavigationOverridePolicy profileRequestPolicy(uint32_t sections) noexcept;
uint32_t requestedSections(const RgnNavigationSections&, const RgnSearchKey* = nullptr) noexcept;
RgnStatus readNavigationSections(const RgnNavigationSections&,
                                 const RgnNavigationResolutionLimits&,
                                 rgn::SourceRevision frame,
                                 rgn::NavigationOverrides&,
                                 rgn::WorkBudget&,
                                 const RgnSearchKey* = nullptr);
RgnStatus catalogueStatus(rgn::MovementCatalogueStatus) noexcept;
RgnStatus profileKey(RgnSteeringKey, uint64_t limit, std::string_view&) noexcept;
RgnStatus access(const RgnNavigationProfile*) noexcept;
inline bool validProfileGroundSpacing(double edgeSpacing, double projectionDistance) noexcept {
    return std::isfinite(edgeSpacing) && edgeSpacing > 0 && std::isfinite(projectionDistance)
           && projectionDistance >= 0;
}
}
