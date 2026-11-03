#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_step_transaction.h>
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

#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_continuation.h"
#include "ground_goal_contract.h"
#include "ground_step_admission.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_tracking_continuation.h"
#include "ground_tracking_contract.h"
#include "ground_tracking_service.h"
#include "ground_tracking_source.h"
#include "ground_world_fixture.h"
#include "physical_preparation_contract.h"
#include "service_capture_contract.h"
#include "service_terminal_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_tracking_stop {
using namespace physics_detail;
using namespace ground;
using Continuation = GroundTrackingContinuation<GroundClampedStoppingFamily>;
enum class Mode {
    complete,
    reservation,
    stale,
    gate,
    quota
};
enum class Step {
    tracking,
    retained,
    selected,
    continuing
};

class RejectGate final : public IGroundStepAdmission {
public:
    bool admit(const GroundStepAdmissionRequest&) const override {
        ++calls;
        return false;
    }
    mutable std::size_t calls{};
};

struct Context {
    AttemptJourney& journey;
    service_capture::SessionView session;
    const IPhysicsWorkerAdmission& workers;
    const RetainedMemoryBudget& memory;
    const VelocityControlMap& map;
    std::shared_ptr<NavigationReservations> reservation;
    Vec3 goal;
    float scale;
    GroundCapturedTrackingSource source() const {
        return {journey.scenario,
                journey.work,
                journey.previousVelocity,
                journey.control,
                journey.offset,
                journey.terminalApproachSteps,
                journey.neutralPreviewSteps,
                journey.dynamics(),
                true};
    }
};

// Forecast the same prefix and retained stop BEFORE any publication or actual
// body application. Independent reference controller is rolled back; no tube is
// widened/replaced per frame. Work stays in the parent ledger. The full prefix
// and rest-only sequence share native limits/support and the actual backend.
inline std::shared_ptr<NavigationReservations>
reference(Context& f, MovementController& cursor, Mode mode, bool late) {
    const auto source = f.journey.world.state();
    const auto time = float(f.journey.elapsed) * f.journey.scenario.timeStep;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    motion_detail::ControllerStepTransaction transaction{cursor};
    auto input = f.source();
    const auto selected = input.prepareTracking(cursor, attempt, f.map, source, f.goal, 0, 0);
    const auto& body = selected.movement;
    require(body.movement.valid && input.origin == NavigationDrivenStepOrigin::model,
            "reference selects an actual captured tracking body before any World effect");
    const auto tail = GroundClampedStoppingFamily{}({f.map,
                                                     {},
                                                     {},
                                                     f.journey.terminalApproachSteps,
                                                     f.journey.neutralPreviewSteps,
                                                     f.journey.scenario.timeStep},
                                                    body.next.motion.state.linearVelocity,
                                                    body.next.observedAcceleration);
    const GroundTrackingSequence prototype{f.map.request(body.next.control), tail};
    const auto& plan = *cursor.motionPlan();
    GroundStoppingPolicy policy{
        {cursor.agent(), *plan.constraint(), plan.clearanceRadius(), f.journey.offset}, {}};
    const auto acceleration = (source.velocity - f.journey.previousVelocity) / prototype.interval();
    const auto certificate = certifyPhysicsContinuation(
        attempt.preview(),
        source,
        acceleration,
        prototype.size(),
        prototype.interval(),
        [&](std::size_t i) { return prototype.at(i); },
        policy);
    require(certificate.accepted() && sameInputState(source, f.journey.world.state()),
            "entire reference tracking prefix and retained stop are certified without effects");
    const GroundStoppingCandidate<decltype(prototype)> candidate{prototype, certificate, 0};
    return service_terminal::reserveReference(attempt,
                                              candidate,
                                              f.journey.scenario,
                                              time,
                                              f.scale,
                                              mode == Mode::reservation && !late
                                                  ? service_terminal::Outcome::reservationRefusal
                                                  : service_terminal::Outcome::complete);
}

