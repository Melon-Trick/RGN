#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/driven_prediction.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::physical_preparation {
using namespace physics_detail;
using ground::require;
enum class Outcome {
    applied,
    reservationRefusal,
    staleApplication,
    quota,
    sourceMismatch
};

inline auto bodyValues(const NavigationDrivenState& v) {
    return std::tie(v.motion.state.transform,
                    v.motion.state.linearVelocity,
                    v.motion.state.angularVelocity,
                    v.motion.state.engineSpeedRadians,
                    v.motion.state.gear,
                    v.motion.linearAcceleration,
                    v.motion.angularAcceleration,
                    v.motion.tractionUsage,
                    v.motion.rolloverRisk,
                    v.motion.stalled,
                    v.control.throttle,
                    v.control.brake,
                    v.control.steering,
                    v.control.pitch,
                    v.control.yaw,
                    v.control.roll,
                    v.control.lift,
                    v.observedAcceleration,
                    v.support);
}

// Count actual producer invocations without a model shim, new worker or hidden
// credit. This synchronous test decorator retains only its borrowed provider.
class CountedPreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    explicit CountedPreparation(const motion_detail::IDrivenMovementPreparation& source)
        : source_(source) {}
    [[nodiscard]] bool valid() const noexcept override {
        return source_.valid();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& cursor,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        ++calls;
        return source_.prepare(cursor, settings, observed, interval, origin);
    }
    mutable std::size_t calls{};

private:
    const motion_detail::IDrivenMovementPreparation& source_;
};

struct Fixture {
    ground::AttemptJourney& journey;
    MovementController& cursor;
    PhysicsWorldAttempt& attempt;
    const PhysicsDrivenPreparationInput& input;
    const NavigationDrivenMovement& reference;
    std::size_t referenceWork;
    float time, scale;
};

inline NavigationDrivenMovement reference(Fixture& fixture) {
    motion_detail::ControllerStepTransaction rollback{fixture.cursor};
    std::optional<NavigationDrivenStepOrigin> origin;
    const auto result = preparePhysicalDrivenMovement(
        fixture.cursor, fixture.attempt.preview(), fixture.input, &origin);
    require(result.step.movement.movement.valid && !result.step.deferredIntent
                && origin == NavigationDrivenStepOrigin::model,
            "direct captured preparation supplies a complete independent reference");
    return result.step.movement;
}

inline bool apply(Fixture& f, const NavigationDrivenMovement& candidate, Outcome outcome) {
    if (outcome == Outcome::staleApplication)
        require(f.journey.world.allowSleeping(true), "explicit host mutation before application");
    const auto before = f.journey.world.state();
    const auto result = f.attempt.apply(f.journey.world,
                                        f.input.control.request(candidate.next.control),
                                        f.time,
                                        f.input.interval,
                                        PhysicsApplicationPermission::permitted);
    if (outcome == Outcome::staleApplication) {
        const auto* refusal = std::get_if<PhysicsBranchFailure>(&result);
        require(refusal && *refusal == PhysicsBranchFailure::staleSource
                    && f.attempt.applicationConsumed() && !f.attempt.acknowledgedSource()
                    && sameInputState(before, f.journey.world.state()),
                "logical admission never bypasses live source refusal or advances physics");
        return false;
    }
    const auto* receipt = std::get_if<PhysicsStepResult>(&result);
    require(receipt && receipt->succeeded() && f.attempt.acknowledgedSource()
                && receipt->observation.position - f.input.anchorOffset
                       == candidate.next.motion.state.transform.translation
                && receipt->observation.velocity == candidate.next.motion.state.linearVelocity
                && (receipt->observation.velocity - before.velocity) / f.input.interval
                       == candidate.next.observedAcceleration,
            "one real application exactly acknowledges the captured candidate and derivative");
    return true;
}

inline NavigationReservationExecution reservation(Fixture& f, Outcome outcome) {
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, double(f.time)) == ReservationStatus::success,
            "reservation clock matches capture");
    const auto lane = outcome == Outcome::reservationRefusal ? Vec3{0, f.scale, 0} : Vec3{};
    const auto center = f.input.observed.motion.state.transform.translation + f.input.anchorOffset;
    const auto next = f.reference.next.motion.state.transform.translation + f.input.anchorOffset;
    const std::array points{
        NavigationTimedPoint{center + lane, double(f.time)},
        NavigationTimedPoint{next + lane, double(f.time) + double(f.input.interval)}};
    // The vertical capsule fits in this sphere; no body-radius under-approximation.
    const auto radius = f.journey.scenario.agent.radius + f.journey.scenario.agent.halfHeight;
    require(table->reserve(1, 1, radius, points).status == ReservationStatus::success,
            "explicit exact one-step physical reservation");
    return NavigationReservationExecution{}.source(table).owner(1, 1).body(radius,
                                                                           f.input.anchorOffset);
}

