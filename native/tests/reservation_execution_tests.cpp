#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <ratio>
#include <stdexcept>
#include <vector>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
constexpr Vec3 start{-4, 0, 0}, goal{4, 0, 0}, offset{0, 0, .25F};
MovementState initial() {
    MovementState state;
    state.position = start;
    return state;
}
void integrate(MovementState& state, const MovementCommand& command) {
    state.position += command.desiredVelocity * dt;
    state.velocity = command.desiredVelocity;
    state.acceleration = command.desiredAcceleration;
    state.forward = command.desiredForward;
    state.up = command.desiredUp;
}
void execution(std::ostream* evidence) {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-8, -8, -8}, {8, 8, 8}})),
            "volume built");
    const auto create = [&] {
        return engine.agent([](auto& a) { a.flight().radius(.25F).height(.5F).speed(2); });
    };
    const auto baseline = create();
    require(baseline.has_value(), "baseline agent");
    require(engine.navigate(*baseline, start, goal).pathStatus == PathStatus::success,
            "baseline route");
    NavigationAgentSettings previewAgent;
    previewAgent.body.radius = .25F;
    previewAgent.body.height = .5F;
    previewAgent.motion.maximumSpeed = 2;
    static_cast<void>(previewAgent.domains.allow(navigation_domains::volume));
    MovementController previewController(previewAgent.profile(), previewAgent.tracking);
    require(previewController.setMotionPlan(*engine.motionPlan(*baseline)->segment(0)),
            "preview shares installed motion plan");
    const auto preview = buildMotionSchedule(
        previewController, initial(), NavigationMotionScheduleSettings{}.step(dt).offset(offset));
    require(preview.status == PathStatus::success && preview.points.size() > 20
                && preview.terminal.velocity == Vec3{} && preview.terminal.acceleration == Vec3{},
            "physical schedule previews complete controller braking and goal dwell");
    const auto composable =
        buildMotionSchedule(previewController,
                            initial(),
                            NavigationMotionScheduleSettings{}.step(dt).offset(offset).hold(0));
    require(composable.status == PathStatus::success && composable.steps == preview.steps
                && composable.points.size() + 1 == preview.points.size()
                && composable.terminal.position == preview.terminal.position,
            "zero dwell preserves continuous playback and removes only goal hold");
    const auto installed = engine.reservationTrajectory(
        *baseline, initial(), NavigationMotionScheduleSettings{}.step(dt).offset(offset));
    require(installed.status == PathStatus::success && installed.steps == preview.steps
                && installed.points.size() == preview.points.size(),
            "Engine preview uses the installed profile and controller settings");
    for (std::size_t i = 0; i < installed.points.size(); ++i)
        require(installed.points[i].position == preview.points[i].position
                    && installed.points[i].seconds == preview.points[i].seconds,
                "Engine and standalone schedules share exact integration");
    const auto exhausted = buildMotionSchedule(
        previewController, initial(), NavigationMotionScheduleSettings{}.step(dt).steps(1));
    require(exhausted.status == PathStatus::budgetExceeded && exhausted.points.empty(),
            "preview quota never returns a partial schedule");
    MovementController rejectedController(previewAgent.profile(), previewAgent.tracking);
    require(rejectedController.setMotionPlan(*previewController.motionPlan()),
            "recovery keeps the retained plan");
    auto observed = initial();
    observed.position = {0, 1, 0};
    observed.velocity = {1, 0, 0};
    const auto recoverySettings = NavigationMotionScheduleSettings{}.step(dt).offset(offset);
    const auto beforeRejection =
        buildMotionSchedule(rejectedController, observed, recoverySettings);
    require(beforeRejection.status == PathStatus::success, "moving recovery preview");
    auto recoveryTable = std::make_shared<NavigationReservations>();
    require(recoveryTable->advance(1, 0) == ReservationStatus::success, "recovery clock");
    const std::array oldOccupancy{NavigationTimedPoint{start + offset, 0},
                                  NavigationTimedPoint{start + offset, 10}};
    require(recoveryTable->reserve(1, 1, .6F, oldOccupancy).status == ReservationStatus::success,
            "retain old occupancy before admitting recovery");
    const auto recoveryBinding =
        NavigationReservationExecution{}.source(recoveryTable).owner(1, 1).body(.5F, offset);
    const auto beforeProgress = rejectedController.progress();
    for (int attempt = 0; attempt < 3; ++attempt) {
        const auto rejected =
            executeReservedMovement(rejectedController, recoveryBinding, observed, dt);
        require(!rejected.movement.valid
                    && rejected.reservation.status == ReservationStatus::conflict,
                "incompatible observed pose is rejected");
        const auto afterProgress = rejectedController.progress();
        require(afterProgress.status == beforeProgress.status
                    && afterProgress.secondsWithoutProgress == beforeProgress.secondsWithoutProgress
                    && afterProgress.referenceRemainingDistance
                           == beforeProgress.referenceRemainingDistance
                    && afterProgress.pathPointIndex == beforeProgress.pathPointIndex,
                "rejected reservation step must not advance controller progress");
    }
    const auto afterRejection = buildMotionSchedule(rejectedController, observed, recoverySettings);
    require(afterRejection.status == PathStatus::success
                && afterRejection.points.size() == beforeRejection.points.size(),
            "rejected steps preserve the recovery rollout");
    for (std::size_t i = 0; i < beforeRejection.points.size(); ++i)
        require(afterRejection.points[i].position == beforeRejection.points[i].position
                    && afterRejection.points[i].seconds == beforeRejection.points[i].seconds,
                "rejected steps preserve ordered follower and trajectory cursors");
    require(recoveryTable->reserve(1, 1, .6F, afterRejection.points).status
                == ReservationStatus::success,
            "admit recovery without changing observed momentum");
    const auto recovered =
        executeReservedMovement(rejectedController, recoveryBinding, observed, dt);
    require(recovered.movement.valid && !recovered.waiting
                && observed.position + recovered.movement.desiredVelocity * dt + offset
                       == afterRejection.points[1].position,
            "compatible replacement resumes the physical command without resetting velocity");
    std::cout << "physical_schedule_steps=" << preview.steps << '\n';
    std::vector<MovementCommand> commands;
    std::vector<NavigationTimedPoint> points{{start + offset, 0}};
    auto state = initial();
    bool arrived = false;
    for (int i = 0; i < 1024 && !arrived; ++i) {
        const auto frame = engine.update(*baseline, state, dt);
        require(frame.movement.valid, "baseline locomotion command");
        const auto control = previewController.update(state, dt);
        require(control.valid && control.desiredVelocity == frame.movement.desiredVelocity
                    && control.desiredAcceleration == frame.movement.desiredAcceleration,
                "preview controller agrees with ordinary Engine locomotion");
        commands.push_back(frame.movement);
        integrate(state, frame.movement);
        points.push_back({state.position + offset,
                          static_cast<double>(commands.size()) * static_cast<double>(dt)});
        arrived = frame.state == NavigationEngineAgentState::succeeded;
    }
    require(arrived && commands.size() > 20, "bounded native flight reaches goal");
    while ((state.velocity != Vec3{} || state.acceleration != Vec3{}) && commands.size() < 1024) {
        const auto command = previewController.update(state, dt);
        require(command.valid && command.reachedPathEnd,
                "reserved endpoint braking remains supported");
        commands.push_back(command);
        integrate(state, command);
        points.push_back({state.position + offset,
                          static_cast<double>(commands.size()) * static_cast<double>(dt)});
    }
    require(state.velocity == Vec3{} && state.acceleration == Vec3{}
                && commands.size() == preview.steps,
            "reserved rollout ends at physical rest");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    require(table->reserve(1, 42, .51F, points).status == ReservationStatus::success,
            "reserve native controller rollout");
    const auto binding =
        NavigationReservationExecution{}.source(table).owner(1, 42).body(.5F, offset);
    const auto guarded = engine.agent(
        [&](auto& a) { a.flight().radius(.25F).height(.5F).speed(2).reservations(binding); });
    require(guarded.has_value(), "fluent reservation attachment");
    require(!engine.reservationExecutionStatus(*guarded), "no invented success before first check");
    require(!engine.setReservationExecution(*baseline, binding),
            "two physical agents cannot claim the same reservation");
    require(engine.navigate(*guarded, start, goal).pathStatus == PathStatus::success,
            "guarded route");
    state = initial();
    if (evidence)
        *evidence << std::setprecision(std::numeric_limits<double>::max_digits10)
                  << "seconds,x,y,z,vx,vy,vz,ax,ay,az,jx,jy,jz,reference_speed,speed,update_us\n";
    for (std::size_t i = 0; i < commands.size(); ++i) {
        require(table->advance(1, static_cast<double>(i) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "shared monotonic clock");
        const auto begun = std::chrono::steady_clock::now();
        const auto frame = engine.update(*guarded, state, dt);
        const double elapsed =
            std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begun)
                .count();
        require(frame.movement.valid
                    && frame.movement.desiredVelocity == commands[i].desiredVelocity
                    && frame.movement.desiredAcceleration == commands[i].desiredAcceleration
                    && frame.movement.desiredJerk == commands[i].desiredJerk,
                "gate preserves exact physical derivatives");
        require(engine.reservationExecutionStatus(*guarded)->status == ReservationStatus::success,
                "whole scheduled step accepted");
        integrate(state, frame.movement);
        if (evidence) {
            const auto& m = frame.movement;
            *evidence << static_cast<double>(i + 1) * static_cast<double>(dt) << ','
                      << state.position.x << ',' << state.position.y << ',' << state.position.z
                      << ',' << m.desiredVelocity.x << ',' << m.desiredVelocity.y << ','
                      << m.desiredVelocity.z << ',' << m.desiredAcceleration.x << ','
                      << m.desiredAcceleration.y << ',' << m.desiredAcceleration.z << ','
                      << m.desiredJerk.x << ',' << m.desiredJerk.y << ',' << m.desiredJerk.z << ','
                      << commands[i].desiredSpeed << ',' << m.desiredSpeed << ',' << elapsed
                      << '\n';
        }
    }
    require(engine.status(*guarded).state == NavigationEngineAgentState::succeeded,
            "guarded navigation arrives");
    require(table->info().agents == 1, "arrival does not release occupied body");

    const double departure = table->info().seconds + 2;
    std::vector<NavigationTimedPoint> delayed{{start + offset, table->info().seconds}};
    for (const auto& point : points)
        delayed.push_back({point.position, departure + point.seconds});
    require(table->reserve(1, 42, .51F, delayed).status == ReservationStatus::success,
            "delayed physical rollout replaces completed allocation");
    require(engine.navigate(*guarded, start, goal).pathStatus == PathStatus::success,
            "delayed route");
    state = initial();
    const double waitingFrom = table->info().seconds;
    for (int step = 0; step < 64; ++step) {
        require(table->advance(1, waitingFrom + static_cast<double>(step) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "waiting clock");
        const auto waiting = engine.update(*guarded, state, dt);
        require(waiting.state == NavigationEngineAgentState::moving && waiting.movement.valid
                    && waiting.movement.desiredVelocity == Vec3{}
                    && waiting.movement.desiredAcceleration == Vec3{}
                    && waiting.movement.desiredJerk == Vec3{},
                "reserved stationary wait is executable without advancing controller progress");
        integrate(state, waiting.movement);
    }
    for (std::size_t step = 0; step < commands.size(); ++step) {
        require(table->advance(1, departure + static_cast<double>(step) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "delayed movement clock");
        const auto resumed = engine.update(*guarded, state, dt);
        require(resumed.movement.valid
                    && resumed.movement.desiredVelocity == commands[step].desiredVelocity
                    && resumed.movement.desiredAcceleration == commands[step].desiredAcceleration,
                "departure resumes exact ordinary controller after scheduled wait");
        integrate(state, resumed.movement);
    }
    require(engine.status(*guarded).state == NavigationEngineAgentState::succeeded,
            "delayed navigation arrives");

    require(table->advance(2, 100) == ReservationStatus::success, "world edit");
    require(engine.navigate(*guarded, start, goal).pathStatus == PathStatus::success, "new route");
    auto frame = engine.update(*guarded, initial(), dt);
    require(frame.state == NavigationEngineAgentState::failed && !frame.movement.valid
                && engine.reservationExecutionStatus(*guarded)->status == ReservationStatus::stale,
            "old generation refuses movement and never silently replans reservation");

    const std::array wait{NavigationTimedPoint{start + offset, 100},
                          NavigationTimedPoint{start + offset, 102}};
    require(table->reserve(2, 42, .5F, wait).status == ReservationStatus::success, "starting wait");
    auto renewed = binding;
    renewed.owner(2, 42);
    require(engine.setReservationExecution(*guarded, renewed), "renew binding");
    auto invalid = renewed;
    invalid.radius = -.1F;
    require(!engine.setReservationExecution(*guarded, invalid), "bad replacement is atomic");
    require(engine.navigate(*guarded, start, goal).pathStatus == PathStatus::success,
            "waiting route");
    frame = engine.update(*guarded, initial(), dt);
    require(frame.state == NavigationEngineAgentState::moving && frame.movement.valid
                && frame.movement.desiredVelocity == Vec3{}
                && engine.reservationExecutionStatus(*guarded)->status
                       == ReservationStatus::success,
            "stationary agent waits inside its published slot");
    auto moving = initial();
    moving.velocity = {1, 0, 0};
    frame = engine.update(*guarded, moving, dt);
    require(frame.state == NavigationEngineAgentState::failed && !frame.movement.valid,
            "wait does not teleport an already moving body to rest");
    require(table->info().agents == 1, "refusal keeps occupancy");
    require(engine.navigate(*guarded, start, goal).pathStatus == PathStatus::success,
            "replan bound");
    auto deviated = initial();
    deviated.position.y = 1;
    require(!engine.update(*guarded, deviated, dt).movement.valid
                && engine.reservationExecutionStatus(*guarded)->status
                       == ReservationStatus::conflict,
            "observed deviation cannot bypass gate");
    require(!engine.agent([&](auto& a) { a.noLocomotion().reservations(renewed); }),
            "observation-only unsupported, creation rolled back");
    require(engine.setReservationExecution(*guarded, std::nullopt), "detach");
    require(!engine.reservationExecutionStatus(*guarded), "no stale result after detach");
    require(engine.navigate(*guarded, start, goal).pathStatus == PathStatus::success
                && engine.update(*guarded, initial(), dt).movement.valid,
            "ordinary execution restored explicitly");
    require(engine.destroyAgent(*guarded) && table->info().agents == 1,
            "destroying logical agent does not erase physical occupancy");
    std::cout << "reserved_flight_steps=" << commands.size() << '\n';
}
void terminalDwell() {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-4, -4, -4}, {4, 4, 4}})),
            "dwell volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "dwell clock");
    const auto handle = engine.agent([&](auto& agent) {
        agent.flight().reservations(
            NavigationReservationExecution{}.source(table).owner(1, 1).body(1));
    });
    require(handle.has_value(), "dwell agent");
    MovementState observed;
    require(engine.navigate(*handle, observed.position, {.01F, 0, 0}).pathStatus
                == PathStatus::success,
            "nearby destination");
    const std::array group{NavigationReservationObservation{*handle, observed}};
    require(
        engine.recoverReservations(*table, group, NavigationReservationRecoverySettings{}.step(dt))
                .status
            == PathStatus::success,
        "stationary arrival schedule");
    const auto frame = engine.update(*handle, observed, dt);
    require(frame.movement.valid && frame.state == NavigationEngineAgentState::succeeded
                && frame.movement.desiredVelocity == Vec3{} && table->info().agents == 1,
            "goal dwell recognizes arrival immediately and retains occupancy");
}
void multipleSpans() {
    NavigationEngine engine;
    const auto left =
        engine.volume(TriangleSoup{}, {{0, 0, 0}, {4, 4, 4}}, [](auto& v) { v.voxelSize(.5F); });
    const auto right =
        engine.volume(TriangleSoup{}, {{6, 0, 0}, {10, 4, 4}}, [](auto& v) { v.voxelSize(.5F); });
    require(left && right, "separate flight regions");
    const auto action = NavAction::fromName("test.reserved-transition");
    require(engine.registerTraversalAction(action, NavigationActionRegistration::external()),
            "external transition executor");
    require(engine
                .connect(left.region,
                         right.region,
                         [&](auto& link) { link.at({3, 2, 2}, {7, 2, 2}).action(action); })
                .has_value(),
            "explicit inter-region link");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "multi-span clock");
    const auto binding = NavigationReservationExecution{}.source(table).owner(1, 1).body(1);
    const auto agent =
        engine.agent([&](auto& a) { a.flight().actions({action}).reservations(binding); });
    require(agent.has_value(), "preplanning gate attachment");
    const auto planned = engine.navigate(*agent, {1, 2, 2}, {9, 2, 2});
    require(planned.pathStatus == PathStatus::success, planned.message.c_str());
    auto state = initial();
    state.position = {1, 2, 2};
    const auto frame = engine.update(*agent, state, dt);
    require(frame.state == NavigationEngineAgentState::failed && !frame.movement.valid
                && engine.reservationExecutionStatus(*agent)->status
                       == ReservationStatus::invalidRequest,
            "unsupported spans refused before movement or transition execution");
    require(!engine.pendingAction(*agent), "gate never engaged the external action executor");
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream evidence;
        if (argc > 1) {
            evidence.open(argv[1]);
            require(static_cast<bool>(evidence), "cannot open native evidence output");
        }
        execution(evidence.is_open() ? &evidence : nullptr);
        multipleSpans();
        terminalDwell();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
