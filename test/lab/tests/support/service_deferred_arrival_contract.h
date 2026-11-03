#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <type_traits>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_arrival_service.h"
#include "ground_arrival_source.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_terminal_execution.h"
#include "ground_tracking_continuation.h"
#include "ground_tracking_contract.h"
#include "ground_tracking_service.h"
#include "ground_world_fixture.h"
#include "physical_preparation_contract.h"
#include "service_capture_contract.h"
#include "service_tracking_stop_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_deferred_arrival {
using namespace physics_detail;
using namespace ground;
using Mode = service_tracking_stop::Mode;
using Continuation = service_tracking_stop::Continuation;

// One exclusive region grant, derived from the immutable build bounds, before
// execution. It reserves the entire enclosing sphere for this SINGLE agent,
// rather than forecasting/renewing a selected path each frame. This is not a
// dense/optimal reservation or continuous-physics certificate. Two structural
// endpoints bound its explicit lifetime; no runtime budget/default is enlarged.
inline std::shared_ptr<NavigationReservations>
regionGrant(const GroundFixtureSource& source, const Scenario& scenario, Vec3 offset, float start) {
    NavigationReservationSettings settings;
    settings.maximumAgents = 1;
    settings.maximumPoints = 2;
    auto result = std::make_shared<NavigationReservations>(settings);
    const auto center = source.bounds.center() + offset;
    const auto bodyRadius = scenario.agent.radius + scenario.agent.halfHeight;
    const auto radius = source.bounds.extent().length() + bodyRadius;
    const std::array points{
        NavigationTimedPoint{center, double(start)},
        NavigationTimedPoint{
            center, double(start) + double(scenario.maximumSteps) * double(scenario.timeStep)}};
    require(result->advance(1, double(start)) == ReservationStatus::success
                && result->reserve(1, 1, radius, points).status == ReservationStatus::success,
            "whole build region exclusively reserved for this finite single-agent journey");
    return result;
}

// Fixture-only resource scope around arrival SEARCH, after the real deferred
// choice. A typed candidate refusal must choose the retained stop before Native
// admission; the scope never renews credits or retries an admitted/refused body.
class SearchScope final : public motion_detail::IDrivenMovementPreparation {
public:
    SearchScope(const motion_detail::IDrivenMovementPreparation& source,
                PhysicsBranchWork& work,
                bool limit)
        : source_(source), work_(work), limit_(limit) {}
    bool valid() const noexcept override {
        return source_.valid();
    }
    NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        const auto invoke = [&] {
            return source_.prepare(controller, settings, observed, interval, origin);
        };
        return limit_ ? work_.withReserved(work_.remaining(), invoke) : invoke();
    }

private:
    const motion_detail::IDrivenMovementPreparation& source_;
    PhysicsBranchWork& work_;
    bool limit_;
};
struct Counts {
    std::size_t tracking{}, stopping{}, arrival{};
    bool completed{};
    std::size_t total() const {
        return tracking + stopping + arrival;
    }
};

