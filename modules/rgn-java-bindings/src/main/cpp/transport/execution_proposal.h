// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/movement/engagement.h>
#include <rgn/navigation/execution.h>
#include <optional>

namespace rgn_java {
std::optional<rgn::MovementEngagement> executionEngagement(const RgnPlan&) noexcept;
const rgn::MovementCommand* pendingExecution(const RgnPlan&) noexcept;
std::optional<rgn::ExecutionReport> executionState(const RgnPlan&) noexcept;
rgn::MovementWorld& executionWorld(RgnPlan&) noexcept;
} // namespace rgn_java
