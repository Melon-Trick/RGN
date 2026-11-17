// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once

namespace rgn::movement_detail {
double fastestRouteCost(double duration) noexcept;
double clearanceRouteCost(double duration, double clearance, double desired) noexcept;
double balancedRouteCost(double duration, double clearance, double desired, double weight) noexcept;
} // namespace rgn::movement_detail