inline void reusedFacts(service_tracking_stop::Context& f) {
    Continuation continuation{GroundClampedStoppingFamily{}};
    const auto state = f.journey.world.state();
    const auto time = float(f.journey.elapsed) * f.journey.scenario.timeStep;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    const auto closed = attempt.preview().linearSource();
    require(bool(closed), "claim guard owns its actual closed source");
    NavigationDrivenState observed;
    observed.motion.state = linearMotionState(*closed, f.journey.offset);
    observed.observedAcceleration =
        (state.velocity - f.journey.previousVelocity) / f.journey.scenario.timeStep;
    observed.control = f.journey.control;
    MovementController unsupported;
    GroundTrackingPreparation selected;
    selected.choice = GroundTrackingChoice::deferred;
    GroundArrivalServiceFacts facts;
    facts.choice = GroundArrivalServiceChoice::candidateRefused;
    GroundTrackingStopPreparation stopping;
    Continuation::StopSlot stopSlot;
    GroundArrivalSlot arrivalSlot;
    std::optional<GroundArrivalExecution> execution;
    const auto remaining = f.journey.scenario.maximumSteps;
    GroundTrackingServicePreparation tracking{continuation,
                                              f.source(),
                                              attempt,
                                              f.map,
                                              state,
                                              f.goal,
                                              0,
                                              0,
                                              remaining,
                                              selected,
                                              stopSlot,
                                              stopping};
    const GroundCapturedArrivalSource source{f.journey.work,
                                             f.journey.control,
                                             f.journey.offset,
                                             f.journey.terminalApproachSteps,
                                             f.journey.scenario.timeStep,
                                             f.journey.settings.tracking.arrivalTolerance,
                                             f.journey.dynamics().driver.sweeps,
                                             std::cout};
    GroundArrivalServicePreparation arrival{continuation,
                                            source,
                                            execution,
                                            arrivalSlot,
                                            facts,
                                            attempt,
                                            f.map,
                                            f.goal,
                                            observed.observedAcceleration,
                                            remaining,
                                            f.journey.neutralPreviewSteps};
    GroundStoppingServicePreparation stop{continuation,
                                          attempt,
                                          stopSlot,
                                          f.map,
                                          state,
                                          observed.observedAcceleration,
                                          f.journey.offset,
                                          remaining,
                                          stopping};
    physical_preparation::CountedPreparation trackingCount{tracking}, arrivalCount{arrival},
        stopCount{stop};
    GroundJourneyServicePreparation composition{
        trackingCount, arrivalCount, stopCount, selected, facts, false};
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::hostParking};
    const auto work = f.journey.work.used();
    const auto dynamics = f.journey.dynamics();
    const auto refused =
        composition.prepare(unsupported, dynamics, observed, f.journey.scenario.timeStep, origin);
    require(refused.status == NavigationDrivenStatus::unsupportedPlan && !origin
                && selected.choice == GroundTrackingChoice::refused && trackingCount.calls == 1
                && arrivalCount.calls == 0 && stopCount.calls == 0
                && facts.choice == GroundArrivalServiceChoice::candidateRefused,
            "new tracking claim cannot dispatch prior facts or erase an unused producer's facts");
    const auto second =
        arrival.prepare(unsupported, dynamics, observed, f.journey.scenario.timeStep, origin);
    require(second.status == NavigationDrivenStatus::unsupportedPlan
                && facts.choice == GroundArrivalServiceChoice::unavailable && !origin
                && f.journey.work.used() == work && !attempt.applicationConsumed()
                && sameInputState(state, f.journey.world.state()) && !stopSlot && !arrivalSlot,
            "arrival claim clears old refusal facts without replay, lease or World effects");
    std::cout << "service_deferred_arrival_claim_guard checks=2\n";
}

struct Frame {
    service_tracking_stop::Context& f;
    Continuation& continuation;
    std::optional<GroundArrivalExecution>& execution;
    std::size_t remaining;
    PhysicsState source;
    float interval, time;
    PhysicsWorldAttempt attempt;
    Continuation::StopSlot stopSlot;
    GroundArrivalSlot arrivalSlot;
    GroundTrackingPreparation selected;
    GroundTrackingStopPreparation stopping;
    GroundArrivalServiceFacts arrival;
    NavigationDrivenState observed;
    std::optional<NavigationServiceOutput> output;
    std::optional<NavigationDrivenStepReceipt> receipt;
    engine_detail::ServiceMovementCompletion completion;
    bool active;

