// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "plan.h"

struct RgnGroundProfile {
    const std::thread::id owner = std::this_thread::get_id();
    const RgnGroundInput settings;
    const rgn::NavigationConfiguration configuration;
};

namespace rgn_java {
RgnStatus access(const RgnGroundProfile*) noexcept;
}
