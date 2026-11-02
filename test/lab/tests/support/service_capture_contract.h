#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>

#include "../../src/physics/context.h"
#include "../../src/physics/driven_prediction.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_world_fixture.h"
#include "physical_preparation_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_capture {
using namespace physics_detail;
using ground::require;
using physical_preparation::Fixture;
using physical_preparation::Outcome;

// Independent Service consumer of the SAME immutable fixture build inputs.
// No second World, copied configuration, alternate route algorithm or model
// shim. The prototype controller below only prepares a reference under rollback;
// Service owns logical execution, WorldAttempt alone applies the physical body.
// Pure reference construction shared by owning and borrowed fixture sessions.
inline MovementController referenceController(const NavigationService& service,
                                              NavigationAgentHandle agent,
                                              const NavigationAgentSettings& settings) {
    MovementController result{settings.profile(), settings.tracking};
    const auto plan = service.motionPlan(agent);
    require(plan && plan->segmentCount() == 1 && plan->segment(0)
                && result.setMotionPlan(*plan->segment(0)),
            "direct reference uses the identical immutable Service leaf");
    return result;
}
// Borrowed session contract: this stable Service and generational agent outlive
// every synchronous use. No ownership, registration, authority or quota is
// acquired by copying the view; the host serializes all participating owners.
struct SessionView {
    NavigationService& service;
    NavigationAgentHandle agent;
    MovementController referenceController(const NavigationAgentSettings& settings) const {
        return service_capture::referenceController(service, agent, settings);
    }
};
inline SessionView registerSession(NavigationService& service,
                                   const ground::GroundFixtureSource& source,
                                   const NavigationAgentSettings& settings,
                                   Vec3 start,
                                   Vec3 goal) {
    auto provider = std::make_shared<GroundNavigationProvider>();
    require(bool(provider->build(source.terrain.geometry(), source.bounds, source.settings))
                && bool(service.registerProvider(provider)),
            "service provider uses original terrain, bounds and build configuration");
    const auto handle =
        service.registerAgent(settings.profile(), settings.tracking, settings.observation);
    require(bool(handle), "service owns the same configured physical profile");
    require(bool(service.navigate(*handle, start, goal)), "service owns its ordered Ground route");
    return {service, *handle};
}
struct Session {
    NavigationService service;
    NavigationAgentHandle agent;
    Session(const ground::GroundFixtureSource& source,
            const NavigationAgentSettings& settings,
            Vec3 start,
            Vec3 goal)
        : agent(registerSession(service, source, settings, start, goal).agent) {}
    SessionView view() noexcept {
        return {service, agent};
    }
    MovementController referenceController(const NavigationAgentSettings& settings) const {
        return service_capture::referenceController(service, agent, settings);
    }
};
// Static scope port: configure the same native session and call the consumer
// synchronously with its view. Owners outlive the callback; no borrowed result
// may escape. Only composition selects own-Service versus shared-Service life.
struct OwnedSessionScope {
    template <class Operation>
    decltype(auto) operator()(const ground::GroundFixtureSource& source,
                              const NavigationAgentSettings& settings,
                              Vec3 start,
                              Vec3 goal,
                              const Operation& operation) const {
        Session session{source, settings, start, goal};
        return operation(session.view());
    }
};
struct BorrowedSessionScope {
    NavigationService& service;
    template <class Operation>
    decltype(auto) operator()(const ground::GroundFixtureSource& source,
                              const NavigationAgentSettings& settings,
                              Vec3 start,
                              Vec3 goal,
                              const Operation& operation) const {
        return operation(registerSession(service, source, settings, start, goal));
    }
};
template <class Scope>
concept SessionScope = requires(const Scope& scope,
                                const ground::GroundFixtureSource& source,
                                const NavigationAgentSettings& settings,
                                Vec3 point,
                                int (*consume)(SessionView)) {
    { scope(source, settings, point, point, consume) } -> std::same_as<int>;
};
static_assert(SessionScope<OwnedSessionScope> && SessionScope<BorrowedSessionScope>);

