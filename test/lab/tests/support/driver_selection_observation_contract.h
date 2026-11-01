#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#include "driver_selection_observation.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
struct DriverObservationFailure {};

// Controlled protocol response, not another navigation/physics implementation.
// The explicit two/one fixture credits verify forwarding and exception work;
// real Jolt replays and their ledger are checked separately by existing tests.
class DriverObservationFixture final : public motion_detail::IMotionDriverRollout {
public:
    Vec3 velocity;
    bool available{true}, failEvaluation{}, failImmediate{};
    mutable std::size_t evaluations{}, finalizations{};
    mutable NavigationMotionControl lastControl;
    mutable float lastInterval{};
    mutable std::size_t proposals{};
    motion_detail::MotionDriverControlProposal offer;
    [[nodiscard]] bool valid() const noexcept override {
        return available;
    }
    [[nodiscard]] motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        ++evaluations;
        work += 2;
        lastControl = control;
        lastInterval = input.deltaTime;
        if (failEvaluation)
            throw DriverObservationFailure{};
        const auto step = response(input);
        auto horizon = step.state;
        horizon.transform.translation =
            input.state.transform.translation + velocity * input.settings.horizon;
        return {horizon, step};
    }
    [[nodiscard]] NavigationMotionStep
    immediate(const motion_detail::MotionDriverRolloutInput& input,
              const NavigationMotionControl& control,
              std::size_t& work) const override {
        ++finalizations;
        ++work;
        lastControl = control;
        lastInterval = input.deltaTime;
        if (failImmediate)
            throw DriverObservationFailure{};
        return response(input);
    }
    motion_detail::MotionDriverControlProposal
    proposeControl(const motion_detail::MotionDriverRolloutInput&) const override {
        ++proposals;
        return offer;
    }

private:
    [[nodiscard]] NavigationMotionStep
    response(const motion_detail::MotionDriverRolloutInput& input) const {
        NavigationMotionStep result;
        result.state = input.state;
        result.state.transform.translation += velocity * input.deltaTime;
        result.state.linearVelocity = velocity;
        result.linearAcceleration = (velocity - input.state.linearVelocity) / input.deltaTime;
        return result;
    }
};

inline bool sameObservedControl(const NavigationMotionControl& a,
                                const NavigationMotionControl& b) {
    return a.throttle == b.throttle && a.brake == b.brake && a.steering == b.steering
           && a.pitch == b.pitch && a.yaw == b.yaw && a.roll == b.roll && a.lift == b.lift;
}

inline void driverWitnessFailure(DriverSelectionObservation& observed,
                                 DriverObservationFixture& source,
                                 const motion_detail::MotionDriverRolloutInput& input,
                                 const NavigationMotionControl& control,
                                 std::size_t& work,
                                 bool immediate) {
    const auto before = work;
    const auto old = observed.witness();
    source.failEvaluation = !immediate;
    source.failImmediate = immediate;
    bool caught{};
    try {
        if (immediate)
            static_cast<void>(observed.immediate(input, control, work));
        else
            static_cast<void>(observed.evaluate(input, control, work));
    } catch (const DriverObservationFailure&) {
        caught = true;
    }
    const auto now = observed.witness();
    requireInputs(caught && work - before == (immediate ? 1U : 2U) && bool(now) == bool(old)
                      && (!old
                          || (now->evaluation == old->evaluation && now->velocity == old->velocity
                              && sameObservedControl(now->control, old->control))),
                  "original failure/work propagate without an invented or changed witness");
    source.failEvaluation = false;
    source.failImmediate = false;
}

