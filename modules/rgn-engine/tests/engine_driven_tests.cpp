#include <rgn/engine/execution/driven_step_access.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/driven_step_origin.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_transition.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>
using namespace rgn;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
constexpr float dt = 1.F / 60.F;
auto commandValues(const MovementCommand& value) {
    return std::tie(value.desiredDirection,
                    value.desiredVelocity,
                    value.desiredAcceleration,
                    value.desiredJerk,
                    value.desiredForward,
                    value.desiredUp,
                    value.target,
                    value.desiredSpeed,
                    value.remainingDistance,
                    value.pathPointIndex,
                    value.reachedPathEnd,
                    value.valid);
}
auto bodyValues(const NavigationDrivenState& value) {
    return std::tie(value.motion.state.transform,
                    value.motion.state.linearVelocity,
                    value.motion.state.angularVelocity,
                    value.motion.state.engineSpeedRadians,
                    value.motion.state.gear,
                    value.motion.linearAcceleration,
                    value.motion.angularAcceleration,
                    value.motion.tractionUsage,
                    value.motion.rolloverRisk,
                    value.motion.stalled,
                    value.control.throttle,
                    value.control.brake,
                    value.control.steering,
                    value.control.pitch,
                    value.control.yaw,
                    value.control.roll,
                    value.control.lift,
                    value.observedAcceleration,
                    value.support);
}
void samePreparedFrame(const NavigationServiceOutput& expected,
                       const NavigationServiceOutput& actual) {
    require(expected.state == actual.state && expected.pathStatus == actual.pathStatus
                && expected.request == actual.request
                && expected.segmentIndex == actual.segmentIndex
                && expected.driven.has_value() == actual.driven.has_value()
                && commandValues(expected.movement) == commandValues(actual.movement),
            "receipt adapter preserves lifecycle and complete movement command");
    if (!expected.driven)
        return;
    require(expected.driven->status == actual.driven->status
                && expected.driven->modelSteps == actual.driven->modelSteps
                && bodyValues(expected.driven->next) == bodyValues(actual.driven->next)
                && commandValues(expected.driven->movement)
                       == commandValues(actual.driven->movement),
            "receipt adapter preserves complete body, controls and work");
}
void verifyOriginPlayback(const NavigationService& source,
                          NavigationAgentHandle agent,
                          NavigationDrivenForecast observed,
                          const NavigationMotionScheduleSettings& settings) {
    auto legacy = source.snapshotPlayback(agent), prepared = source.snapshotPlayback(agent);
    require(legacy && prepared, "origin playback snapshots");
    std::array<std::size_t, 5> counts{};
    std::optional<engine_detail::DrivenStepReceipt> receipt;
    for (std::size_t tick = 0; tick < settings.maximumSteps; ++tick) {
        const auto expected = legacy->drive(agent, observed, settings.timeStep);
        const auto actual = engine_detail::DrivenStepAccess::drive(
            *prepared, agent, observed, settings.timeStep, receipt);
        samePreparedFrame(expected, actual);
        require(actual.driven && actual.movement.valid && receipt && receipt->constraint,
                "every applicable playback body carries its producer and certificate");
        ++counts.at(static_cast<std::size_t>(receipt->origin));
        observed.observed = actual.driven->next;
        if (actual.state == NavigationServiceState::succeeded) {
            const auto terminal = engine_detail::DrivenStepAccess::drive(
                *prepared, agent, observed, settings.timeStep, receipt);
            require(!terminal.movement.valid && !receipt, "terminal call clears the last producer");
            require(counts[1] > 0 && counts[3] > 0, "parking and action are explicit producers");
            std::cout << "driven_origin_playback model=" << counts[0] << " parking=" << counts[1]
                      << " wait=" << counts[2] << " action=" << counts[3] << " ack=" << counts[4]
                      << '\n';
            return;
        }
    }
    throw std::runtime_error("origin playback did not complete");
}
void beginOriginAction(NavigationService& service,
                       NavigationAgentHandle agent,
                       NavigationDrivenForecast& observed) {
    std::optional<engine_detail::DrivenStepReceipt> receipt;
    const auto frame =
        engine_detail::DrivenStepAccess::drive(service, agent, observed, dt, receipt);
    require(frame.driven && frame.movement.valid && service.pendingAction(agent),
            "entry body prepares the existing external action");
    observed.observed = frame.driven->next;
}
void verifyOriginRefusals(const NavigationService& source,
                          NavigationAgentHandle agent,
                          NavigationDrivenForecast observed) {
    auto service = source.snapshotPlayback(agent);
    require(static_cast<bool>(service), "origin refusal snapshot");
    beginOriginAction(*service, agent, observed);
    const auto before = service->pendingAction(agent);
    std::optional<engine_detail::DrivenStepReceipt> receipt{
        engine_detail::DrivenStepReceipt{motion_detail::DrivenStepOrigin::model, {}}};
    observed.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            return std::nullopt;
        });
    const auto refused =
        engine_detail::DrivenStepAccess::drive(*service, agent, observed, dt, receipt);
    require(!refused.movement.valid && !receipt, "refused action clears an earlier origin");
    observed.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            throw std::runtime_error("origin predictor witness");
        });
    receipt = engine_detail::DrivenStepReceipt{motion_detail::DrivenStepOrigin::hostParking, {}};
    bool threw{};
    try {
        static_cast<void>(
            engine_detail::DrivenStepAccess::drive(*service, agent, observed, dt, receipt));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw && !receipt
                && service->pendingAction(agent)->execution.elapsedSeconds
                       == before->execution.elapsedSeconds,
            "throwing preparation clears origin without consuming the action clock");
    receipt = engine_detail::DrivenStepReceipt{motion_detail::DrivenStepOrigin::model, {}};
    const auto invalid =
        engine_detail::DrivenStepAccess::drive(*service, {}, observed, dt, receipt);
    require(!invalid.movement.valid && !receipt, "invalid owner clears origin before callbacks");
}
void verifyOriginAcknowledgement(const NavigationService& source,
                                 NavigationAgentHandle agent,
                                 NavigationDrivenForecast observed) {
    auto service = source.snapshotPlayback(agent);
    require(static_cast<bool>(service), "origin interruption snapshot");
    beginOriginAction(*service, agent, observed);
    require(service->setBraking(agent, true), "explicitly interrupt the engaged external action");
    observed.settings.actions([](const auto& pending, const auto& state, float) {
        require(pending.braking, "interruption predictor sees explicit braking");
        return std::optional{NavigationDrivenActionPrediction{state, false, true}};
    });
    std::optional<engine_detail::DrivenStepReceipt> receipt;
    const auto prediction =
        engine_detail::DrivenStepAccess::drive(*service, agent, observed, dt, receipt);
    require(prediction.driven && prediction.movement.valid && receipt
                && receipt->origin == motion_detail::DrivenStepOrigin::actionPrediction,
            "action prediction remains distinct from its later acknowledgement");
    observed.observed = prediction.driven->next;
    observed.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            throw std::runtime_error("acknowledgement must not re-run the action predictor");
        });
    const auto acknowledged =
        engine_detail::DrivenStepAccess::drive(*service, agent, observed, dt, receipt);
    require(acknowledged.state == NavigationServiceState::cancelled && acknowledged.driven
                && acknowledged.movement.valid && receipt
                && receipt->origin == motion_detail::DrivenStepOrigin::observedActionAcknowledgement
                && bodyValues(acknowledged.driven->next) == bodyValues(observed.observed),
            "acknowledgement consumes the observed resting body without a new action prediction");
    std::cout << "driven_origin_acknowledgement=1\n";
}
NavigationDrivenForecast physics(Vec3 start, bool flight, bool reverse) {
    NavigationDrivenForecast result;
    result.settings.parking();
    result.observed.motion.state.transform.translation = start;
    if (flight) {
        SixDofMotionSettings settings;
        settings.maximumControlTorque = {};
        settings.stallSpeed = 0;
        result.model = std::make_shared<SixDofMotionModel>(settings);
        result.settings.environment.gravity = {};
        result.settings.environment.fluidDensity = 0;
    } else {
        result.model = std::make_shared<GroundVehicleMotionModel>();
        if (reverse)
            result.observed.motion.state.transform.forward = {-1, 0, 0};
    }
    return result;
}
void verifyStampRefusals(NavigationService& service,
                         NavigationAgentHandle agent,
                         const NavigationDrivenForecast& initial,
                         const NavigationMotionScheduleSettings& settings,
                         TrajectoryConstraintStamp previous) {
    std::vector<TrajectoryConstraintStamp> stamps{previous};
    auto refused = initial;
    refused.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            return std::nullopt;
        });
    const auto result = service.drivenReservationTrajectory(agent, refused, settings, &stamps);
    require(result.schedule.status != PathStatus::success && stamps.empty(),
            "refused action must not publish or reuse certificates");
    refused.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            throw std::runtime_error("injected action preparation failure");
        });
    stamps = {previous};
    bool threw{};
    try {
        static_cast<void>(service.drivenReservationTrajectory(agent, refused, settings, &stamps));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw && stamps.empty(), "exception must not publish or reuse certificates");
    auto bounded = settings;
    bounded.steps(2);
    stamps = {previous};
    const auto exhausted = service.drivenReservationTrajectory(agent, initial, bounded, &stamps);
    require(exhausted.schedule.status == PathStatus::budgetExceeded && stamps.empty(),
            "incomplete forecast must not publish partial certificates");
}
// Certificate provenance is owned by the prepared step, not by model work.
// In particular a fresh action landing can immediately capture a zero-length
// destination with explicit parking, without evaluating the actuator model.
void actionBoundaryStamp(bool reverse, bool landingIsGoal, bool flight, Vec3 offset) {
    NavigationService service;
    const auto first = Volume::empty({offset, offset + Vec3{4, 4, 4}});
    const auto second = Volume::empty({offset + Vec3{6, 0, 0}, offset + Vec3{10, 4, 4}});
    require(first && second, "provenance volumes");
    const auto left = service.registerVolume(first.volume);
    const auto right = service.registerVolume(second.volume);
    require(left && right, "provenance providers");
    const auto action = NavAction::fromName("test.driven-provenance");
    require(service.registerActionHandler(action, NavigationActionRegistration::external()),
            "provenance external action");
    NavigationAgentProfile profile;
    profile.domains = NavigationDomainSet{navigation_domains::volume};
    profile.actions = NavigationActionSet{action};
    profile.radius = .25F;
    profile.height = .5F;
    profile.maximumSpeed = 2;
    const auto agent = service.registerAgent(profile);
    require(agent.has_value(), "provenance agent");
    NavDomainTransition transition;
    transition.fromProvider = reverse ? *right : *left;
    transition.toProvider = reverse ? *left : *right;
    transition.entry = offset + Vec3{reverse ? 7.F : 3.F, 2, 2};
    transition.exit = offset + Vec3{reverse ? 3.F : 7.F, 2, 2};
    transition.action = action;
    require(service.addTransition(transition).has_value(), "provenance transition");
    const auto goal = transition.exit + Vec3{landingIsGoal ? 0.F : reverse ? -1.F : 1.F, 0, 0};
    require(service.navigate(*agent, transition.entry, goal).has_value(), "provenance route");
    const auto plan = service.motionPlan(*agent);
    require(plan && plan->segmentCount() == 2, "provenance composite plan");
    const auto initial = plan->segment(0)->constraintStamp();
    const auto terminal = plan->segment(1)->constraintStamp();
    require(initial && terminal && *initial != *terminal, "provenance distinct certificates");
    auto observed = physics(transition.entry, flight, reverse);
    observed.settings.actions([](const NavigationPendingAction& pending,
                                 const NavigationDrivenState& state,
                                 float) -> std::optional<NavigationDrivenActionPrediction> {
        auto next = state;
        next.motion.state.transform.translation = pending.landing;
        next.motion.state.linearVelocity = {};
        next.motion.state.angularVelocity = {};
        next.observedAcceleration = {};
        return NavigationDrivenActionPrediction{next, true, false};
    });
    std::vector<TrajectoryConstraintStamp> stamps;
    const auto settings = NavigationMotionScheduleSettings{}.step(.03125F).steps(4096).hold(.25);
    const auto forecast = service.drivenReservationTrajectory(*agent, observed, settings, &stamps);
    require(forecast.schedule.status == PathStatus::success, "provenance full forecast");
    require(stamps.size() + 1 == forecast.schedule.points.size(), "one certificate per chord");
    require(!stamps.empty() && stamps.front() == *initial, "takeoff certificate preserved");
    if (landingIsGoal)
        require(forecast.modelSteps == 0, "parking landing must not invent actuator work");
    std::cout << "action_boundary_stamp reverse=" << reverse << " landing_goal=" << landingIsGoal
              << " flight=" << flight << " offset=" << offset.x
              << " steps=" << forecast.schedule.steps << " model_work=" << forecast.modelSteps
              << " terminal_correct=" << (stamps.back() == *terminal) << '\n';
    require(stamps.back() == *terminal, "landing capture must retain destination certificate");
    verifyStampRefusals(service, *agent, observed, settings, *terminal);
    require(service.status(*agent).state == NavigationServiceState::followingPath
                && service.status(*agent).segmentIndex == 0,
            "forecast certificate capture cannot advance live lifecycle");
    verifyOriginPlayback(service, *agent, observed, settings);
    verifyOriginRefusals(service, *agent, observed);
    verifyOriginAcknowledgement(service, *agent, observed);
}
std::size_t actionBoundaryVariants() {
    std::size_t failures{};
    for (const auto offset : {Vec3{}, Vec3{17, -3, 2}})
        for (const bool reverse : {false, true})
            for (const bool flight : {false, true})
                for (const bool landingIsGoal : {false, true}) {
                    if (flight && !landingIsGoal)
                        continue;
                    try {
                        actionBoundaryStamp(reverse, landingIsGoal, flight, offset);
                    } catch (const std::exception& error) {
                        ++failures;
                        std::cerr << "action boundary variant failed: " << error.what() << '\n';
                    }
                }
    return failures;
}
void world(NavigationEngine& engine) {
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-12, -12, -12}, {12, 12, 12}})),
            "world");
}
void facadeInvalidReceipts(bool flight) {
    NavigationEngine engine;
    world(engine);
    const auto agent = engine.agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "facade receipt agent");
    const Vec3 start{-4, 0, 0};
    auto observed = physics(start, flight, false);
    require(engine.navigate(*agent, start, {4, 0, 0}).pathStatus == PathStatus::success,
            "facade receipt route");
    std::size_t refused{};
    auto reject = [&](NavigationEngineAgentHandle owner,
                      const NavigationDrivenForecast& input,
                      float step) {
        std::optional<engine_detail::DrivenStepReceipt> receipt{engine_detail::DrivenStepReceipt{
            motion_detail::DrivenStepOrigin::actionPrediction, {}}};
        const auto result =
            engine_detail::DrivenEngineAccess::drive(engine, owner, input, step, receipt);
        require(!result.movement.valid && !receipt,
                "facade input refusal clears a previous receipt");
        ++refused;
    };
    for (float step : {0.F,
                       -dt,
                       std::numeric_limits<float>::quiet_NaN(),
                       std::numeric_limits<float>::infinity()})
        reject(*agent, observed, step);
    auto invalid = observed;
    invalid.model.reset();
    reject(*agent, invalid, dt);
    invalid = observed;
    invalid.observed.motion.state.transform.translation.x = std::numeric_limits<float>::quiet_NaN();
    reject(*agent, invalid, dt);
    reject({}, observed, dt);
    std::optional<engine_detail::DrivenStepReceipt> receipt;
    const auto actual =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(actual.movement.valid && actual.driven && receipt && receipt->constraint
                && receipt->origin == motion_detail::DrivenStepOrigin::model,
            "valid facade body keeps the actual model producer");
    require(engine.destroyAgent(*agent), "retire facade receipt agent");
    reject(*agent, observed, dt);
    NavigationEngine moved{std::move(engine)};
    reject(*agent, observed, dt);
    std::cout << "engine_origin_invalid flight=" << flight << " cleared=" << refused << '\n';
}
void facadeQueueReceipt(bool flight) {
    NavigationEngine engine;
    world(engine);
    const auto agent = engine.agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "queued receipt agent");
    const Vec3 start{-4, 0, 0};
    const std::array destinations{start, Vec3{4, 0, 0}};
    auto observed = physics(start, flight, false);
    require(static_cast<bool>(engine.navigateThrough(*agent, start, destinations)),
            "queued receipt route");
    std::optional<engine_detail::DrivenStepReceipt> receipt{
        engine_detail::DrivenStepReceipt{motion_detail::DrivenStepOrigin::model, {}}};
    const auto frame =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(frame.state == NavigationEngineAgentState::awaitingPath && frame.driven
                && !frame.movement.valid && !receipt,
            "advancing a destination can suppress a prepared body without publishing its receipt");
    std::cout << "engine_origin_queue flight=" << flight << " prepared=1 admitted=0\n";
}
void facadeActionReceipts(bool flight, bool reverse, bool interrupt, Vec3 offset) {
    NavigationEngine engine;
    const auto left = engine.volume(TriangleSoup{}, {offset, offset + Vec3{4, 4, 4}});
    const auto right =
        engine.volume(TriangleSoup{}, {offset + Vec3{6, 0, 0}, offset + Vec3{10, 4, 4}});
    const auto action = NavAction::fromName("test.facade-origin");
    require(left && right
                && engine.registerTraversalAction(action, NavigationActionRegistration::external()),
            "facade action providers");
    const Vec3 start = offset + Vec3{reverse ? 7.F : 3.F, 2, 2};
    const Vec3 goal = offset + Vec3{reverse ? 3.F : 7.F, 2, 2};
    require(engine
                .connect(reverse ? right.region : left.region,
                         reverse ? left.region : right.region,
                         [&](auto& b) { b.at(start, goal).action(action); })
                .has_value(),
            "facade action link");
    const auto agent = engine.agent(
        [&](auto& a) { a.flight().actions({action}).radius(.25F).height(.5F).speed(2); });
    require(agent && engine.navigate(*agent, start, goal).pathStatus == PathStatus::success,
            "facade action route");
    auto observed = physics(start, flight, reverse);
    std::optional<engine_detail::DrivenStepReceipt> receipt;
    const auto approach =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(approach.driven && approach.movement.valid && receipt && receipt->constraint
                && engine.pendingAction(*agent),
            "facade admits the action entry body");
    const auto takeoff = receipt->constraint;
    observed.observed = approach.driven->next;
    const auto before = engine.pendingAction(*agent)->execution.elapsedSeconds;
    observed.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            return {};
        });
    const auto refused =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(!refused.movement.valid && !receipt,
            "facade refuses an action without reusing the entry receipt");
    receipt = engine_detail::DrivenStepReceipt{motion_detail::DrivenStepOrigin::hostParking, {}};
    observed.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            throw std::runtime_error("facade origin preparation witness");
        });
    bool threw{};
    try {
        static_cast<void>(
            engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw && !receipt && engine.pendingAction(*agent)->execution.elapsedSeconds == before,
            "facade exception publishes no receipt and consumes no action interval");
    if (interrupt)
        require(engine.setBraking(*agent, true), "facade explicitly brakes the pending action");
    std::size_t predictions{};
    observed.settings.actions([&](const auto& pending, const auto& state, float) {
        ++predictions;
        auto next = state;
        if (!interrupt)
            next.motion.state.transform.translation = pending.landing;
        return std::optional{NavigationDrivenActionPrediction{next, !interrupt, interrupt}};
    });
    const auto predicted =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(predicted.driven && predicted.movement.valid && receipt
                && receipt->constraint == takeoff
                && receipt->origin == motion_detail::DrivenStepOrigin::actionPrediction,
            "facade retains the action producer and its prepared segment");
    observed.observed = predicted.driven->next;
    const auto next =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(next.driven && next.movement.valid && receipt && predictions == 1,
            "facade consumes the fresh observation without repeating the predictor");
    require(interrupt
                ? receipt->origin == motion_detail::DrivenStepOrigin::observedActionAcknowledgement
                      && receipt->constraint == takeoff
                : receipt->origin == motion_detail::DrivenStepOrigin::hostParking
                      && receipt->constraint != takeoff,
            "facade returns the actual post-action producer and segment");
    observed.observed = next.driven->next;
    const auto terminal =
        engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
    require(!terminal.movement.valid && !receipt, "terminal facade call clears its last receipt");
    std::cout << "engine_origin_action flight=" << flight << " reverse=" << reverse
              << " interrupt=" << interrupt << " offset=" << offset.x << " verified=1\n";
}
void replay(bool flight, bool reverse) {
    NavigationEngine engine;
    world(engine);
    const auto agent = engine.agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "agent");
    const Vec3 start = flight ? Vec3{0, 0, reverse ? 4.F : -4.F} : Vec3{reverse ? 4.F : -4.F, 0, 0};
    auto observed = physics(start, flight, reverse);
    require(engine.navigate(*agent, start, start * -1).pathStatus == PathStatus::success, "route");
    auto free = observed;
    free.settings.parking(false);
    require(engine.drive(*agent, free, dt).movement.valid,
            "ordinary physical execution does not require parking");
    require(engine.navigate(*agent, start, start * -1).pathStatus == PathStatus::success,
            "reset preview source");
    const auto config = NavigationMotionScheduleSettings{}.step(dt).steps(4096).hold(2);
    auto predicted = engine.drivenReservationTrajectory(*agent, observed, config);
    require(predicted.schedule.status == PathStatus::success, "Engine physical forecast");
    const auto before = engine.status(*agent).progress;
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    require(table->reserve(1, 1, .26F, predicted.schedule.points).status
                == ReservationStatus::success,
            "admission");
    require(engine.setReservationExecution(
                *agent, NavigationReservationExecution{}.source(table).owner(1, 1).body(.25F)),
            "binding");
    require(engine.status(*agent).progress.pathPointIndex == before.pathPointIndex,
            "forecast cannot advance lifecycle");
    for (std::size_t i = 0; i < predicted.schedule.steps; ++i) {
        require(table->advance(1, static_cast<double>(i) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "advance");
        std::optional<engine_detail::DrivenStepReceipt> receipt{engine_detail::DrivenStepReceipt{
            motion_detail::DrivenStepOrigin::actionPrediction, {}}};
        const auto moved =
            engine_detail::DrivenEngineAccess::drive(engine, *agent, observed, dt, receipt);
        require(moved.driven && moved.movement.valid, "Engine physical step");
        require(receipt && receipt->constraint
                    && receipt->origin != motion_detail::DrivenStepOrigin::actionPrediction,
                "facade transports the actual continuous or held body producer");
        observed.observed = moved.driven->next;
        require(observed.observed.motion.state.transform.translation
                    == predicted.schedule.points[i + 1].position,
                "forecast/replay every position");
        require(engine.reservationExecutionStatus(*agent)->status == ReservationStatus::success,
                "actual model sweep admitted");
    }
    require(engine.status(*agent).state == NavigationEngineAgentState::succeeded,
            "physical arrival updates Engine state");
    const auto& actual = observed.observed.motion.state;
    const auto& expected = predicted.terminal.motion.state;
    require(
        actual.transform == expected.transform && actual.linearVelocity == expected.linearVelocity
            && actual.angularVelocity == expected.angularVelocity && actual.gear == expected.gear
            && actual.engineSpeedRadians == expected.engineSpeedRadians,
        "full terminal model state");
    std::cout << "flight=" << flight << " reverse=" << reverse
              << " steps=" << predicted.schedule.steps << '\n';
}
void mixedRecovery() {
    NavigationEngine engine;
    world(engine);
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "group clock");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> group;
    for (std::size_t i = 0; i < group.size(); ++i) {
        const auto agent =
            engine.agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
        require(agent.has_value(), "group agent");
        const Vec3 start{-4, static_cast<float>(i) * 4, 0};
        group[i] = {*agent, MovementState{start}};
        if (!i)
            group[i].dynamics = physics(start, false, false);
        require(engine.navigate(*agent, start, {4, start.y, 0}).pathStatus == PathStatus::success,
                "group route");
        require(
            engine.setReservationExecution(
                *agent, NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.25F)),
            "group binding");
    }
    const auto settings =
        NavigationReservationRecoverySettings{}.step(dt).steps(4096).points(10000).hold(2).delay();
    const auto admitted = engine.recoverReservations(*table, group, settings);
    require(admitted.status == PathStatus::success, "mixed model/kinematic admission");
    auto advance = [&](int steps) {
        for (int i = 0; i < steps; ++i) {
            for (auto& item : group) {
                if (engine.status(item.agent).state == NavigationEngineAgentState::succeeded)
                    continue;
                if (item.dynamics) {
                    auto frame = engine.drive(item.agent, *item.dynamics, dt);
                    require(frame.driven && frame.movement.valid, "mixed physical update");
                    item.dynamics->observed = frame.driven->next;
                } else {
                    auto frame = engine.update(item.agent, item.observed, dt);
                    require(frame.movement.valid, "mixed kinematic update");
                    auto& state = item.observed;
                    const auto velocity = frame.movement.desiredVelocity;
                    state.acceleration = (velocity - state.velocity) / dt;
                    state.velocity = velocity;
                    state.position += velocity * dt;
                }
            }
            require(table->advance(1, table->info().seconds + static_cast<double>(dt))
                        == ReservationStatus::success,
                    "group step clock");
        }
    };
    advance(30);
    const auto pose = group[0].state();
    const auto held = table->sample(1, 1, table->info().seconds).position;
    auto quota = settings;
    quota.points(2);
    require(engine.replanReservations(*table, group, quota).status == PathStatus::budgetExceeded,
            "quota refuses atomic replan");
    require(table->sample(1, 1, table->info().seconds).position == held, "refusal preserves table");
    const auto resumed = engine.replanReservations(*table, group, settings);
    require(resumed.status == PathStatus::success
                && resumed.schedules[0].points.front().position == pose.position,
            "moving physical replan");
    advance(800);
    for (const auto& item : group)
        require(engine.status(item.agent).state == NavigationEngineAgentState::succeeded,
                "mixed arrivals");
    require(engine.recoverReservations(*table, group, settings).status == PathStatus::success,
            "arrived physical bodies remain occupied");
}
void composedReplay(bool reverse, bool flight) {
    const auto orient = [flight](Vec3 p) { return flight ? Vec3{p.z, p.y, p.x} : p; };
    NavigationEngine engine;
    std::array<NavigationRegionHandle, 3> regions;
    for (std::size_t i = 0; i < regions.size(); ++i) {
        const float x = static_cast<float>(i) * 6;
        const auto volume = engine.volume(TriangleSoup{},
                                          {orient({x, 0, 0}), orient({x + 4, 4, 4})},
                                          [](auto& b) { b.voxelSize(.5F); });
        require(static_cast<bool>(volume), "composed region");
        regions[i] = volume.region;
    }
    const auto action = NavAction::fromName("test.driven-transfer");
    require(
        engine.registerTraversalAction(action, NavigationActionRegistration::external(2, 10, true)),
        "composed action registration");
    for (std::size_t i = 0; i < 2; ++i) {
        const float x = static_cast<float>(i) * 6;
        require(engine
                    .connect(regions[reverse ? i + 1 : i],
                             regions[reverse ? i : i + 1],
                             [&](auto& b) {
                                 b.at(orient(reverse ? Vec3{x + 7, 2, 2} : Vec3{x + 3, 2, 2}),
                                      orient(reverse ? Vec3{x + 3, 2, 2} : Vec3{x + 7, 2, 2}))
                                     .action(action);
                             })
                    .has_value(),
                "composed link");
    }
    const auto agent = engine.agent(
        [&](auto& a) { a.flight().actions({action}).radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "composed agent");
    const Vec3 start = orient({reverse ? 15.F : 1.F, 2, 2}),
               goal = orient({reverse ? 1.F : 15.F, 2, 2});
    auto observed = physics(start, flight, reverse);
    observed.observed.support = NavigationSupportState::supported;
    std::size_t predictions{};
    observed.settings.actions([&](const NavigationPendingAction& pending,
                                  const NavigationDrivenState& state,
                                  float step) {
        ++predictions;
        auto next = state;
        const auto delta = pending.landing - state.motion.state.transform.translation;
        const bool landed = delta.length() <= 4.F * step;
        next.motion.state.transform.translation =
            landed ? pending.landing
                   : state.motion.state.transform.translation + delta.normalized(0) * (4.F * step);
        next.motion.state.linearVelocity =
            landed ? orient({reverse ? -1.F : 1.F, 0, 0}) : delta.normalized(0) * 4.F;
        next.motion.state.angularVelocity = landed ? Vec3{} : Vec3{0, 0, .25F};
        next.motion.state.gear = 3;
        next.motion.state.engineSpeedRadians = 123.F;
        next.observedAcceleration = {};
        next.support =
            landed ? NavigationSupportState::supported : NavigationSupportState::unsupported;
        return std::optional{NavigationDrivenActionPrediction{next, landed}};
    });
    require(engine.navigate(*agent, start, goal).pathStatus == PathStatus::success,
            "composed route");
    const auto settings = NavigationMotionScheduleSettings{}.step(.03125F).steps(4096).hold(2);
    auto missing = observed;
    missing.settings.actions({});
    require(engine.drivenReservationTrajectory(*agent, missing, settings).schedule.status
                != PathStatus::success,
            "composite physics requires full-state prediction");
    if (!reverse && !flight) {
        auto unbrakeable = physics(start, true, false);
        unbrakeable.settings.actions(observed.settings.actionPrediction);
        require(engine.drivenReservationTrajectory(*agent, unbrakeable, settings).schedule.status
                    == PathStatus::noPath,
                "six-DoF without longitudinal braking must refuse this horizontal approach");
    }
    auto braking = settings;
    braking.brake();
    require(engine.drivenReservationTrajectory(*agent, missing, braking).schedule.status
                == PathStatus::success,
            "braking before an action needs no action callback");
    auto forecast = engine.drivenReservationTrajectory(*agent, observed, settings);
    if (forecast.schedule.status != PathStatus::success) {
        std::cerr << "composed forecast status=" << static_cast<int>(forecast.schedule.status)
                  << " steps=" << forecast.schedule.steps << " calls=" << predictions << '\n';
        auto diagnostic = observed;
        for (std::size_t tick = 0; tick < settings.maximumSteps; ++tick) {
            const auto frame = engine.drive(*agent, diagnostic, settings.timeStep);
            if (!frame.driven || !frame.movement.valid
                || frame.state == NavigationEngineAgentState::failed) {
                std::cerr << "composed live tick=" << tick
                          << " state=" << static_cast<int>(frame.state)
                          << " message=" << frame.message << " driven="
                          << (frame.driven ? static_cast<int>(frame.driven->status) : -1) << '\n';
                const auto& body = diagnostic.observed.motion.state;
                std::cerr << "pose=" << body.transform.translation.x << ','
                          << body.transform.translation.y << ',' << body.transform.translation.z
                          << " velocity=" << body.linearVelocity.x << ',' << body.linearVelocity.y
                          << ',' << body.linearVelocity.z
                          << " acceleration=" << diagnostic.observed.observedAcceleration.x << ','
                          << diagnostic.observed.observedAcceleration.y << ','
                          << diagnostic.observed.observedAcceleration.z << '\n';
                break;
            }
            diagnostic.observed = frame.driven->next;
        }
    }
    require(forecast.schedule.status == PathStatus::success, "composed full-state forecast");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "composed clock");
    require(engine.setReservationExecution(
                *agent, NavigationReservationExecution{}.source(table).owner(1, 7).body(.25F)),
            "composed binding");
    std::array group{NavigationReservationObservation<NavigationEngineAgentHandle>{*agent, {}}};
    group[0].dynamics = observed;
    const auto recovery = NavigationReservationRecoverySettings{}
                              .step(settings.timeStep)
                              .steps(4096)
                              .points(10000)
                              .hold(2);
    require(engine.recoverReservations(*table, group, recovery).status == PathStatus::success,
            "composed admission");
    require(engine.replanReservations(*table, group, recovery).status == PathStatus::success,
            "composed replan");
    bool recovered{}, sawAngular{}, sawAcknowledgement{}, queuedAcknowledgement{};
    std::size_t completed{};
    for (std::size_t i = 0; i < forecast.schedule.steps; ++i) {
        require(table->advance(1, static_cast<double>(i) * static_cast<double>(settings.timeStep))
                    == ReservationStatus::success,
                "composed advance");
        if (const auto pending = engine.pendingAction(*agent);
            pending && !recovered && pending->execution.elapsedSeconds > .1F) {
            group[0].dynamics = observed;
            const auto before = pending->execution.elapsedSeconds;
            auto refused = observed;
            refused.settings.actions(
                [](const auto&,
                   const auto&,
                   float) -> std::optional<NavigationDrivenActionPrediction> { return {}; });
            const auto rejected = engine.drive(*agent, refused, settings.timeStep);
            require(!rejected.movement.valid
                        && engine.pendingAction(*agent)->execution.elapsedSeconds == before,
                    "refused full-state proposal preserves action clock");
            auto quota = recovery;
            quota.points(2);
            require(engine.recoverReservations(*table, group, quota).status
                        == PathStatus::budgetExceeded,
                    "composed quota refusal");
            require(engine.recoverReservations(*table, group, recovery).status
                        == PathStatus::success,
                    "composed mid-action recovery");
            require(engine.pendingAction(*agent)->execution.elapsedSeconds == before,
                    "recovery preserves clock");
            recovered = true;
        }
        const auto previous = engine.pendingAction(*agent);
        const auto beforeCount = predictions;
        const auto beforePose = observed.observed.motion.state.transform.translation;
        auto executionInput = observed;
        if (queuedAcknowledgement)
            executionInput.settings.actions({});
        const auto frame = engine.drive(*agent, executionInput, settings.timeStep);
        require(frame.driven && frame.movement.valid
                    && frame.state != NavigationEngineAgentState::failed,
                "composed reserved frame");
        observed.observed = frame.driven->next;
        queuedAcknowledgement = previous
                                && observed.observed.support == NavigationSupportState::supported
                                && engine.pendingAction(*agent).has_value();
        require(observed.observed.motion.state.transform.translation
                    == forecast.schedule.points[i + 1].position,
                "composed forecast/live positions exact");
        sawAngular |= observed.observed.motion.state.angularVelocity != Vec3{};
        if (previous && !engine.pendingAction(*agent)) {
            ++completed;
            sawAcknowledgement |= predictions == beforeCount;
            require(frame.driven->modelSteps > 0
                        && observed.observed.motion.state.transform.translation != beforePose,
                    "moving acknowledgement resumes the real model in the same tick");
        }
    }
    require(engine.status(*agent).state == NavigationEngineAgentState::succeeded && completed == 2
                && recovered && sawAngular && sawAcknowledgement,
            "two full-body actions and arrival");
    require(observed.observed.motion.state.transform == forecast.terminal.motion.state.transform
                && observed.observed.motion.state.angularVelocity
                       == forecast.terminal.motion.state.angularVelocity,
            "composed terminal orientation and angular state exact");
}
} // namespace
int main() {
    try {
        for (bool flight : {false, true}) {
            facadeInvalidReceipts(flight);
            facadeQueueReceipt(flight);
            for (bool reverse : {false, true})
                for (bool interrupt : {false, true})
                    for (const auto offset : {Vec3{}, Vec3{17, -3, 2}})
                        facadeActionReceipts(flight, reverse, interrupt, offset);
        }
        const auto provenanceFailures = actionBoundaryVariants();
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                replay(flight, reverse);
        mixedRecovery();
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                composedReplay(reverse, flight);
        require(provenanceFailures == 0, "action certificate provenance variants failed");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