    Frame(service_tracking_stop::Context& context,
          Continuation& owner,
          std::optional<GroundArrivalExecution>& terminal,
          std::size_t tick)
        : f(context), continuation(owner), execution(terminal),
          remaining(f.journey.scenario.maximumSteps - tick), source(f.journey.world.state()),
          interval(f.journey.scenario.timeStep), time(float(f.journey.elapsed) * interval),
          attempt(f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time),
          active(bool(execution)) {
        const auto closed = attempt.preview().linearSource();
        require(bool(closed), "frame owns one actual closed physical source");
        observed.motion.state = linearMotionState(*closed, f.journey.offset);
        observed.observedAcceleration = (source.velocity - f.journey.previousVelocity) / interval;
        observed.control = f.journey.control;
    }
    void publish(Mode mode, bool searchLimited) {
        GroundTrackingServicePreparation tracking{continuation,
                                                  f.source(),
                                                  attempt,
                                                  f.map,
                                                  source,
                                                  f.goal,
                                                  0,
                                                  f.journey.elapsed,
                                                  remaining,
                                                  selected,
                                                  stopSlot,
                                                  stopping};
        const GroundCapturedArrivalSource arrivalSource{
            f.journey.work,
            f.journey.control,
            f.journey.offset,
            f.journey.terminalApproachSteps,
            interval,
            f.journey.settings.tracking.arrivalTolerance,
            f.journey.dynamics().driver.sweeps,
            std::cout};
        GroundArrivalServicePreparation terminal{continuation,
                                                 arrivalSource,
                                                 execution,
                                                 arrivalSlot,
                                                 arrival,
                                                 attempt,
                                                 f.map,
                                                 f.goal,
                                                 observed.observedAcceleration,
                                                 remaining,
                                                 f.journey.neutralPreviewSteps};
        GroundStoppingServicePreparation stop{continuation,
                                              attempt,
                                              stopSlot,
                                              f.map,
                                              source,
                                              observed.observedAcceleration,
                                              f.journey.offset,
                                              remaining,
                                              stopping};
        SearchScope scoped{terminal, f.journey.work, searchLimited};
        physical_preparation::CountedPreparation trackingCount{tracking}, arrivalCount{scoped},
            stopCount{stop};
        GroundJourneyServicePreparation composition{
            trackingCount, arrivalCount, stopCount, selected, arrival, active};
        physical_preparation::CountedPreparation producer{composition};
        const auto dynamics = f.journey.dynamics();
        const engine_detail::ServiceDrivenPreparation input{&producer, dynamics, observed};
        require(f.reservation->advance(1, double(time)) == ReservationStatus::success,
                "exclusive grant clock follows actual observations");
        if (mode == Mode::reservation)
            require(f.reservation->advance(2, double(time)) == ReservationStatus::success,
                    "host invalidates its grant without a replacement");
        const auto invoke = [&] {
            return engine_detail::ServiceUpdate::update(f.session.service,
                                                        f.session.agent,
                                                        observed.movementState(),
                                                        interval,
                                                        &input,
                                                        nullptr,
                                                        &receipt,
                                                        &completion);
        };
        if (mode == Mode::quota)
            output.emplace(f.journey.work.withReserved(f.journey.work.remaining(), invoke));
        else
            output.emplace(invoke());
        require(
            producer.calls == 1 && trackingCount.calls == (active ? 0U : 1U)
                && arrivalCount.calls
                       == (active || selected.choice == GroundTrackingChoice::deferred ? 1U : 0U)
                && stopCount.calls
                       == (arrival.choice == GroundArrivalServiceChoice::candidateRefused ? 1U : 0U)
                && !composition.valid() && !attempt.applicationConsumed()
                && sameInputState(source, f.journey.world.state()),
            "single candidate callback composes only its typed alternatives without World effects");
    }
    bool refused(Mode mode) {
        if (mode != Mode::reservation && mode != Mode::quota)
            return false;
        require(output && !output->movement.valid && !receipt && !attempt.acknowledgedSource()
                    && active && arrival.choice == GroundArrivalServiceChoice::executing,
                "selected execution refusal cannot start another search or implicit alternative");
        if (mode == Mode::quota)
            require(arrival.step.certificate.replay.failure == PhysicsBranchFailure::workLimit,
                    "selected execution retains the original quota cause");
        else {
            const auto status = f.session.service.reservationExecutionStatus(f.session.agent);
            require(status && status->status == ReservationStatus::stale,
                    "original reservation revision refusal retained");
        }
        return true;
    }
    bool applyArrival(Mode mode) {
        service_tracking_stop::RejectGate gate;
        if (mode == Mode::stale)
            require(f.journey.world.allowSleeping(true),
                    "explicit source mutation after logical publication");
        const auto result = arrivalSlot->apply(f.journey.world,
                                               PhysicsApplicationPermission::permitted,
                                               mode == Mode::gate ? &gate : nullptr);
        const auto* actual = result.physics();
        if (actual && actual->completed()) {
            f.journey.previousVelocity = result.sourceVelocity;
            ++f.journey.elapsed;
        }
        arrivalSlot.reset(); // Executor/attempt outlive disposal, including refusal.
        if (mode == Mode::stale || mode == Mode::gate) {
            require(!result.succeeded() && !attempt.acknowledgedSource()
                        && sameInputState(source, f.journey.world.state())
                        && gate.calls == (mode == Mode::gate ? 1U : 0U),
                    "post-publication refusal preserves actual momentum and receipt boundary");
            if (mode == Mode::stale) {
                const auto* cause = result.application
                                        ? std::get_if<PhysicsBranchFailure>(&*result.application)
                                        : nullptr;
                require(cause && *cause == PhysicsBranchFailure::staleSource,
                        "raw stale-source refusal retained");
            }
            return false;
        }
        require(result.succeeded() && actual && attempt.acknowledgedSource()
                    && actual->observation.position - f.journey.offset
                           == output->driven->next.motion.state.transform.translation
                    && actual->observation.velocity
                           == output->driven->next.motion.state.linearVelocity
                    && (actual->observation.velocity - source.velocity) / interval
                           == output->driven->next.observedAcceleration,
                "arrival lease applies and acknowledges exactly the one logically published body");
        f.journey.control = output->driven->next.control;
        return true;
    }
    bool apply(Mode mode, Counts& counts) {
        require(output && output->movement.valid && output->driven && receipt
                    && receipt->origin == NavigationDrivenStepOrigin::model
                    && output->state == NavigationServiceState::followingPath
                    && output->driven->status == NavigationDrivenStatus::advanced
                    && !output->movement.reachedPathEnd,
                "finite model response never fabricates parking or logical arrival");
        if (arrivalSlot) {
            require(arrivalSlot->prepared()
                        && arrival.choice == GroundArrivalServiceChoice::executing,
                    "same fully certified arrival lease survives logical admission");
            const auto applied = applyArrival(mode);
            counts.arrival += applied ? 1U : 0U;
            return applied;
        }
        const bool tracking = !stopSlot;
        const auto applied = service_tracking_stop::apply(
            f, continuation, attempt, stopSlot, *output->driven, source, tracking, mode);
        if (tracking)
            counts.tracking += applied ? 1U : 0U;
        else
            counts.stopping += applied ? 1U : 0U;
        return applied;
    }
};

