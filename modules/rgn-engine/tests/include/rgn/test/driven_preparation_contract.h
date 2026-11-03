#pragma once

#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>

namespace rgn::test::driven_preparation_contract {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
enum class Outcome {
    accepted,
    invalidSource,
    producerRefusal,
    reservationRefusal,
    throws
};
struct Failure {};

// Independent bounded translation producer, deliberately without an
// INavigationMotionModel. One deterministic integration plus native swept
// support, then provisional tracking. The fixture's real debit survives refusal
// and throws; no World or external application is performed by this test port.
class ScriptPreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    explicit ScriptPreparation(Outcome outcome) : outcome_(outcome) {}
    [[nodiscard]] bool valid() const noexcept override {
        return outcome_ != Outcome::invalidSource;
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings&,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        motion_detail::ControllerStepTransaction transaction{controller};
        ++calls;
        ++charged;
        NavigationDrivenMovement result;
        result.modelSteps = 1;
        result.next = observed;
        result.next.motion.state.transform.translation +=
            observed.motion.state.linearVelocity * interval;
        const auto source = observed.movementState();
        auto intent =
            motion_detail::ControllerIntentAccess::follow(controller, source, interval, false);
        const auto* plan = controller.motionPlan();
        require(intent.valid && plan && plan->constraint()
                    && plan->constraint()->permitsSegment(
                        source.position,
                        result.next.motion.state.transform.translation,
                        plan->clearanceRadius()),
                "script candidate uses a real ordered intent and swept native support");
        motion_detail::ControllerIntentAccess::record(controller, source, intent, interval);
        if (outcome_ == Outcome::throws)
            throw Failure{};
        if (outcome_ == Outcome::producerRefusal) {
            result.status = NavigationDrivenStatus::commandRejected;
            return result;
        }
        intent.desiredVelocity = result.next.motion.state.linearVelocity;
        intent.desiredAcceleration = {};
        intent.desiredJerk = {};
        intent.desiredSpeed = intent.desiredVelocity.length();
        intent.desiredDirection = intent.desiredVelocity.normalized(0);
        result.movement = intent;
        result.status = NavigationDrivenStatus::advanced;
        origin = NavigationDrivenStepOrigin::model;
        transaction.commit();
        return result;
    }
    mutable std::size_t calls{}, charged{};

private:
    Outcome outcome_;
};

inline void unchanged(const MovementController& current, const MovementController& before) {
    const auto a = current.progress(), b = before.progress();
    require(a.status == b.status && a.pathPointIndex == b.pathPointIndex
                && a.secondsWithoutProgress == b.secondsWithoutProgress
                && a.referenceRemainingDistance == b.referenceRemainingDistance,
            "failed admission preserves controller progress");
}

template <class MakeController>
void runCase(MakeController& make, float scale, float sign, Outcome outcome) {
    const Vec3 start{-3 * sign * scale, .125F * scale, 0};
    const Vec3 goal{-start.x, start.y, 0};
    auto controller = make(start, goal);
    const auto baseline = snapshotMotionController(controller);
    require(bool(baseline), "owned controller checkpoint");
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = start;
    observed.motion.state.transform.forward = {sign, 0, 0};
    observed.motion.state.linearVelocity = {sign * scale, 0, 0};
    NavigationDrivenSettings settings;
    settings.environment.gravity = {};
    settings.parkingEnabled = false;
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "fixture reservation clock");
    const auto lane = outcome == Outcome::reservationRefusal ? Vec3{0, scale, 0} : Vec3{};
    const std::array schedule{NavigationTimedPoint{start + lane, 0},
                              NavigationTimedPoint{goal + lane, 6}};
    require(table->reserve(1, 1, .251F, schedule).status == ReservationStatus::success,
            "fixture reservation source");
    const auto execution = NavigationReservationExecution{}.source(table).owner(1, 1).body(.25F);
    ScriptPreparation producer{outcome};
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::actionPrediction};
    try {
        const auto result = motion_detail::executeReservedDrivenPreparation(
            controller, producer, settings, observed, execution, 1.F / 64, origin);
        require(outcome != Outcome::throws, "original producer exception propagates");
        const auto expectedCalls = outcome == Outcome::invalidSource ? 0U : 1U;
        require(producer.calls == expectedCalls && producer.charged == expectedCalls
                    && result.driven.modelSteps == producer.charged,
                "no retry or refunded producer work after admission");
        if (outcome == Outcome::accepted) {
            require(
                origin == NavigationDrivenStepOrigin::model && result.driven.movement.valid
                    && !result.waiting && result.reservation.status == ReservationStatus::success
                    && result.driven.next.motion.state.linearVelocity
                           == observed.motion.state.linearVelocity,
                "admission accepts a complete alternative producer without replacing its response");
        } else {
            require(!origin && !result.driven.movement.valid && !result.waiting,
                    "refusal publishes no applicable candidate or source receipt");
            unchanged(controller, *baseline);
        }
        if (outcome == Outcome::producerRefusal)
            require(result.driven.status == NavigationDrivenStatus::commandRejected,
                    "producer refusal cause is preserved");
        if (outcome == Outcome::reservationRefusal)
            require(result.reservation.status == ReservationStatus::conflict,
                    "reservation refusal keeps its original conflict");
    } catch (const Failure&) {
        require(outcome == Outcome::throws && producer.calls == 1 && producer.charged == 1
                    && !origin,
                "original throw and real debit survive rollback, without another invocation");
        unchanged(controller, *baseline);
    }
}

template <class MakeController>
void run(MakeController&& make) {
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (auto outcome : {Outcome::accepted,
                                 Outcome::invalidSource,
                                 Outcome::producerRefusal,
                                 Outcome::reservationRefusal,
                                 Outcome::throws})
                runCase(make, scale, sign, outcome);
    std::cout << "driven_preparation variants=30 categories=5 producers=2\n";
}
} // namespace rgn::test::driven_preparation_contract
