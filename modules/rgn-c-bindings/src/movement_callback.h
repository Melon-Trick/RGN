// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn_c {
struct MovementCallback {
    rgn::WorkContext& context;
    rgn::MovementTrajectory* trajectory{};
    rgn::MovementWorld* world{};
    const rgn::MovementCandidate* candidate{};
    rgn::MovementStatus worldIssue{rgn::MovementStatus::ready};
};
}
