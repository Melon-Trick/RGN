#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace rgn::test::driver_proposal_contract {
inline void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
struct ProposalFailure {};
inline bool sameControl(const NavigationMotionControl& a, const NavigationMotionControl& b) {
    return a.throttle == b.throttle && a.brake == b.brake && a.steering == b.steering
           && a.pitch == b.pitch && a.yaw == b.yaw && a.roll == b.roll && a.lift == b.lift;
}
struct Inputs {
    NavigationAgentProfile limits;
    NavigationMotionDriverSettings settings;
    NavigationMotionEnvironment environment;
    NavigationMotionState state;
    motion_detail::MotionDriverTarget target;
    float interval{1.F / 64};
    Inputs(float scale, float sign) {
        limits.maximumSpeed = scale;
        limits.maximumAcceleration = 64 * scale;
        limits.maximumDeceleration = 64 * scale;
        limits.maximumJerk = 4096 * scale;
        settings.horizon = interval;
        settings.predictionSteps = 1;
        settings.sweeps = 1;
        settings.orientationWeight = 0;
        settings.angularVelocityWeight = 0;
        state.transform.translation = {3 * sign * scale, scale, 0};
        target.velocity = {.25F * sign * scale, 0, 0};
        target.forward = state.transform.forward;
        target.limits = &limits;
    }
};
// Static opaque actuator law with one non-stencil control key. Before/after the
// proposal the SAME key has the same response; no stateful source switch makes
// the test pass. Fixture units count its horizon/immediate integrations.
class Provider final : public motion_detail::IMotionDriverRollout {
public:
    float scale, sign;
    NavigationMotionControl key{.3125F, .4375F, -.6875F, .15625F, -.28125F, .59375F, -.8125F};
    motion_detail::MotionDriverProposalStatus status{
        motion_detail::MotionDriverProposalStatus::unsupported};
    bool ordinary{}, badKey{}, invalidControl{}, throwProposal{}, throwEvaluation{};
    mutable std::size_t evaluations{}, finalizations{}, proposals{}, charged{};
    Provider(float extent, float direction) : scale(extent), sign(direction) {}
    void reset() const {
        evaluations = finalizations = proposals = charged = 0;
    }
    bool valid() const noexcept override {
        return true;
    }
    motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        ++evaluations;
        work += 2;
        charged += 2;
        if (throwEvaluation && sameControl(control, key))
            throw ProposalFailure{};
        const auto step = response(input, control);
        auto horizon = step.state;
        horizon.transform.translation =
            input.state.transform.translation + step.state.linearVelocity * input.settings.horizon;
        return {horizon, step};
    }
    NavigationMotionStep immediate(const motion_detail::MotionDriverRolloutInput& input,
                                   const NavigationMotionControl& control,
                                   std::size_t& work) const override {
        ++finalizations;
        ++work;
        ++charged;
        return response(input, control);
    }
    motion_detail::MotionDriverControlProposal
    proposeControl(const motion_detail::MotionDriverRolloutInput&) const override {
        ++proposals;
        if (throwProposal)
            throw ProposalFailure{};
        auto control = key;
        if (invalidControl)
            control.throttle = 2;
        return {status, control};
    }

