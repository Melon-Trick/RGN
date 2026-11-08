// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/movement/engagement.h>
#include <optional>

namespace rgn {
struct AvoidancePhaseInput;
}

namespace rgn_java {
std::optional<rgn::MovementEngagement> executionEngagement(const RgnPlan&) noexcept;
RgnStatus proposeExecution(RgnPlan*,
                           const RgnObservation*,
                           double,
                           const rgn::AvoidancePhaseInput*,
                           RgnExecutionCommand*,
                           RgnExecutionReport*,
                           RgnRevision* coordination = nullptr);
} // namespace rgn_java
