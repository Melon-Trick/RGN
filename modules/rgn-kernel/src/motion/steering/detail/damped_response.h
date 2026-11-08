// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <cmath>

namespace rgn::steering_detail {
struct DampedResponse {
    double positionGain, velocityGain;
};

// For step h, body-relative speed w and target-minus-body error e,
// integrate the linear speed ramp: e' = e - h*(w + w')/2.
// Solving w' = w + h*(stiffness*e' - damping*w') gives both gains.
// O(1) time and temporary storage, no history, allocation or callback.
// The model assumes constant target velocity and an unsaturated ramp.
// Registry, regulation and physical validation have separate costs.
inline std::optional<DampedResponse> dampedResponse(double interval,
                                                    const SteeringSpringSettings& settings) {
    const auto springStep = settings.stiffness * interval;
    const auto halfSpring = (.5 * interval) * springStep;
    const auto denominator = 1 + settings.damping * interval + halfSpring;
    if (!std::isfinite(springStep) || !std::isfinite(denominator))
        return {};
    return DampedResponse{springStep / denominator, (1 - halfSpring) / denominator};
}
} // namespace rgn::steering_detail
