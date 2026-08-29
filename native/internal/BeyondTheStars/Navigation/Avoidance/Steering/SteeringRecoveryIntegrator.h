#pragma once

#include <BeyondTheStars/Navigation/Avoidance/Steering/ContextSteeringModel.h>
#include <BeyondTheStars/Navigation/Avoidance/Steering/SteeringVelocitySolver.h>

#include <span>

namespace beyond_the_stars::steering_detail {

class SteeringRecoveryIntegrator final {
public:
    static void integrate(
        std::span<SteeringAgent> agents,
        const SteeringSelection& selection,
        const ContextSteeringSettings& settings);
};

} // namespace beyond_the_stars::steering_detail