inline bool admitted(Fixture& f, Outcome outcome) {
    PhysicsDrivenMovementPreparation captured{
        f.attempt.preview(), f.input.original, f.input.control, f.input.anchorOffset};
    CountedPreparation producer{captured};
    const auto execution = reservation(f, outcome);
    auto settings = f.input.settings;
    if (outcome == Outcome::sourceMismatch)
        settings.environment.gravity += Vec3{f.scale, 0, 0};
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::actionPrediction};
    const auto used = f.journey.work.used();
    const auto invoke = [&] {
        return motion_detail::executeReservedDrivenPreparation(
            f.cursor, producer, settings, f.input.observed, execution, f.input.interval, origin);
    };
    try {
        const auto candidate = outcome == Outcome::quota
                                   ? f.journey.work.withReserved(f.journey.work.remaining(), invoke)
                                   : invoke();
        require(outcome != Outcome::quota && outcome != Outcome::sourceMismatch,
                "source and quota failures propagate before an applicable candidate");
        require(
            producer.calls == 1 && candidate.driven.modelSteps == f.reference.modelSteps
                && f.journey.work.used() - used == f.referenceWork,
            "shared admission performs one identical preparation without refund or extra rollout");
        if (outcome == Outcome::reservationRefusal) {
            require(candidate.reservation.status == ReservationStatus::conflict && !origin
                        && !candidate.driven.movement.valid && !f.attempt.applicationConsumed(),
                    "reservation refusal retains work and publishes no physical command");
            return false;
        }
        require(
            candidate.reservation.status == ReservationStatus::success && !candidate.waiting
                && candidate.driven.movement.valid && origin == NavigationDrivenStepOrigin::model
                && bodyValues(candidate.driven.next) == bodyValues(f.reference.next),
            "alternative captured producer retains the exact body and control through admission");
        return apply(f, candidate.driven, outcome);
    } catch (const PhysicsRolloutError& error) {
        require(outcome == Outcome::quota && error.cause == PhysicsBranchFailure::workLimit
                    && !origin && producer.calls == 1 && f.journey.work.used() == used,
                "raw work refusal neither retries nor refunds the prior independent reference");
    } catch (const std::invalid_argument&) {
        require(outcome == Outcome::sourceMismatch && !origin && producer.calls == 1
                    && f.journey.work.used() >= used && !f.attempt.applicationConsumed(),
                "closed-source incompatibility preserves its original failure without fallback");
    }
    return false;
}

inline bool runCase(float scale, bool turn, Outcome outcome) {
    return ground::withFixture(
        scale,
        turn,
        turn,
        false,
        turn ? SmoothingMode::gradientDescentNaturalSpline : SmoothingMode::linear,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = ground::restingSource(world, scenario);
            std::ostringstream trace;
            ground::AttemptJourney journey{
                scenario, settings, engine, agent, world, offset, trace, PhysicsBranchWork{20000}};
            auto cursor = journey.controller(scenario.agent.goal);
            const auto source = world.state();
            const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const float time = float(setup.ticks) * scenario.timeStep;
            PhysicsWorldAttempt attempt{world, workers, *memory, journey.work, 16384, 0, time};
            const float speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            const PhysicsMotionDriverRollout original{attempt.preview(), map, offset};
            NavigationDrivenState observed;
            observed.motion.state = original.sourceState();
            observed.observedAcceleration = (source.velocity - setup.previous) / scenario.timeStep;
            const auto dynamics = journey.dynamics();
            const PhysicsDrivenPreparationInput input{
                original, dynamics, observed, map, offset, scenario.timeStep, nullptr};
            NavigationDrivenMovement expected;
            Fixture f{journey, cursor, attempt, input, expected, 0, time, scale};
            const auto before = journey.work.used();
            expected = reference(f);
            f.referenceWork = journey.work.used() - before;
            require(f.referenceWork > 0 && sameInputState(source, world.state()),
                    "independent reference spends actual cumulative work without moving World");
            const auto progress = cursor.progress();
            bool applied{};
            {
                motion_detail::ControllerStepTransaction publication{cursor};
                applied = admitted(f, outcome);
                if (applied)
                    publication.commit();
            }
            require(applied == (outcome == Outcome::applied),
                    "only accepted live-source application advances World");
            if (!applied) {
                const auto after = cursor.progress();
                require(sameInputState(source, world.state()) && progress.status == after.status
                            && progress.pathPointIndex == after.pathPointIndex
                            && progress.secondsWithoutProgress == after.secondsWithoutProgress
                            && progress.referenceRemainingDistance
                                   == after.referenceRemainingDistance,
                        "refused physical publication restores tracking without consuming a body "
                        "update");
            }
            std::cout << "physical_preparation_case scale=" << scale << " turn=" << turn
                      << " category=" << int(outcome) << " applied=" << applied
                      << " reference_work=" << f.referenceWork << " work=" << journey.work.used()
                      << '\n';
            return applied;
        });
}

inline void run() {
    std::cout << "physical_preparation_contract_begin\n";
    std::size_t applications{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (auto outcome : {Outcome::applied,
                                 Outcome::reservationRefusal,
                                 Outcome::staleApplication,
                                 Outcome::quota,
                                 Outcome::sourceMismatch})
                applications += runCase(scale, turn, outcome) ? 1U : 0U;
    require(applications == 6, "six actual physical applications among thirty five-category cases");
    std::cout << "physical_preparation_contract variants=30 categories=5 applications=6\n";
}
} // namespace rgn::test_lab::test::physical_preparation
