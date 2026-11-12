// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/movement/movement.h>

namespace rgn_java {
RgnStatus borrowHostMovementCallbacks(const rgn::MovementModel&) noexcept;
}
