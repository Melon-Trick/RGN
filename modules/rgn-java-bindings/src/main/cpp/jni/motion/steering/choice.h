// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering_program.h>

namespace rgn_java::jni::steering {
struct ChoiceFacts {
    std::uint64_t work{};
    std::size_t conversionPeak{};
    bool recipeReported{}, guardsReported{}, programReported{};
    rgn::SteeringRecipeStatistics recipe{};
    rgn::SteeringGuardStatistics guards{};
    rgn::SteeringProgramStatistics program{};
};
struct ChoicePeer {
    rgn::SteeringChoice value;
    ChoiceFacts facts;
};
}