inline void driverWitnessCase(float scale, float sign, float interval) {
    std::optional<DriverSelectionWitness> retained;
    {
        NavigationMotionDriverSettings settings;
        NavigationMotionEnvironment environment;
        NavigationMotionState state;
        state.transform.translation = {3 * sign * scale, scale, 0};
        NavigationAgentProfile limits;
        limits.maximumSpeed = scale;
        limits.maximumAcceleration = 4 * scale / interval;
        limits.maximumDeceleration = limits.maximumAcceleration;
        limits.maximumJerk = 8 * scale / (interval * interval);
        DriverObservationFixture source;
        source.velocity = {2 * sign * scale, 0, 0};
        DriverSelectionObservation observed{source, limits, {}};
        const motion_detail::MotionDriverRolloutInput input{settings, environment, state, interval};
        NavigationMotionControl control;
        control.throttle = sign;
        control.brake = .25F;
        control.steering = -.5F;
        control.pitch = .125F;
        control.yaw = -.25F;
        control.roll = .375F;
        control.lift = .5F;
        std::size_t work{};
        std::ostringstream empty;
        observed.report(empty);
        requireInputs(!observed.witness()
                          && empty.str().find("driver_selection_source ") == std::string::npos
                          && source.evaluations == 0 && source.finalizations == 0 && work == 0,
                      "report without a completed assessment invents no sample or work");
        source.available = false;
        requireInputs(!observed.valid(), "validity delegates without synthesizing a capability");
        source.available = true;
        requireInputs(observed.valid(), "available capability is forwarded");
        source.offer = {motion_detail::MotionDriverProposalStatus::available, control};
        const auto offer = observed.proposeControl(input);
        requireInputs(
            offer.status == motion_detail::MotionDriverProposalStatus::available
                && sameObservedControl(offer.control, control) && source.proposals == 1
                && work == 0,
            "transparent observer forwards optional control capability without model work");
        driverWitnessFailure(observed, source, input, control, work, false);
        const auto prediction = observed.evaluate(input, control, work);
        const auto first = observed.witness();
        requireInputs(first && first->evaluation == 2
                          && first->violation == 2. * double(scale) * double(scale)
                          && first->velocity == source.velocity && first->sourceVelocity == Vec3{}
                          && first->position
                                 == state.transform.translation + source.velocity * interval
                          && prediction.horizon.linearVelocity == source.velocity
                          && prediction.horizon.transform.translation
                                 == state.transform.translation + source.velocity * settings.horizon
                          && prediction.immediate.state.linearVelocity == source.velocity
                          && source.lastInterval == interval
                          && sameObservedControl(source.lastControl, control) && work == 4
                          && source.evaluations == 2,
                      "exact request/source/response forwarded once with original charged work");
        source.velocity *= .75F;
        static_cast<void>(observed.evaluate(input, control, work));
        const auto improved = observed.witness();
        control.throttle *= .5F;
        static_cast<void>(observed.evaluate(input, control, work));
        requireInputs(improved && observed.witness()->evaluation == improved->evaluation
                          && improved->violation < first->violation
                          && sameObservedControl(observed.witness()->control, improved->control),
                      "strict improvement replaces the witness; equal scores retain the first");
        source.velocity = {.5F * sign * scale, 0, 0};
        static_cast<void>(observed.evaluate(input, control, work));
        retained = observed.witness();
        requireInputs(retained && retained->violation == 0 && retained->evaluation == 5
                          && retained->maximumSpeed == scale && retained->interval == interval,
                      "native-admissible witness is a fact, not a geometry/application grant");
        const auto final = observed.immediate(input, control, work);
        requireInputs(final.state.linearVelocity == source.velocity && work == 11
                          && source.evaluations == 5 && source.finalizations == 1
                          && observed.witness()->evaluation == 5,
                      "finalization forwards once and does not overwrite an evaluated witness");
        driverWitnessFailure(observed, source, input, control, work, false);
        driverWitnessFailure(observed, source, input, control, work, true);
        const auto before = work;
        std::ostringstream report;
        observed.report(report);
        requireInputs(
            work == before && source.evaluations == 6 && source.finalizations == 2
                && report.str().find("driver_selection_source evaluation=5 ") != std::string::npos
                && report.str().find("driver_selection_best evaluation=5 ") != std::string::npos,
            "rendering reports captured facts without reevaluation or extra credits");
    }
    requireInputs(retained && retained->sourcePosition == Vec3{3 * sign * scale, scale, 0}
                      && retained->sourceVelocity == Vec3{}
                      && retained->sourceAcceleration == Vec3{}
                      && retained->velocity == Vec3{.5F * sign * scale, 0, 0}
                      && retained->maximumSpeed == scale
                      && retained->maximumAcceleration == 4 * scale / interval
                      && retained->maximumJerk == 8 * scale / (interval * interval),
                  "owned witness survives all producer, input, profile and delegate lifetimes");
}

inline void driverSelectionObservationContracts() {
    for (float scale : std::array{.5F, 1.F, 2.F})
        for (float sign : std::array{-1.F, 1.F})
            for (float interval : std::array{1.F / 64, 1.F / 128})
                driverWitnessCase(scale, sign, interval);
    std::cout << "driver_selection_witness_contract variants=12 categories=5 witness_bytes="
              << sizeof(DriverSelectionWitness) << '\n';
}
} // namespace rgn::test_lab::test::ground
