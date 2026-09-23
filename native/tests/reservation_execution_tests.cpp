#include <beyond_the_stars/engine/agents/navigation_reservation_execution.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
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
    std::vector<MovementCommand> commands;
    std::vector<NavigationTimedPoint> points{{start + offset, 0}};
    auto state = initial();
    bool arrived = false;
    for (int i = 0; i < 1024 && !arrived; ++i) {
        const auto frame = engine.update(*baseline, state, dt);
        require(frame.movement.valid, "baseline locomotion command");
        commands.push_back(frame.movement);
        integrate(state, frame.movement);
        points.push_back({state.position + offset,
                          static_cast<double>(commands.size()) * static_cast<double>(dt)});
        arrived = frame.state == NavigationEngineAgentState::succeeded;
    }
    require(arrived && commands.size() > 20, "bounded native flight reaches goal");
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
    require(frame.state == NavigationEngineAgentState::failed && !frame.movement.valid
                && engine.reservationExecutionStatus(*guarded)->status
                       == ReservationStatus::conflict,
            "departure before its slot is refused without a speed override");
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
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
