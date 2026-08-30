#include <beyond_the_stars/navigation/avoidance/context_steering.h>
#include <beyond_the_stars/navigation/avoidance/steering/context_steering_model.h>
#include <beyond_the_stars/navigation/avoidance/steering/steering_recovery_integrator.h>
#include <beyond_the_stars/navigation/avoidance/steering/steering_velocity_solver.h>

#include <algorithm>
#include <cstddef>
#include <span>

namespace beyond_the_stars::steering_detail {

void SteeringRecoveryIntegrator::integrate(std::span<SteeringAgent> agents,
                                           const SteeringSelection& selection,
                                           const ContextSteeringSettings& settings) {
    for (std::size_t index = 0; index < agents.size(); ++index) {
        SteeringAgent& agent = agents[index];
        if (agent.settings.externallyControlled)
            continue;
        const bool wantsMovement =
            agent.state.preferredVelocity.length() > settings.stuckSpeedThreshold;
        if (wantsMovement && !selection.hasForwardCandidate[index])
            agent.state.stuckTime += settings.timeStep;
        else
            agent.state.stuckTime = 0.0F;

        if (agent.state.stuckTime >= settings.stuckDuration) {
            agent.recoveryRemaining = settings.recoveryDuration;
            agent.state.stuckTime = 0.0F;
        }
        if (agent.recoveryRemaining > 0.0F) {
            agent.recoveryRemaining = std::max(0.0F, agent.recoveryRemaining - settings.timeStep);
        }
        agent.state.recovering = agent.recoveryRemaining > 0.0F;
        agent.state.velocity = selection.velocities[index];
        agent.state.position += selection.velocities[index] * settings.timeStep;
    }
}

} // namespace beyond_the_stars::steering_detail
