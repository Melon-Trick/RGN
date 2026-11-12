// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../plan.h"

namespace rgn_java {
rgn::MovementSequencePreparation prepareMovementSequence(RgnPlan&,
                                                         rgn::MovementSequenceRequest,
                                                         std::span<const rgn::MovementPhase>,
                                                         rgn::SourceRevision,
                                                         rgn::MovementSequenceLimits);
}