private:
    NavigationMotionStep response(const motion_detail::MotionDriverRolloutInput& input,
                                  const NavigationMotionControl& control) const {
        const bool valid = ordinary || (!badKey && sameControl(control, key));
        NavigationMotionStep step;
        step.state = input.state;
        step.state.linearVelocity = {(valid ? .5F : 2.F) * scale * sign, 0, 0};
        step.state.transform.translation += step.state.linearVelocity * input.deltaTime;
        step.linearAcceleration =
            (step.state.linearVelocity - input.state.linearVelocity) / input.deltaTime;
        return step;
    }
};
inline motion_detail::MotionDriverFit fit(const Provider& source, const Inputs& input) {
    return motion_detail::driveMotionTarget(
        source, input.settings, input.environment, input.state, {}, input.target, input.interval);
}
struct Deny final : motion_detail::IMotionDriverConstraint {
    mutable std::size_t calls{};
    double
    violation(const NavigationMotionState&, const NavigationMotionStep&, float) const override {
        ++calls;
        return 1;
    }
};
template <class Error>
inline void expectFailure(const Provider& source, const Inputs& input, std::size_t work) {
    bool caught{};
    try {
        static_cast<void>(fit(source, input));
    } catch (const Error&) {
        caught = true;
    }
    require(caught && source.proposals == 1 && source.charged == work && source.finalizations == 0,
            "proposal failures preserve type/work and cannot retry or finalize");
}
inline void ordinaryCase(Provider& source, const Inputs& input) {
    source.ordinary = true;
    source.reset();
    const auto before = fit(source, input);
    const auto calls = source.evaluations;
    source.status = motion_detail::MotionDriverProposalStatus::available;
    source.reset();
    const auto after = fit(source, input);
    require(before.admissible && after.admissible && source.proposals == 0
                && source.evaluations == calls
                && before.result.modelSteps == after.result.modelSteps
                && sameControl(before.result.control, after.result.control)
                && before.result.motion.state.linearVelocity
                       == after.result.motion.state.linearVelocity,
            "previously accepted fits never query a proposal and preserve all work/results");
    source.ordinary = false;
}
inline void gatesAndErrors(Provider& source, const Inputs& input, std::size_t originalWork) {
    source.reset();
    Deny denied;
    const auto rejected = motion_detail::driveMotionTarget(source,
                                                           input.settings,
                                                           input.environment,
                                                           input.state,
                                                           {},
                                                           input.target,
                                                           input.interval,
                                                           denied);
    require(!rejected.admissible && denied.calls == 1 && source.finalizations == 0
                && source.charged == originalWork + 2,
            "additional policy remains mandatory after native gate");
    source.badKey = true;
    source.reset();
    denied.calls = 0;
    const auto native = motion_detail::driveMotionTarget(source,
                                                         input.settings,
                                                         input.environment,
                                                         input.state,
                                                         {},
                                                         input.target,
                                                         input.interval,
                                                         denied);
    require(
        !native.admissible && denied.calls == 0 && source.charged == originalWork + 2,
        "offered control cannot bypass native dynamics or query a later policy on native refusal");
    source.badKey = false;
    source.invalidControl = true;
    source.reset();
    expectFailure<std::invalid_argument>(source, input, originalWork);
    source.invalidControl = false;
    source.status = static_cast<motion_detail::MotionDriverProposalStatus>(255);
    source.reset();
    expectFailure<std::invalid_argument>(source, input, originalWork);
    source.status = motion_detail::MotionDriverProposalStatus::available;
    source.throwProposal = true;
    source.reset();
    expectFailure<ProposalFailure>(source, input, originalWork);
    source.throwProposal = false;
    source.throwEvaluation = true;
    source.reset();
    expectFailure<ProposalFailure>(source, input, originalWork + 2);
    source.throwEvaluation = false;
}
inline void one(float scale, float sign) {
    std::optional<motion_detail::MotionDriverFit> retained;
    {
        const Inputs input{scale, sign};
        Provider source{scale, sign};
        const auto original = fit(source, input);
        const auto work = original.result.modelSteps;
        require(!original.admissible && source.proposals == 1 && source.finalizations == 0
                    && source.charged == work,
                "unsupported proposal preserves bounded sampled refusal");
        source.status = motion_detail::MotionDriverProposalStatus::unavailable;
        source.reset();
        const auto unavailable = fit(source, input);
        require(!unavailable.admissible && unavailable.result.modelSteps == work
                    && source.proposals == 1,
                "unavailable normalized offer does not introduce another model query");
        source.status = motion_detail::MotionDriverProposalStatus::available;
        source.reset();
        retained = fit(source, input);
        require(
            retained->admissible && sameControl(retained->result.control, source.key)
                && retained->result.modelSteps == work + 3 && source.charged == work + 3
                && source.proposals == 1 && source.finalizations == 1,
            "one available offer is evaluated then independently finalized with actual credits");
        gatesAndErrors(source, input, work);
        ordinaryCase(source, input);
    }
    require(retained && retained->admissible
                && retained->result.motion.state.linearVelocity == Vec3{.5F * scale * sign, 0, 0},
            "returned control/response owns its values after all input/provider lifetimes");
}
inline void run() {
    for (float scale : std::array{.5F, 1.F, 2.F})
        for (float sign : std::array{-1.F, 1.F})
            one(scale, sign);
    std::cout << "motion_driver_proposal variants=6 categories=5\n";
}
} // namespace rgn::test::driver_proposal_contract
