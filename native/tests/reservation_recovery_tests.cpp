#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <vector>

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void integrate(MovementState& state, const MovementCommand& command, float step) {
    state.position += command.desiredVelocity * step;
    state.velocity = command.desiredVelocity;
    state.acceleration = command.desiredAcceleration;
    state.forward = command.desiredForward;
    state.up = command.desiredUp;
}
void recovery() {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-10, -8, -8}, {10, 8, 8}})),
            "volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    const auto settings =
        NavigationReservationRecoverySettings{}.step(.03125F).steps(1024).points(4096).agents(4);
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observations;
    for (std::size_t i = 0; i < observations.size(); ++i) {
        const auto binding =
            NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F);
        const auto handle = engine.agent([&](auto& agent) {
            agent.flight().radius(.25F).height(.5F).speed(2).reservations(binding);
        });
        require(handle.has_value(), "reserved agent");
        observations[i].agent = *handle;
        observations[i].observed.position = {-6, i == 0 ? -2.F : 2.F, 0};
        auto goal = observations[i].observed.position;
        goal.x = 6;
        require(engine.navigate(*handle, observations[i].observed.position, goal).pathStatus
                    == PathStatus::success,
                "route");
    }
    auto prepared = engine.recoverReservations(*table, observations, settings);
    require(prepared.status == PathStatus::success && prepared.schedules.size() == 2,
            "atomic initial group");
    std::size_t frame{};
    for (; frame < 20; ++frame) {
        require(
            table->advance(1, static_cast<double>(frame) * static_cast<double>(settings.timeStep))
                == ReservationStatus::success,
            "advance");
        for (auto& observation : observations) {
            const auto command =
                engine.update(observation.agent, observation.observed, settings.timeStep);
            require(command.movement.valid, "scheduled movement");
            integrate(observation.observed, command.movement, settings.timeStep);
        }
    }
    require(table->advance(1, static_cast<double>(frame) * static_cast<double>(settings.timeStep))
                == ReservationStatus::success,
            "deviation clock");
    for (auto& observation : observations) {
        observation.observed.position.y += .2F;
        require(observation.observed.velocity.length() > 0, "recovery begins with momentum");
        const auto refused =
            engine.update(observation.agent, observation.observed, settings.timeStep);
        require(!refused.movement.valid && refused.state == NavigationEngineAgentState::failed,
                "deviation refused");
    }
    const auto old = table->sample(1, 1, table->info().seconds);
    auto quota = settings;
    quota.points(2);
    require(engine.recoverReservations(*table, observations, quota).status
                == PathStatus::budgetExceeded,
            "shared preview quota refuses whole group");
    require(table->sample(1, 1, table->info().seconds).position == old.position
                && engine.status(observations[0].agent).state == NavigationEngineAgentState::failed,
            "refusal changes neither schedules nor agent state");
    prepared = engine.recoverReservations(*table, observations, settings);
    require(prepared.status == PathStatus::success && prepared.schedules.size() == 2,
            "moving group recovered");
    require(prepared.schedules[0].points.front().position == observations[0].observed.position,
            "new schedule starts at the actual deviated pose");
    for (; frame < 1024; ++frame) {
        require(
            table->advance(1, static_cast<double>(frame) * static_cast<double>(settings.timeStep))
                == ReservationStatus::success,
            "resumed clock");
        bool complete = true;
        for (auto& observation : observations) {
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto command =
                engine.update(observation.agent, observation.observed, settings.timeStep);
            require(command.movement.valid, "recovered command");
            integrate(observation.observed, command.movement, settings.timeStep);
        }
        if (complete)
            break;
    }
    require(frame < 1024, "recovered group arrives");
    for (const auto& observation : observations)
        require(observation.observed.velocity == Vec3{}
                    && observation.observed.acceleration == Vec3{},
                "physical rest");
    require(engine.recoverReservations(*table, observations, settings).status
                == PathStatus::success,
            "arrived bodies retain stationary occupancy");
    const auto now = table->info().seconds;
    const std::array obstruction{NavigationTimedPoint{{0, -2, 0}, now},
                                 NavigationTimedPoint{{0, -2, 0}, now + 100}};
    require(table->reserve(1, 99, 1, obstruction).status == ReservationStatus::success,
            "unaffected owner");
    const auto oldHold = table->sample(1, 1, now);
    for (const auto& observation : observations) {
        auto goal = observation.observed.position;
        goal.x = -6;
        require(engine.navigate(observation.agent, observation.observed.position, goal).pathStatus
                    == PathStatus::success,
                "return route");
    }
    const auto blocked = engine.recoverReservations(*table, observations, settings);
    require(blocked.status == PathStatus::noPath && blocked.conflict.otherAgent == 99,
            "untouched occupancy blocks recovery");
    require(table->sample(1, 1, now).position == oldHold.position && table->info().agents == 3,
            "atomic failure retains every owner");
    auto duplicate = observations;
    duplicate[1] = duplicate[0];
    require(engine.recoverReservations(*table, duplicate, settings).status
                == PathStatus::invalidRequest,
            "duplicate owners rejected");
    std::cout << "Coordinated recovery: two moving agents, atomic refusals, arrivals and retained "
                 "peers passed\n";
}
void largeGroup() {
    constexpr std::size_t count = 64;
    constexpr float dt = .03125F;
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-8, -66, -4}, {8, 66, 4}})),
            "large group volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "large group clock");
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> observations;
    for (std::size_t i = 0; i < count; ++i) {
        const auto binding =
            NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.4F);
        const auto handle = engine.agent([&](auto& agent) {
            agent.flight()
                .radius(.25F)
                .height(.5F)
                .speed(2 + static_cast<float>(i % 3))
                .reservations(binding);
        });
        require(handle.has_value(), "large group agent");
        MovementState observed;
        observed.position = {-6, -63 + 2 * static_cast<float>(i), 0};
        require(engine.navigate(*handle, observed.position, {6, observed.position.y, 0}).pathStatus
                    == PathStatus::success,
                "large group route");
        observations.push_back({*handle, observed});
    }
    const auto config =
        NavigationReservationRecoverySettings{}.step(dt).steps(1024).agents(count).points(65536);
    require(engine.recoverReservations(*table, observations, config).status == PathStatus::success,
            "large group initial admission");
    for (std::size_t frame = 0; frame < 1024; ++frame) {
        require(table->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "large group step clock");
        if (frame == 12) {
            for (auto& observation : observations)
                observation.observed.position.y += .2F;
            const auto previewStarted = std::chrono::steady_clock::now();
            std::vector<NavigationMotionSchedule> previews;
            previews.reserve(count);
            for (const auto& observation : observations) {
                previews.push_back(engine.reservationTrajectory(observation.agent,
                                                                observation.observed,
                                                                NavigationMotionScheduleSettings{}
                                                                    .start(table->info().seconds)
                                                                    .step(dt)
                                                                    .steps(config.maximumSteps)));
                require(previews.back().status == PathStatus::success,
                        "profile uses actual controller previews");
            }
            const auto admissionStarted = std::chrono::steady_clock::now();
            std::vector<NavigationReservationRequest> requests;
            requests.reserve(count);
            for (std::size_t i = 0; i < count; ++i)
                requests.push_back({i + 1, .4F + config.trackingMargin, previews[i].points});
            require(table->reserveAll(1, requests).status == ReservationStatus::success,
                    "profile group admission preserves motion");
            const auto started = std::chrono::steady_clock::now();
            std::cout
                << "preview_ms="
                << std::chrono::duration<double, std::milli>(admissionStarted - previewStarted)
                       .count()
                << " admission_ms="
                << std::chrono::duration<double, std::milli>(started - admissionStarted).count()
                << '\n';
            const auto recovered = engine.recoverReservations(*table, observations, config);
            const auto elapsed = std::chrono::duration<double, std::milli>(
                                     std::chrono::steady_clock::now() - started)
                                     .count();
            require(recovered.status == PathStatus::success && recovered.schedules.size() == count,
                    "64 observed moving agents admitted together");
            std::cout << "group_agents=" << count << " recovery_ms=" << elapsed
                      << " points=" << table->info().points << '\n';
        }
        bool complete = true;
        for (auto& observation : observations) {
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto command = engine.update(observation.agent, observation.observed, dt);
            require(command.movement.valid, "large group reserved execution");
            integrate(observation.observed, command.movement, dt);
        }
        if (complete) {
            for (const auto& observation : observations)
                require(observation.observed.velocity == Vec3{}
                            && observation.observed.acceleration == Vec3{},
                        "64 agents reach physical rest");
            return;
        }
    }
    require(false, "large recovered group must arrive within preview limit");
}
} // namespace
int main() {
    try {
        recovery();
        largeGroup();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
