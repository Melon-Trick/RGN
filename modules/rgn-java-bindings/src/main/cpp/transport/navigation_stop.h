// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

// Immutable facts only. No retained execution, world, model, arena or callback.
struct RgnNavigationStop {
    const std::thread::id owner = std::this_thread::get_id();
    const rgn::NavigationStop value;
};
namespace rgn_java {
RgnStatus access(const RgnNavigationStop*) noexcept;
}
