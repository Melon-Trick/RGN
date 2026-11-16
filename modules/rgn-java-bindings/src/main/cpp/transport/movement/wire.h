// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../navigation.h"
#include <rgn/movement/movement.h>

namespace rgn_java::movement_wire {
uint32_t detail(rgn::MovementStatus) noexcept;
uint32_t refusal(rgn::MovementRefusal) noexcept;
uint32_t coverage(rgn::MovementCoverage) noexcept;
RgnHostMovementCandidate candidate(const rgn::MovementCandidate&) noexcept;
RgnHostMovementSample sample(const rgn::MovementSample&) noexcept;
}
