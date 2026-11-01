#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <ostream>

namespace rgn::test_lab::test::ground {

// Owned facts of the first strictly best NATIVE dynamic assessment observed in
// this fit, not the selected command, support permission or an apply grant.
// Copies retain only values after input/delegate/profile/observer destruction.
// Source position is the driver's navigation anchor, not an inferred body pose.
struct DriverSelectionWitness {
    std::size_t evaluation;
    NavigationMotionControl control;
    Vec3 sourcePosition;
    Vec3 sourceVelocity;
    Vec3 sourceAcceleration;
    Vec3 position;
    Vec3 velocity;
    float interval;
    float maximumSpeed;
    float maximumAcceleration;
    float maximumDeceleration;
    float maximumJerk;
    double violation;
};

// Test-only observer of the actual driver calls, not another search or replay.
// The Ground consumer supplies the same immutable limits/observed acceleration
// as its native target. Borrow the rollout/profile for this synchronous attempt;
// no live World, controller mutation, extra integration or stored call history.
// Forward every request/work reference once, preserving order and exceptions.
// Metrics use the native dynamic-limit contract and O(1) retained/auxiliary
// storage; their arithmetic/diagnostic I/O is not included in integration credits.
// For E assessments and D=7 actuator fields: O(E*D) own arithmetic/copy work,
// O(D) owned witness storage, no own allocation/history or additional rollout.
// Copy a witness only on strict improvement; equal scores retain the first fact.
// Input/profile validity, serialized immutable lifetime and capability stay with
// the fit owner; report/getter never access the delegate or query physics again.
// Provider, stream, allocation/reclamation costs remain separate; no CPU gain.
class DriverSelectionObservation final : public motion_detail::IMotionDriverRollout {
public:
    DriverSelectionObservation(const motion_detail::IMotionDriverRollout& source,
                               const NavigationAgentProfile& limits,
                               Vec3 observedAcceleration)
        : source_(source), limits_(limits), acceleration_(observedAcceleration) {}
    [[nodiscard]] bool valid() const noexcept override {
        return source_.valid();
    }
    [[nodiscard]] motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        ++evaluations_;
        auto prediction = source_.evaluate(input, control, work);
        const double violation =
            motion_detail::drivenVelocityViolation(limits_,
                                                   input.state.linearVelocity,
                                                   acceleration_,
                                                   prediction.immediate.state.linearVelocity,
                                                   input.deltaTime);
        if (evaluations_ == 1) {
            firstViolation_ = violation;
            firstVelocity_ = prediction.immediate.state.linearVelocity;
        }
        if (violation < minimumViolation_) {
            minimumViolation_ = violation;
            witness_ = DriverSelectionWitness{evaluations_,
                                              control,
                                              input.state.transform.translation,
                                              input.state.linearVelocity,
                                              acceleration_,
                                              prediction.immediate.state.transform.translation,
                                              prediction.immediate.state.linearVelocity,
                                              input.deltaTime,
                                              limits_.maximumSpeed,
                                              limits_.maximumAcceleration,
                                              limits_.maximumDeceleration,
                                              limits_.maximumJerk,
                                              violation};
        }
        if (violation == 0)
            ++feasible_;
        return prediction;
    }
    [[nodiscard]] NavigationMotionStep
    immediate(const motion_detail::MotionDriverRolloutInput& input,
              const NavigationMotionControl& control,
              std::size_t& work) const override {
        ++finalizations_;
        return source_.immediate(input, control, work);
    }
    [[nodiscard]] motion_detail::MotionDriverControlProposal
    proposeControl(const motion_detail::MotionDriverRolloutInput& input) const override {
        return source_.proposeControl(input);
    }
    [[nodiscard]] std::optional<DriverSelectionWitness> witness() const noexcept {
        return witness_;
    }
    void report(std::ostream& output = std::cout) const {
        output << std::setprecision(std::numeric_limits<double>::max_digits10)
               << "driver_selection evaluations=" << evaluations_
               << " finalizations=" << finalizations_ << " feasible=" << feasible_
               << " first_violation=" << firstViolation_
               << " minimum_violation=" << minimumViolation_
               << " first_velocity=" << firstVelocity_.x << ',' << firstVelocity_.y << ','
               << firstVelocity_.z << '\n';
        if (!witness_)
            return;
        const auto& fact = *witness_;
        const auto acceleration = (fact.velocity - fact.sourceVelocity) / fact.interval;
        const auto jerk = (acceleration - fact.sourceAcceleration) / fact.interval;
        const auto magnitude = [](Vec3 value) {
            return std::hypot(double(value.x), double(value.y), double(value.z));
        };
        output << "driver_selection_source evaluation=" << fact.evaluation
               << " position=" << fact.sourcePosition.x << ',' << fact.sourcePosition.y << ','
               << fact.sourcePosition.z << " velocity=" << fact.sourceVelocity.x << ','
               << fact.sourceVelocity.y << ',' << fact.sourceVelocity.z
               << " acceleration=" << fact.sourceAcceleration.x << ',' << fact.sourceAcceleration.y
               << ',' << fact.sourceAcceleration.z << " interval=" << fact.interval
               << " maximum_speed=" << fact.maximumSpeed
               << " maximum_acceleration=" << fact.maximumAcceleration
               << " maximum_deceleration=" << fact.maximumDeceleration
               << " maximum_jerk=" << fact.maximumJerk << '\n';
        output << "driver_selection_best evaluation=" << fact.evaluation
               << " control=" << fact.control.throttle << ',' << fact.control.brake << ','
               << fact.control.steering << ',' << fact.control.pitch << ',' << fact.control.yaw
               << ',' << fact.control.roll << ',' << fact.control.lift
               << " position=" << fact.position.x << ',' << fact.position.y << ','
               << fact.position.z << " velocity=" << fact.velocity.x << ',' << fact.velocity.y
               << ',' << fact.velocity.z << " speed=" << magnitude(fact.velocity)
               << " acceleration=" << magnitude(acceleration) << " jerk=" << magnitude(jerk)
               << " violation=" << fact.violation << '\n';
    }

private:
    const motion_detail::IMotionDriverRollout& source_;
    const NavigationAgentProfile& limits_;
    const Vec3 acceleration_;
    mutable std::size_t evaluations_{}, finalizations_{}, feasible_{};
    mutable double firstViolation_{std::numeric_limits<double>::infinity()};
    mutable double minimumViolation_{std::numeric_limits<double>::infinity()};
    mutable Vec3 firstVelocity_{};
    mutable std::optional<DriverSelectionWitness> witness_;
};
// Explicit finite refusal probe, separately requested by the owning fixture.
// Reuses its rollout/configuration/credits; never publishes a sampled control.
// For G supplied grid samples, O(G) calls and O(1) auxiliary state; backend and
// stream/allocation/reclamation costs retain their owners. Original order/data
// preserved; extraction only, not a new solver or optimization.
inline void reportDriverRefusal(const MovementController& cursor,
                                const motion_detail::IMotionDriverRollout& rollout,
                                const NavigationDrivenState& observed,
                                const NavigationDrivenSettings& config,
                                float deltaTime) {
    const motion_detail::MotionDriverRolloutInput input{
        config.driver, config.environment, observed.motion.state, deltaTime};
    double minimum = std::numeric_limits<double>::infinity();
    std::size_t evaluations{}, feasible{}, supported{};
    const auto evaluate = [&](const NavigationMotionControl& command) {
        const auto step = rollout.immediate(input, command, evaluations);
        const auto violation =
            motion_detail::drivenVelocityViolation(cursor.agent(),
                                                   observed.motion.state.linearVelocity,
                                                   observed.observedAcceleration,
                                                   step.state.linearVelocity,
                                                   deltaTime);
        minimum = std::min(minimum, violation);
        if (violation != 0)
            return;
        ++feasible;
        const auto* plan = cursor.motionPlan();
        if (plan->constraint()->permitsSegment(observed.motion.state.transform.translation,
                                               step.state.transform.translation,
                                               plan->clearanceRadius()))
            ++supported;
    };
    evaluate(observed.control);
    const auto previousViolation = minimum;
    // Finite diagnostic grid only: a witness proves existence for this source;
    // no witness proves neither infeasibility nor universal solver completeness.
    // Never applied or substituted for the rejected production candidate.
    for (float x : {-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F})
        for (float y : {-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F})
            for (float z : {-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F}) {
                NavigationMotionControl command;
                command.throttle = x;
                command.steering = y;
                command.lift = z;
                evaluate(command);
            }
    std::cout << "ground_attempt_witness samples=" << evaluations
              << " previous_violation=" << previousViolation << " minimum_violation=" << minimum
              << " feasible=" << feasible << " supported=" << supported << '\n';
}
} // namespace rgn::test_lab::test::ground
