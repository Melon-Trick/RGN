#pragma once

#include <beyond_the_stars/navigation/avoidance/steering/context_steering_model.h>
#include <beyond_the_stars/navigation/avoidance/steering/steering_velocity_solver.h>

#include <span>

namespace beyond_the_stars::steering_detail {

class SteeringRecoveryIntegrator final {
public:
    static void integrate(std::span<SteeringAgent> agents,
                          const SteeringSelection& selection,
                          const ContextSteeringSettings& settings);
};

} // namespace beyond_the_stars::steering_detail
