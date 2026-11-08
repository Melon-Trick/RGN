// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/movement/engagement.h>
#include <rgn/navigation/execution.h>
#include <optional>

namespace rgn {
struct AvoidancePhaseInput;
}

namespace rgn_java {
std::optional<rgn::MovementEngagement> executionEngagement(const RgnPlan&) noexcept;
const rgn::MovementCommand* pendingExecution(const RgnPlan&) noexcept;
std::optional<rgn::ExecutionReport> executionState(const RgnPlan&) noexcept;
rgn::MovementWorld& executionWorld(RgnPlan&) noexcept;
RgnStatus writeExecutionProposal(const RgnPlan&,
                                 const rgn::ExecutionProposal&,
                                 RgnExecutionCommand&,
                                 RgnExecutionReport&,
                                 RgnRevision* coordination = nullptr,
                                 RgnRevision* steeringBoundary = nullptr) noexcept;
std::optional<rgn::ExecutionReceipt>
decodeExecutionReceipt(const RgnExecutionReceipt*,
                       const RgnRevision* coordination,
                       const RgnRevision* steeringBoundary = nullptr) noexcept;
RgnStatus proposeExecution(RgnPlan*,
                           const RgnObservation*,
                           double,
                           const rgn::AvoidancePhaseInput*,
                           RgnExecutionCommand*,
                           RgnExecutionReport*,
                           RgnRevision* coordination = nullptr,
                           RgnRevision* steeringBoundary = nullptr);
} // namespace rgn_java
