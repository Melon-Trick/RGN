// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

namespace rgn_java {
inline std::optional<rgn::NavigationSourceDomain> sourceDomain(uint32_t value) noexcept {
    switch (value) {
        case rgnSourceGround:
            return rgn::NavigationSourceDomain::ground;
        case rgnSourceVolume:
            return rgn::NavigationSourceDomain::volume;
        default:
            return std::nullopt;
    }
}

rgn::GroundBuildResult buildContextGroundGeometry(const RgnGroundGeometryInput&,
                                                  std::span<const RgnTriangle>,
                                                  rgn::WorkBudget&,
                                                  const rgn::GroundMesh* resident = nullptr,
                                                  bool topologyReuse = false);
RgnStatus
captureNavigationContext(rgn::NavigationBuilder&,
                         const RgnNavigationContextLimits&,
                         rgn::WorkBudget&,
                         RgnNavigationContext**,
                         RgnNavigationContextReport&,
                         std::size_t extraControlBytes = 0,
                         std::shared_ptr<const rgn::SearchRegistry> search = {},
                         std::shared_ptr<const rgn::IncrementalSearchRegistry> repair = {});
struct SelectedNavigationRegistries {
    std::shared_ptr<const rgn::SearchRegistry> search;
    std::shared_ptr<const rgn::IncrementalSearchRegistry> repair;
};
RgnStatus selectNavigationRegistries(const RgnNavigationRegistries*,
                                     SelectedNavigationRegistries&) noexcept;
inline RgnStatus refuseContext(RgnStatus status,
                               RgnNavigationContext** output,
                               RgnNavigationContextReport* report) noexcept {
    if (output)
        *output = nullptr;
    if (report) {
        *report = {};
        report->status = status;
    }
    return status;
}
}
