#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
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
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                replay(flight, reverse);
        mixedRecovery();
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                composedReplay(reverse, flight);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
