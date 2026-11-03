#pragma once

#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test/driven_preparation_contract.h>

#include <iostream>
#include <limits>
#include <optional>

namespace rgn::test::driven_response_contract {
using driven_preparation_contract::require;
using driven_preparation_contract::unchanged;
enum class Outcome {
    model,
    parked,
    hostCapture,
    invalidBody,
    supportRefusal
};

template <class MakeController>
void runCase(MakeController& make, float scale, float sign, Outcome outcome) {
    const Vec3 start{-3 * sign * scale, .125F * scale, 0};
    auto controller = make(start, {-start.x, start.y, 0});
    const auto baseline = snapshotMotionController(controller);
    require(bool(baseline), "response fixture checkpoint");
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = start;
    observed.motion.state.transform.forward = {sign, 0, 0};
    const float interval = 1.F / 64;
    auto next = observed;
    if (outcome != Outcome::parked) {
        next.motion.state.linearVelocity = {sign * .001F * scale, 0, 0};
        next.observedAcceleration = next.motion.state.linearVelocity / interval;
        next.motion.linearAcceleration = next.observedAcceleration;
        next.motion.state.transform.translation += next.motion.state.linearVelocity * interval;
    }
    require(motion_detail::permitsDrivenVelocity(
                controller.agent(), {}, {}, next.motion.state.linearVelocity, interval),
            "complete body fixture obeys the existing native dynamic contract");
    if (outcome == Outcome::invalidBody)
        next.motion.state.linearVelocity.x = std::numeric_limits<float>::quiet_NaN();
    if (outcome == Outcome::supportRefusal)
        next.motion.state.transform.translation = {1000, 0, 0};
    const auto source = outcome == Outcome::parked || outcome == Outcome::hostCapture
                            ? NavigationDrivenStepOrigin::hostParking
                            : NavigationDrivenStepOrigin::model;
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::actionPrediction};
    NavigationDrivenMovement result;
    {
        motion_detail::ControllerStepTransaction rollback{controller};
        const auto intent = motion_detail::ControllerIntentAccess::follow(
            controller, observed.movementState(), interval, false);
        require(intent.valid, "same controller provides its ordered intent before body completion");
        result = motion_detail::completeDrivenStep(
            controller, observed, intent, next, source, 7, interval, &origin);
        if (result.movement.valid)
            rollback.commit();
    }
    require(result.modelSteps == 7,
            "finalization preserves supplied work without evaluating a backend");
    const bool accepted = outcome != Outcome::invalidBody && outcome != Outcome::supportRefusal;
    require(result.movement.valid == accepted && bool(origin) == accepted,
            "only complete supported bodies publish movement and origin");
    if (accepted) {
        require(origin == source
                    && result.next.motion.state.transform == next.motion.state.transform
                    && result.next.motion.state.linearVelocity == next.motion.state.linearVelocity,
                "completion preserves exact supplied body and computational origin");
        require(
            result.status
                == (outcome == Outcome::parked ? NavigationDrivenStatus::parked
                                               : NavigationDrivenStatus::advanced),
            "host capture with acceleration remains advanced; only settled host hold is parked");
        require(result.movement.desiredVelocity == next.motion.state.linearVelocity
                    && result.movement.desiredAcceleration == next.observedAcceleration,
                "published command describes certified physical response, not geometric intent "
                "velocity");
    } else {
        require(result.status
                    == (outcome == Outcome::invalidBody ? NavigationDrivenStatus::invalidRequest
                                                        : NavigationDrivenStatus::supportRejected),
                "intrinsic and swept-support refusals remain distinct");
        unchanged(controller, *baseline);
    }
    std::cout << "driven_response_case scale=" << scale << " sign=" << sign
              << " category=" << int(outcome) << " accepted=" << accepted
              << " work=" << result.modelSteps << '\n';
}
template <class MakeController>
void run(MakeController make) {
    std::cout << "driven_response_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (auto outcome : {Outcome::model,
                                 Outcome::parked,
                                 Outcome::hostCapture,
                                 Outcome::invalidBody,
                                 Outcome::supportRefusal})
                runCase(make, scale, sign, outcome);
    std::cout << "driven_response_contract cases=30 categories=5\n";
}
} // namespace rgn::test::driven_response_contract
