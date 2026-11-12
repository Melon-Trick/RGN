// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

struct RgnHostMovementModel {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<const rgn::MovementModel> model;
};

namespace rgn_java {
RgnStatus borrowHostMovementCallbacks(const rgn::MovementModel&) noexcept;
}
