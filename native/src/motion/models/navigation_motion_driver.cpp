#include <beyond_the_stars/motion/models/motion_model_validation.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace beyond_the_stars {
bool NavigationMotionDriverSettings::valid() const noexcept {
    return std::isfinite(horizon) && horizon >= .01F && horizon <= 2.F && predictionSteps >= 1
           && predictionSteps <= 16 && sweeps >= 1 && sweeps <= 4
           && std::isfinite(orientationWeight) && orientationWeight >= 0
           && std::isfinite(angularVelocityWeight) && angularVelocityWeight >= 0;
}
NavigationMotionDriverResult driveMotionModel(const INavigationMotionModel& model,
                                              const NavigationMotionDriverSettings& settings,
                                              const NavigationMotionEnvironment& environment,
                                              const NavigationMotionState& state,
                                              NavigationMotionControl previous,
                                              Vec3 desiredVelocity,
                                              float deltaTime) {
    if (!settings.valid() || !model.valid() || !desiredVelocity.finite()
        || !motion_detail::validMotionRequest(state, previous, environment, deltaTime))
        throw std::invalid_argument("invalid motion driver request");
    NavigationMotionDriverResult result;
    const auto run =
        [&](const NavigationMotionState& input, const NavigationMotionControl& control, float dt) {
            ++result.modelSteps;
            auto step = model.step(input, control, environment, dt);
            motion_detail::requireValidMotionStep(step);
            return step;
        };
    const float scale = std::max(1.F, desiredVelocity.lengthSquared());
    const auto desiredForward = desiredVelocity.lengthSquared() > .01F
                                    ? desiredVelocity.normalized()
                                    : state.transform.forward;
    const auto score = [&](const NavigationMotionControl& control) {
        auto predicted = state;
        const float dt = settings.horizon / static_cast<float>(settings.predictionSteps);
        for (int i = 0; i < settings.predictionSteps; ++i)
            predicted = run(predicted, control, dt).state;
        // The controller command is for this tick. Predicting its velocity over the whole
        // horizon would erase small jerk-limited commands and repeatedly stall at rest.
        const auto immediate = run(state, control, deltaTime);
        const double cost =
            static_cast<double>((immediate.state.linearVelocity - desiredVelocity).lengthSquared()
                                / scale)
            + settings.orientationWeight
                  * static_cast<double>(
                      (predicted.transform.forward - desiredForward).lengthSquared())
            + settings.angularVelocityWeight
                  * static_cast<double>(predicted.angularVelocity.lengthSquared());
        if (!std::isfinite(cost))
            throw std::runtime_error("non-finite motion prediction");
        return cost;
    };
    auto best = previous;
    double cost = score(best);
    const auto accept = [&](NavigationMotionControl candidate, double candidateCost) {
        if (candidateCost < cost) {
            best = candidate;
            cost = candidateCost;
        }
    };
    accept({}, score({}));
    constexpr std::array fields{&NavigationMotionControl::throttle,
                                &NavigationMotionControl::brake,
                                &NavigationMotionControl::steering,
                                &NavigationMotionControl::pitch,
                                &NavigationMotionControl::yaw,
                                &NavigationMotionControl::roll,
                                &NavigationMotionControl::lift};
    for (int sweep = 0; sweep < settings.sweeps; ++sweep) {
        for (const auto field : fields) {
            const auto centre = best;
            auto zero = centre;
            zero.*field = 0;
            const auto zeroCost = score(zero);
            accept(zero, zeroCost);
            // Fit each sign separately: built-ins deliberately ignore negative throttle/brake.
            // A single parabola across that actuator dead zone can wrongly choose no movement.
            for (float sign : {-1.F, 1.F}) {
                constexpr float probe = .0625F;
                auto middle = centre, edge = centre, saturated = centre;
                middle.*field = sign * probe * .5F;
                edge.*field = sign * probe;
                saturated.*field = sign;
                accept(saturated, score(saturated));
                const auto middleCost = score(middle), edgeCost = score(edge);
                accept(middle, middleCost);
                accept(edge, edgeCost);
                const double a = 2 * (edgeCost - 2 * middleCost + zeroCost);
                const double b = edgeCost - zeroCost - a;
                if (a > 1.e-12) {
                    auto candidate = centre;
                    candidate.*field = sign
                                       * static_cast<float>(std::clamp(
                                           static_cast<double>(probe) * -b / (2 * a), 0., 1.));
                    accept(candidate, score(candidate));
                }
            }
        }
    }
    result.control = best;
    result.motion = run(state, best, deltaTime);
    return result;
}
} // namespace beyond_the_stars