inline bool apply(Context& f,
                  Continuation& continuation,
                  PhysicsWorldAttempt& attempt,
                  Continuation::StopSlot& slot,
                  const NavigationDrivenMovement& body,
                  const PhysicsState& source,
                  bool tracking,
                  Mode mode) {
    RejectGate gate;
    f.journey.stepAdmission = mode == Mode::gate ? &gate : nullptr;
    const auto time = float(f.journey.elapsed) * f.journey.scenario.timeStep;
    if (mode == Mode::stale) {
        require(f.journey.world.allowSleeping(true), "explicit host mutation after publication");
        require(attempt.validateSource(f.journey.world, time) == PhysicsBranchFailure::staleSource,
                "live read-set reports the original typed stale source before host application");
    }
    bool advanced{};
    if (tracking) {
        try {
            const auto result = f.journey.applyTracking(attempt, f.map, body, source, time, f.goal);
            advanced = result != GroundTrackingApplication::refused;
        } catch (const std::runtime_error& error) {
            require(mode == Mode::stale
                        && std::string_view{error.what()}
                               == "physical application acknowledged once",
                    "only the existing unacknowledged tracking application exception is expected");
        }
        if (advanced)
            continuation.acknowledge(f.journey.world.state(), attempt.acknowledgedSource());
    } else {
        const auto result =
            continuation.applyAdvance(f.journey, attempt, slot, 0, f.journey.elapsed);
        advanced = result.succeeded();
        if (mode == Mode::stale) {
            const auto* cause = result.application
                                    ? std::get_if<PhysicsBranchFailure>(&*result.application)
                                    : nullptr;
            require(cause && *cause == PhysicsBranchFailure::staleSource,
                    "retained stop preserves the raw stale-source application refusal");
        }
    }
    f.journey.stepAdmission = nullptr;
    if (mode == Mode::gate || mode == Mode::stale) {
        require(!advanced && sameInputState(source, f.journey.world.state())
                    && !attempt.acknowledgedSource()
                    && gate.calls == (mode == Mode::gate ? 1U : 0U),
                "refused host apply neither acknowledges nor erases existing momentum");
        continuation.rejectAdvance(slot, attempt);
    } else {
        require(advanced && attempt.applicationConsumed() && attempt.acknowledgedSource()
                    && f.journey.world.state().position - f.journey.offset
                           == body.next.motion.state.transform.translation
                    && f.journey.world.state().velocity == body.next.motion.state.linearVelocity,
                "sole actual owner acknowledges exactly the published captured response");
    }
    return advanced;
}

// Fixture-only quota scope, separate from source/host application and checks.
// Invoke exactly once; all operations remain on the existing cumulative ledger.
template <class Invoke>
NavigationServiceOutput invokeFrame(Context& f, Step step, Mode mode, const Invoke& invoke) {
    if (mode == Mode::quota)
        return f.journey.work.withReserved(f.journey.work.remaining(), invoke);
    if (step != Step::selected)
        return invoke();
    // Explicit fixture scope leaves exactly the existing future-stop hold
    // available. Tracking spends none of that reserved work; its original
    // typed refusal selects the acknowledged backup before Native admission.
    // Releasing this scope refunds NO spent operation or published grant.
    const auto count = f.journey.terminalApproachSteps + f.journey.neutralPreviewSteps;
    const auto keep = Continuation::stoppingCredits(count) + 2;
    require(f.journey.work.remaining() >= keep, "fixture has the original stop reserve");
    return f.journey.work.withReserved(f.journey.work.remaining() - keep, invoke);
}
// Owned selection/publication facts, never an application permission or effect.
inline void verifyChoice(Step step,
                         Mode mode,
                         const GroundTrackingPreparation& selected,
                         const NavigationServiceOutput& output,
                         bool hasReceipt) {
    if (step == Step::selected) {
        require(selected.choice == GroundTrackingChoice::stopping
                    && selected.refusal == PhysicsBranchFailure::workLimit,
                "original typed work refusal chooses the retained stop before publication");
        if (mode == Mode::complete)
            require(output.movement.valid && hasReceipt,
                    "selected retained stop is admitted by the SAME Service callback");
    }
    if (step == Step::continuing)
        require(selected.choice == GroundTrackingChoice::stopping,
                "following frames keep the same execution without another tracking fit");
}

