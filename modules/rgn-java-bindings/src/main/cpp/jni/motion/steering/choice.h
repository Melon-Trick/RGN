// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/motion/steering_program.h>

namespace rgn_java::jni::steering {
jobject
captureChoice(JNIEnv&, const std::optional<rgn::SteeringChoice>&, std::size_t maximumHandleBytes);
struct ChoiceFacts {
    std::uint64_t work{};
    std::size_t conversionPeak{}, keyBytes{}, inputBytes{};
    bool recipeReported{}, guardsReported{}, programReported{};
    rgn::SteeringRecipeStatistics recipe{};
    rgn::SteeringGuardStatistics guards{};
    rgn::SteeringProgramStatistics program{};
};
struct ChoicePeer {
    rgn::SteeringChoice value;
    ChoiceFacts facts;
};
jobject recipeAxesValue(JNIEnv&, const rgn::SteeringRecipe&);
}