inline bool admitted(Session& session, Fixture& f, Outcome outcome) {
    require(session.service.setReservationExecution(session.agent,
                                                    physical_preparation::reservation(f, outcome)),
            "same native reservation gate bound to Service");
    PhysicsDrivenMovementPreparation captured{
        f.attempt.preview(), f.input.original, f.input.control, f.input.anchorOffset};
    physical_preparation::CountedPreparation producer{captured};
    auto settings = f.input.settings;
    if (outcome == Outcome::sourceMismatch)
        settings.environment.gravity += Vec3{f.scale, 0, 0};
    const engine_detail::ServiceDrivenPreparation input{&producer, settings, f.input.observed};
    std::optional<NavigationDrivenStepReceipt> receipt{
        NavigationDrivenStepReceipt{NavigationDrivenStepOrigin::hostParking, std::nullopt}};
    const auto before = f.journey.work.used();
    const auto invoke = [&] {
        return engine_detail::ServiceUpdate::update(session.service,
                                                    session.agent,
                                                    f.input.observed.movementState(),
                                                    f.input.interval,
                                                    &input,
                                                    nullptr,
                                                    &receipt);
    };
    try {
        const auto result = outcome == Outcome::quota
                                ? f.journey.work.withReserved(f.journey.work.remaining(), invoke)
                                : invoke();
        require(outcome != Outcome::quota && outcome != Outcome::sourceMismatch,
                "raw source/quota refusal propagates without a candidate or retry");
        require(producer.calls == 1 && f.journey.work.used() - before == f.referenceWork,
                "Service adds neither an evaluation nor a physics credit to direct preparation");
        if (outcome == Outcome::reservationRefusal) {
            const auto refusal = session.service.reservationExecutionStatus(session.agent);
            require(refusal && refusal->status == ReservationStatus::conflict && !receipt
                        && !result.movement.valid && !f.attempt.applicationConsumed(),
                    "raw reservation conflict publishes no applicable physical proposal");
            return false;
        }
        require(
            result.movement.valid && result.driven && receipt
                && receipt->origin == NavigationDrivenStepOrigin::model
                && receipt->constraint == f.cursor.motionPlan()->constraintStamp()
                && result.driven->modelSteps == f.reference.modelSteps
                && physical_preparation::bodyValues(result.driven->next)
                       == physical_preparation::bodyValues(f.reference.next),
            "Service stages preserve exact captured body, control, work and terrain provenance");
        // This receipt is LOGICAL publication only. The common actual-apply
        // contract may still refuse a live-source mutation with no World step;
        // do not invent Service/World atomicity, acknowledgement or a retry.
        return physical_preparation::apply(f, *result.driven, outcome);
    } catch (const PhysicsRolloutError& error) {
        require(outcome == Outcome::quota && error.cause == PhysicsBranchFailure::workLimit
                    && !receipt && producer.calls == 1 && f.journey.work.used() == before,
                "original work refusal preserves spent reference credits without application");
    } catch (const std::invalid_argument&) {
        require(outcome == Outcome::sourceMismatch && !receipt && producer.calls == 1
                    && f.journey.work.used() >= before && !f.attempt.applicationConsumed(),
                "closed-source mismatch remains its original exception, not a fallback model");
    }
    return false;
}

inline bool runServiceCase(float scale, bool turn, Outcome outcome) {
    return ground::withSourceFixture(
        scale,
        turn,
        turn,
        false,
        turn ? SmoothingMode::gradientDescentNaturalSpline : SmoothingMode::linear,
        [&](const ground::GroundFixtureSource& buildSource,
            const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = ground::restingSource(world, scenario);
            std::ostringstream trace;
            ground::AttemptJourney journey{
                scenario, settings, engine, agent, world, offset, trace, PhysicsBranchWork{20000}};
            const auto source = world.state();
            Session session{buildSource, settings, source.position - offset, scenario.agent.goal};
            auto cursor = session.referenceController(settings);
            const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const float time = float(setup.ticks) * scenario.timeStep;
            PhysicsWorldAttempt attempt{world, workers, *memory, journey.work, 16384, 0, time};
            const auto speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            const PhysicsMotionDriverRollout rollout{attempt.preview(), map, offset};
            NavigationDrivenState observed;
            observed.motion.state = rollout.sourceState();
            observed.observedAcceleration = (source.velocity - setup.previous) / scenario.timeStep;
            const auto dynamics = journey.dynamics();
            const PhysicsDrivenPreparationInput input{
                rollout, dynamics, observed, map, offset, scenario.timeStep, nullptr};
            NavigationDrivenMovement expected;
            Fixture f{journey, cursor, attempt, input, expected, 0, time, scale};
            const auto before = journey.work.used();
            expected = physical_preparation::reference(f);
            f.referenceWork = journey.work.used() - before;
            require(
                f.referenceWork > 0 && sameInputState(source, world.state()),
                "independent reference spends cumulative work without advancing the actual World");
            const bool applied = admitted(session, f, outcome);
            require(applied == (outcome == Outcome::applied),
                    "only live-source admitted application advances physics");
            if (!applied)
                require(sameInputState(source, world.state()) && !attempt.acknowledgedSource(),
                        "refusal never invents actual movement or physical acknowledgement");
            std::cout << "service_capture_case scale=" << scale << " turn=" << turn
                      << " category=" << int(outcome) << " applied=" << applied
                      << " reference_work=" << f.referenceWork << " work=" << journey.work.used()
                      << '\n';
            return applied;
        });
}
inline void run() {
    std::cout << "service_capture_contract_begin\n";
    std::size_t applications{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (auto outcome : {Outcome::applied,
                                 Outcome::reservationRefusal,
                                 Outcome::staleApplication,
                                 Outcome::quota,
                                 Outcome::sourceMismatch})
                applications += runServiceCase(scale, turn, outcome) ? 1U : 0U;
    require(applications == 6,
            "six actual acknowledgements through Service in thirty five-category cases");
    std::cout << "service_capture_contract variants=30 categories=5 applications=6\n";
}
} // namespace rgn::test_lab::test::service_capture