template <class Completed>
Counts execute(service_tracking_stop::Context& f,
               Mode requested,
               bool searchLimited,
               const Completed& completed) {
    Continuation continuation{GroundClampedStoppingFamily{}};
    std::optional<GroundArrivalExecution> execution;
    Counts counts;
    for (std::size_t tick = 0; tick < f.journey.scenario.maximumSteps; ++tick) {
        Frame frame{f, continuation, execution, tick};
        const auto mode = frame.active && !searchLimited ? requested : Mode::complete;
        if (mode != Mode::complete)
            require(frame.source.velocity != Vec3{},
                    "late arrival refusal starts on a moving source");
        frame.publish(mode, searchLimited);
        if (frame.refused(mode))
            return counts;
        if (!frame.apply(mode, counts))
            return counts;
        if (searchLimited && frame.arrival.choice == GroundArrivalServiceChoice::candidateRefused) {
            require(frame.arrival.step.certificate.replay.failure == PhysicsBranchFailure::workLimit
                        && !execution && counts.stopping > 0,
                    "search refusal chooses a certified retained stop before the single admission");
            return counts;
        }
        if (execution && execution->phase() == GroundTerminalPhase::completed) {
            const auto actual = f.journey.world.state();
            auto reference = f.session.referenceController(f.journey.settings);
            const auto ordered = reference.update(
                {actual.position - f.journey.offset,
                 actual.velocity,
                 (actual.velocity - f.journey.previousVelocity) / f.journey.scenario.timeStep},
                f.journey.scenario.timeStep);
            require(requested == Mode::complete && counts.tracking > 0
                        && counts.arrival
                               == f.journey.terminalApproachSteps + f.journey.neutralPreviewSteps
                        && ordered.valid && ordered.reachedPathEnd && actual.velocity == Vec3{}
                        && f.journey.previousVelocity == Vec3{},
                    "real approach and whole arrival end at the ordered goal at observed rest");
            counts.completed = true;
            completed(frame);
            return counts;
        }
        completed(frame);
    }
    require(false, "composed arrival exceeds the original fixture deadline");
    return counts;
}
// One borrowed journey scope: the original World, work ledger, finite grant
// and single-worker admission survive every explicitly authorized leg. The
// callable must finish/dispose a leg's attempt before beginning the next one
// on the SAME journey; independent owners may coexist in the host's cohort.
// and retain no borrowed owner after return. No resources/credits are reset.
template <service_capture::SessionScope Scope, class Operation>
decltype(auto)
withScopedContext(float scale, bool turn, const Scope& scope, const Operation& operation) {
    using Result = std::invoke_result_t<const Operation&, service_tracking_stop::Context&>;
    static_assert(!std::is_reference_v<Result>, "journey scope cannot return an owner borrow");
    return withSourceFixture(
        scale,
        turn,
        turn,
        false,
        SmoothingMode::linear,
        [&](const GroundFixtureSource& build,
            const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = restingSource(world, scenario);
            std::ostringstream trace;
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   PhysicsBranchWork{2 * scenario.maximumSteps * 20000},
                                   64,
                                   8,
                                   true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            const auto start = world.state().position - offset;
            const auto requestedGoal = start
                                       + (turn ? Vec3{0, -1, 0} : Vec3{1, 0, 0})
                                             * (2 * settings.tracking.arrivalTolerance);
            return scope(
                build,
                settings,
                start,
                requestedGoal,
                [&](service_capture::SessionView session) -> Result {
                    const auto plan = session.service.motionPlan(session.agent);
                    const auto goal = plan->segment(0)->path().points.back().position;
                    const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
                    auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes);
                    PhysicsWorkerBudget workers{memory, 1, 0};
                    const auto speed = scenario.agent.maximumSpeed;
                    const VelocityControlMap map{{{Vec3{speed, 0, 0},
                                                   {},
                                                   Vec3{0, speed, 0},
                                                   {},
                                                   {},
                                                   {},
                                                   Vec3{0, 0, speed}}}};
                    auto grant = regionGrant(
                        build, scenario, offset, float(journey.elapsed) * scenario.timeStep);
                    require(session.service.setReservationExecution(
                                session.agent,
                                NavigationReservationExecution{}.source(grant).owner(1, 1).body(
                                    scenario.agent.radius + scenario.agent.halfHeight, offset)),
                            "one exclusive finite region grant bound before the approach");
                    service_tracking_stop::Context f{
                        journey, session, workers, *memory, map, grant, goal, scale};
                    return operation(f);
                });
        });
}
template <class Operation>
decltype(auto) withContext(float scale, bool turn, const Operation& operation) {
    return withScopedContext(scale, turn, service_capture::OwnedSessionScope{}, operation);
}
template <class Completed>
Counts runCase(float scale, bool turn, Mode mode, bool searchLimited, const Completed& completed) {
    return withContext(scale, turn, [&](service_tracking_stop::Context& f) {
        if (mode == Mode::complete)
            reusedFacts(f);
        const auto counts = execute(f, mode, searchLimited, completed);
        require(counts.tracking > 0 && counts.completed == (mode == Mode::complete),
                "each case really approaches; only full arrivals claim completion");
        std::cout << "service_deferred_arrival_case scale=" << scale << " turn=" << turn
                  << " category=" << int(mode) << " search_limited=" << searchLimited
                  << " tracking=" << counts.tracking << " stopping=" << counts.stopping
                  << " arrival=" << counts.arrival << " complete=" << counts.completed
                  << " work=" << f.journey.work.used() << '\n';
        return counts;
    });
}
inline Counts runCase(float scale, bool turn, Mode mode, bool searchLimited) {
    return runCase(scale, turn, mode, searchLimited, [](Frame&) {});
}
inline void run() {
    std::cout << "service_deferred_arrival_contract_begin\n";
    std::size_t frames{}, completed{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            for (auto mode :
                 {Mode::complete, Mode::reservation, Mode::stale, Mode::gate, Mode::quota}) {
                const auto counts = runCase(scale, turn, mode, false);
                frames += counts.total();
                completed += counts.completed ? 1U : 0U;
            }
            frames += runCase(scale, turn, Mode::quota, true).total();
        }
    require(completed == 6, "six complete actual approaches and arrival sequences");
    std::cout << "service_deferred_arrival_contract cases=36 categories=5 complete=" << completed
              << " frames=" << frames << '\n';
}
} // namespace rgn::test_lab::test::service_deferred_arrival
