// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <rgn/motion/steering_program.h>
#include <cmath>
namespace rgn::navigation_detail {
inline bool validMovementChecks(const MovementChecks& value) noexcept {
    return std::isfinite(value.positionTolerance) && value.positionTolerance >= 0
           && std::isfinite(value.velocityTolerance) && value.velocityTolerance >= 0;
}
inline bool validExecutionSettings(const MovementExecutionSettings& value) noexcept {
    return std::isfinite(value.positionTolerance) && value.positionTolerance >= 0
           && std::isfinite(value.velocityTolerance) && value.velocityTolerance >= 0
           && std::isfinite(value.timeTolerance) && value.timeTolerance >= 0
           && std::isfinite(value.maximumStep) && value.maximumStep > 0
           && (!value.recovery || value.recovery->valid());
}
// Six fixed axes or cached program statistics: O(1) time and stack storage.
// No key/payload copy or registry lookup; construction owns its quota costs.
inline bool validSteeringChoice(const SteeringChoice& value) noexcept {
    if (const auto* recipe = std::get_if<SteeringRecipe>(&value)) {
        const auto axes = recipe->axes();
        return axes.radial || axes.tangential || axes.linear || axes.normal || axes.facing
               || axes.drive || axes.normalVelocity;
    }
    const auto* program = std::get_if<SteeringProgram>(&value);
    return program && program->statistics().choices != 0;
}
}
