#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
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
    struct Evaluation {
        double cost;
        bool admissible;
        double violation;
    };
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
        return Evaluation{cost, violation == 0, violation};
    };
    auto best = previous;
    const auto initial = score(best);
    double cost = initial.cost;
    double violation = initial.violation;
    constexpr std::array fields{&NavigationMotionControl::throttle,
                                &NavigationMotionControl::brake,
                                &NavigationMotionControl::steering,
                                &NavigationMotionControl::pitch,
                                &NavigationMotionControl::yaw,
                                &NavigationMotionControl::roll,
                                &NavigationMotionControl::lift};
    // At rest, a held brake and neutral controls can have identical physical cost.
    // Prefer less actuation on that exact tie so the next throttle probe can move;
    // otherwise coordinate descent remains trapped behind a fully applied brake.
    // Keep the standalone objective and all constrained feasibility tests unchanged.
    const auto effort = [&](const NavigationMotionControl& control) {
        double squared{};
        for (const auto field : fields)
            squared += double(control.*field) * double(control.*field);
        return squared;
    };
    const auto accept = [&](NavigationMotionControl candidate, Evaluation candidateScore) {
        if (target.limits && violation == 0 && !candidateScore.admissible
            && candidateScore.cost < cost) {
            const auto requested = candidate;
            float fraction = 1.F;
            for (int refinement = 0; refinement < 12 && !candidateScore.admissible; ++refinement) {
                fraction *= .5F;
                for (const auto field : fields)
                    candidate.*field = best.*field + (requested.*field - best.*field) * fraction;
                candidateScore = score(candidate);
            }
        }
        if ((violation > 0 && candidateScore.violation < violation)
            || (candidateScore.admissible
                && (candidateScore.cost < cost
                    || (target.limits && candidateScore.cost == cost
                        && effort(candidate) < effort(best))))) {
            best = candidate;
            cost = candidateScore.cost;
            violation = candidateScore.violation;
        }
    };
    accept({}, score({}));
    for (int sweep = 0; sweep < settings.sweeps; ++sweep) {
        for (const auto field : fields) {
            // Refine narrow feasible intervals around the current actuator setting.
            // Every sampled model step is counted; the public standalone fit is unchanged.
            if (target.limits && violation > 0) {
                for (float radius : {.02F, .002F, .0002F, .00002F, .000002F}) {
                    const auto local = best;
                    auto left = local, right = local;
                    left.*field = std::max(-1.F, local.*field - radius);
                    right.*field = std::min(1.F, local.*field + radius);
                    const auto lhs = score(left), rhs = score(right), mid = score(local);
                    accept(left, lhs);
                    accept(right, rhs);
                    const double curvature = lhs.violation + rhs.violation - 2 * mid.violation;
                    if (curvature > 0 && left.*field == local.*field - radius
                        && right.*field == local.*field + radius) {
                        auto optimum = local;
                        optimum.*field =
                            std::clamp(local.*field
                                           + float(.5 * double(radius)
                                                   * (lhs.violation - rhs.violation) / curvature),
                                       -1.F,
                                       1.F);
                        accept(optimum, score(optimum));
                    }
                }
            }
            const auto centre = best;
            const bool feasibility = violation > 0;
            const auto merit = [&](Evaluation evaluation) {
                return feasibility ? evaluation.violation : evaluation.cost;
            };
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
                const double a = 2 * (merit(edgeCost) - 2 * merit(middleCost) + merit(zeroCost));
                const double b = merit(edgeCost) - merit(zeroCost) - a;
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
    if (!std::isfinite(cost) || violation > 0)
        return {result, false};
    result.control = best;
    result.motion = rollout.immediate(input, best, result.modelSteps);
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
