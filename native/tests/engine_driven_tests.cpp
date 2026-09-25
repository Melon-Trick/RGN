#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
constexpr float dt = 1.F / 60.F;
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
void world(NavigationEngine& engine) {
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-12, -12, -12}, {12, 12, 12}})),
            "world");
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
    require(engine.drive(*agent, free, dt).movement.valid, "ordinary physical execution does not require parking");
    require(engine.navigate(*agent, start, start * -1).pathStatus == PathStatus::success, "reset preview source");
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
        const auto moved = engine.drive(*agent, observed, dt);
        require(moved.driven && moved.movement.valid, "Engine physical step");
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
} // namespace
int main() {
    try {
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                replay(flight, reverse);
        mixedRecovery();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
