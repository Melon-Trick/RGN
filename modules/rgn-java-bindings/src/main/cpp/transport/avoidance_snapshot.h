// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/motion/avoidance.h>

namespace rgn_java {
RgnStatus borrowPopulation(const RgnAvoidanceSnapshot*,
                           const rgn::AvoidancePopulation*&,
                           rgn::SourceRevision* world = nullptr) noexcept;
} // namespace rgn_java
