// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../navigation.h"
#include <rgn/movement/movement.h>
#include <thread>

struct RgnMovementModel {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<const rgn::MovementModel> model;
    RgnMovementModelReport report{};
    bool ownsCallbacks{};
};
namespace rgn_java {
RgnStatus access(const RgnMovementModel*) noexcept;
}
