// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <memory>
#include <thread>

struct RgnExecutionModelHandle {
    std::shared_ptr<const rgn::MovementModel> value;
    const std::thread::id owner{std::this_thread::get_id()};
};