inline bool frame(Context& f, Continuation& continuation, Step step, Mode mode) {
    const bool tracking = step == Step::tracking;
    const bool select = step != Step::retained;
    const auto source = f.journey.world.state();
    const auto interval = f.journey.scenario.timeStep;
    const auto time = float(f.journey.elapsed) * interval;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    const auto closed = attempt.preview().linearSource();
    require(bool(closed), "each frame owns one closed source");
    NavigationDrivenState observed;
    observed.motion.state = linearMotionState(*closed, f.journey.offset);
    observed.observedAcceleration = (source.velocity - f.journey.previousVelocity) / interval;
    observed.control = f.journey.control;
    Continuation::StopSlot slot;
    GroundTrackingPreparation selected;
    GroundTrackingStopPreparation prepared;
    const auto remaining = f.journey.scenario.maximumSteps - f.journey.elapsed;
    GroundTrackingServicePreparation trackingProducer{continuation,
                                                      f.source(),
                                                      attempt,
                                                      f.map,
                                                      source,
                                                      f.goal,
                                                      0,
                                                      f.journey.elapsed,
                                                      remaining,
                                                      selected,
                                                      slot,
                                                      prepared};
    GroundStoppingServicePreparation stopProducer{continuation,
                                                  attempt,
                                                  slot,
                                                  f.map,
                                                  source,
                                                  observed.observedAcceleration,
                                                  f.journey.offset,
                                                  remaining,
                                                  prepared};
    const motion_detail::IDrivenMovementPreparation& delegate =
        select ? static_cast<const motion_detail::IDrivenMovementPreparation&>(trackingProducer)
               : static_cast<const motion_detail::IDrivenMovementPreparation&>(stopProducer);
    physical_preparation::CountedPreparation producer{delegate};
    const auto dynamics = f.journey.dynamics();
    const engine_detail::ServiceDrivenPreparation input{&producer, dynamics, observed};
    require(f.reservation->advance(1, double(time)) == ReservationStatus::success,
            "fixed reference clock advances with actual observations");
    if (mode == Mode::reservation && !tracking)
        require(f.reservation->advance(2, double(time)) == ReservationStatus::success,
                "host invalidates the original grant after actual motion without renewal");
    std::optional<NavigationDrivenStepReceipt> receipt;
    const auto invoke = [&] {
        return engine_detail::ServiceUpdate::update(f.session.service,
                                                    f.session.agent,
                                                    observed.movementState(),
                                                    interval,
                                                    &input,
                                                    nullptr,
                                                    &receipt);
    };
    const auto work = f.journey.work.used();
    const auto output = invokeFrame(f, step, mode, invoke);
    verifyChoice(step, mode, selected, output, bool(receipt));
    require(producer.calls == 1 && !delegate.valid() && !attempt.applicationConsumed()
                && sameInputState(source, f.journey.world.state()),
            "one Service callback prepares without host application or a hidden retry");
    if (mode == Mode::reservation || mode == Mode::quota) {
        require(!output.movement.valid && !receipt && !attempt.acknowledgedSource(),
                "logical refusal publishes no body permission or physical acknowledgement");
        if (mode == Mode::quota)
            require(f.journey.work.used() == work
                        && (tracking ? selected.refusal : prepared.step.certificate.replay.failure)
                               == PhysicsBranchFailure::workLimit,
                    "raw cumulative work refusal retained without executing or refunding");
        else {
            const auto status = f.session.service.reservationExecutionStatus(f.session.agent);
            require(
                status
                    && status->status
                           == (tracking ? ReservationStatus::conflict : ReservationStatus::stale),
                "original conflict/stale reservation result preserved");
        }
        continuation.rejectAdvance(slot, attempt);
        return false;
    }
    require(output.movement.valid && output.driven && receipt
                && receipt->origin == NavigationDrivenStepOrigin::model
                && output.driven->status == NavigationDrivenStatus::advanced
                && output.state == NavigationServiceState::followingPath
                && !output.movement.reachedPathEnd,
            "logical admission retains real model provenance, never indefinite parking or arrival");
    if (tracking)
        require(selected.choice == GroundTrackingChoice::tracking && selected.continuation
                    && selected.continuation->accepted(),
                "actual Service tracking controller owns a certified retained stop");
    else
        require(slot && slot->prepared() && prepared.prepared()
                    && output.driven->modelSteps == slot->result().certificate.replay.written,
                "same stop lease prepared inside Service survives until actual host apply");
    return apply(f, continuation, attempt, slot, *output.driven, source, tracking, mode);
}

