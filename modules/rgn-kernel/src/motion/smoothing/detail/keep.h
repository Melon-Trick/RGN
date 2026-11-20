// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/smoothing.h>

namespace rgn::smoothing_detail {
inline MovementStatus keepUntil(SmoothingPass& pass, std::size_t end) {
    while (pass.position() < end) {
        const auto status = pass.keep();
        if (status != MovementStatus::ready)
            return status;
    }
    return MovementStatus::ready;
}
}
