// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

namespace rgn_java {
rgn::GroundBuildResult buildContextGroundGeometry(const RgnGroundGeometryInput&,
                                                  std::span<const RgnTriangle>,
                                                  rgn::WorkBudget&);
RgnStatus captureNavigationContext(rgn::NavigationBuilder&,
                                   const RgnNavigationContextLimits&,
                                   rgn::WorkBudget&,
                                   RgnNavigationContext**,
                                   RgnNavigationContextReport&,
                                   std::size_t extraControlBytes = 0);
}
