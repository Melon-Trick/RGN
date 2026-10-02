#pragma once

#include <rgn/motion/avoidance/steering/context_steering_model.h>
#include <rgn/motion/avoidance/steering/steering_velocity_solver.h>

#include <span>

namespace rgn::steering_detail {

class SteeringRecoveryIntegrator final {
public:
    static void integrate(std::span<SteeringAgent> agents,
                          const SteeringSelection& selection,
                          const ContextSteeringSettings& settings);
};

} // namespace rgn::steering_detail
