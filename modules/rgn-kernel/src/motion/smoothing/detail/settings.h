// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/smoothing.h>

namespace rgn::smoothing_detail {
// Fixed parameters only: selecting keys/passes requires its own bounded owner.
inline SmoothingSettings copySmoothingParameters(const SmoothingSettings& value) {
    return {"",
            value.maximumAttempts,
            value.maximumSpan,
            value.maximumModels,
            value.maximumFixedJunctions,
            value.maximumScratchBytes,
            value.maximumOutputBytes,
            {},
            value.maximumPasses,
            value.gradient,
            value.natural};
}
}
