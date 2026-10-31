#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_search.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace rgn {
bool NavigationMotionDriverSettings::valid() const noexcept {
    return std::isfinite(horizon) && horizon >= .01F && horizon <= 2.F && predictionSteps >= 1
           && predictionSteps <= 16 && sweeps >= 1 && sweeps <= 4
           && std::isfinite(orientationWeight) && orientationWeight >= 0
           && std::isfinite(angularVelocityWeight) && angularVelocityWeight >= 0;
}
motion_detail::MotionDriverFit
motion_detail::driveMotionTarget(const IMotionDriverRollout& rollout,
                                 const NavigationMotionDriverSettings& settings,
                                 const NavigationMotionEnvironment& environment,
                                 const NavigationMotionState& state,
                                 NavigationMotionControl previous,
                                 const MotionDriverTarget& target,
                                 float deltaTime) {
    if (!settings.valid() || !rollout.valid() || !target.velocity.finite()
        || !target.forward.finite() || !target.angularVelocity.finite()
        || !motion_detail::validMotionRequest(state, previous, environment, deltaTime))
        throw std::invalid_argument("invalid motion driver request");
    NavigationMotionDriverResult result;
    const MotionDriverRolloutInput input{settings, environment, state, deltaTime};
    const float scale = std::max(1.F, target.velocity.lengthSquared());
    const auto score = [&](const NavigationMotionControl& control) {
        const auto prediction = rollout.evaluate(input, control, result.modelSteps);
        const auto& predicted = prediction.horizon;
        const auto& immediate = prediction.immediate;
        // The controller command is for this tick. Predicting its velocity over the whole
        // horizon would erase small jerk-limited commands and repeatedly stall at rest.
        // A soft horizon objective starts releasing acceleration before the speed cap.
        // Held controls are not a feasibility certificate: the next tick refits them.
        const double horizonExcess = target.limits
                                         ? std::max(0.,
                                                    double(predicted.linearVelocity.length())
                                                        - double(target.limits->maximumSpeed))
                                         : 0;
        const double cost =
            horizonExcess * horizonExcess / double(scale)
            + static_cast<double>((immediate.state.linearVelocity - target.velocity).lengthSquared()
                                  / scale)
            + settings.orientationWeight
                  * static_cast<double>(
                      (predicted.transform.forward - target.forward).lengthSquared())
            + settings.angularVelocityWeight
                  * static_cast<double>(
                      (predicted.angularVelocity - target.angularVelocity).lengthSquared());
        if (!std::isfinite(cost))
            throw std::runtime_error("non-finite motion prediction");
        const double violation =
            target.limits ? motion_detail::drivenVelocityViolation(*target.limits,
                                                                   state.linearVelocity,
                                                                   target.observedAcceleration,
                                                                   immediate.state.linearVelocity,
                                                                   deltaTime)
                          : 0;
        return motion_detail::MotionControlScore{cost, violation == 0, violation};
    };
    const auto selection = motion_detail::selectMotionControl(
        score, previous, settings.sweeps, target.limits != nullptr);
    if (!std::isfinite(selection.score.cost) || selection.score.violation > 0)
        return {result, false};
    result.control = selection.control;
    result.motion = rollout.immediate(input, selection.control, result.modelSteps);
    return {result, true};
}
bool motion_detail::StatelessMotionDriverRollout::valid() const noexcept {
    return model_.valid();
}
NavigationMotionStep
motion_detail::StatelessMotionDriverRollout::advance(const NavigationMotionState& state,
                                                     const NavigationMotionControl& control,
                                                     const NavigationMotionEnvironment& environment,
                                                     float deltaTime,
                                                     std::size_t& work) const {
    ++work;
    auto step = model_.step(state, control, environment, deltaTime);
    motion_detail::requireValidMotionStep(step);
    return step;
}
motion_detail::MotionDriverPrediction
motion_detail::StatelessMotionDriverRollout::evaluate(const MotionDriverRolloutInput& input,
                                                      const NavigationMotionControl& control,
                                                      std::size_t& work) const {
    auto predicted = input.state;
    const float dt = input.settings.horizon / static_cast<float>(input.settings.predictionSteps);
    for (int i = 0; i < input.settings.predictionSteps; ++i)
        predicted = advance(predicted, control, input.environment, dt, work).state;
    // The immediate branch starts from the source, never the horizon endpoint.
    // Preserve the model call/validation order of the original driver.
    return {predicted, immediate(input, control, work)};
}
NavigationMotionStep
motion_detail::StatelessMotionDriverRollout::immediate(const MotionDriverRolloutInput& input,
                                                       const NavigationMotionControl& control,
                                                       std::size_t& work) const {
    return advance(input.state, control, input.environment, input.deltaTime, work);
}
motion_detail::MotionDriverFit
motion_detail::driveMotionTarget(const INavigationMotionModel& model,
                                 const NavigationMotionDriverSettings& settings,
                                 const NavigationMotionEnvironment& environment,
                                 const NavigationMotionState& state,
                                 NavigationMotionControl previous,
                                 const MotionDriverTarget& target,
                                 float deltaTime) {
    const StatelessMotionDriverRollout rollout{model};
    return driveMotionTarget(rollout, settings, environment, state, previous, target, deltaTime);
}
NavigationMotionDriverResult driveMotionModel(const INavigationMotionModel& model,
                                              const NavigationMotionDriverSettings& settings,
                                              const NavigationMotionEnvironment& environment,
                                              const NavigationMotionState& state,
                                              NavigationMotionControl previous,
                                              Vec3 desiredVelocity,
                                              float deltaTime) {
    const auto forward = desiredVelocity.lengthSquared() > .01F ? desiredVelocity.normalized()
                                                                : state.transform.forward;
    return motion_detail::driveMotionTarget(model,
                                            settings,
                                            environment,
                                            state,
                                            previous,
                                            {desiredVelocity, forward, {}},
                                            deltaTime)
        .result;
}
} // namespace rgn