inline std::size_t execute(Context& f, Mode mode, bool late, bool composed) {
    Continuation continuation{GroundClampedStoppingFamily{}};
    std::size_t frames{};
    if (mode != Mode::complete && !late) {
        require(!frame(f, continuation, Step::tracking, mode),
                "initial refusal has no actual frame");
        return frames;
    }
    require(frame(f, continuation, Step::tracking, Mode::complete)
                && f.journey.world.state().velocity != Vec3{},
            "published tracking prefix really moves before explicit retained-stop selection");
    ++frames;
    const auto count = f.journey.terminalApproachSteps + f.journey.neutralPreviewSteps;
    if (mode != Mode::complete) {
        require(!frame(f, continuation, composed ? Step::selected : Step::retained, mode),
                "late refusal preserves a moving source");
        return frames;
    }
    for (std::size_t i = 0; i < count; ++i) {
        require(frame(f,
                      continuation,
                      composed ? (i == 0 ? Step::selected : Step::continuing) : Step::retained,
                      Mode::complete),
                "every retained stop frame admitted");
        ++frames;
    }
    require(f.journey.world.state().velocity == Vec3{} && f.journey.previousVelocity == Vec3{}
                && distance(f.journey.world.state().position - f.journey.offset, f.goal)
                       > f.journey.settings.tracking.arrivalTolerance,
            "complete actual stop remains distinct from reaching the ordered destination");
    return frames;
}

inline std::size_t runCase(float scale, bool turn, Mode mode, bool late, bool composed) {
    return withSourceFixture(
        scale,
        turn,
        turn,
        false,
        SmoothingMode::linear,
        [&](const GroundFixtureSource& buildSource,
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
            service_capture::Session session{
                buildSource, settings, world.state().position - offset, scenario.agent.goal};
            auto cursor = session.referenceController(settings);
            const auto goal = cursor.motionPlan()->path().points.back().position;
            const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            Context f{journey, session.view(), workers, *memory, map, nullptr, goal, scale};
            f.reservation = reference(f, cursor, mode, late);
            require(session.service.setReservationExecution(
                        session.agent,
                        NavigationReservationExecution{}
                            .source(f.reservation)
                            .owner(1, 1)
                            .body(scenario.agent.radius + scenario.agent.halfHeight, offset)),
                    "one full immutable reference tube bound before every actual frame");
            const auto frames = execute(f, mode, late, composed);
            std::cout << (composed ? "service_selected_stop_case scale="
                                   : "service_tracking_stop_case scale=")
                      << scale << " turn=" << turn << " category=" << int(mode) << " late=" << late
                      << " frames=" << frames << " work=" << journey.work.used() << '\n';
            return frames;
        });
}
inline void run() {
    std::cout << "service_tracking_stop_contract_begin\n";
    std::size_t frames{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            frames += runCase(scale, turn, Mode::complete, false, false);
            for (bool late : {false, true})
                for (auto mode : {Mode::reservation, Mode::stale, Mode::gate, Mode::quota})
                    frames += runCase(scale, turn, mode, late, false);
        }
    require(frames == 6 * (1 + 8 + 64) + 24, "six complete prefixes/stops and24 moving refusals");
    std::cout << "service_tracking_stop_contract cases=54 categories=5 complete=6 frames=" << frames
              << '\n';
    std::cout << "service_selected_stop_contract_begin\n";
    std::size_t selectedFrames{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (auto mode :
                 {Mode::complete, Mode::reservation, Mode::stale, Mode::gate, Mode::quota})
                selectedFrames += runCase(scale, turn, mode, true, true);
    require(selectedFrames == 6 * (1 + 8 + 64) + 24,
            "six selected full stops and24 refused frames on real moving prefixes");
    std::cout << "service_selected_stop_contract cases=30 categories=5 complete=6 frames="
              << selectedFrames << '\n';
}
} // namespace rgn::test_lab::test::service_tracking_stop
