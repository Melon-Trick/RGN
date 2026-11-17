// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn::movement_detail {
// Read the active preparation's latched result between validation stages.
// An unrelated trajectory cannot certify a preparation stage.
MovementBodyCheck checkedValidation(MovementTrajectory&, MovementBodyCheck);
} // namespace rgn::movement_detail
