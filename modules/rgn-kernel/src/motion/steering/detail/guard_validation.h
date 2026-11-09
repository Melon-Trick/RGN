// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn::steering_detail {
bool validGuardCondition(const SteeringCondition&) noexcept;
SteeringStatus validateGuardForest(SteeringGuardProgram, std::size_t conditions) noexcept;
}
