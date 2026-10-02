#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <utility>
#include <vector>

#include "swept_sphere_contract.h"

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
void refreshMovingGroup(
    NavigationEngine& engine,
    const std::shared_ptr<NavigationReservations>& table,
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>>& observations,
    const std::vector<std::uint64_t>& owners,
    const NavigationReservationRecoverySettings& config,
    std::size_t frame,
    bool reverse) {
    const float dt = config.timeStep;
    const auto& first = observations.front();
    const auto old =
        engine.reservationTrajectory(first.agent,
                                     first.observed,
                                     NavigationMotionScheduleSettings{}
                                         .start(table->info().seconds - static_cast<double>(dt))
                                         .step(dt));
    require(old.status == PathStatus::success, "delayed forecast exists");
    const auto before = table->sample(1, owners.front(), table->info().seconds);
    std::vector<NavigationPreparedReservation> stale{
        {NavigationReservationExecution{}.source(table).owner(1, owners.front()).body(.4F),
         first.observed,
         old,
         false}};
    require(
        publishMotionReservations(*table, std::move(stale), config).status != PathStatus::success
            && table->sample(1, owners.front(), table->info().seconds).position == before.position,
        "delayed forecast never replaces current occupancy");
    for (auto& observation : observations)
        observation.observed.position.y += frame == 48 ? -.1F : .1F;
    const auto started = std::chrono::steady_clock::now();
    const auto recovered = engine.recoverReservations(*table, observations, config);
    require(recovered.status == PathStatus::success
                && recovered.schedules.size() == observations.size(),
            "repeated fresh moving observations are reconciled atomically");
    for (std::size_t i = 0; i < observations.size(); ++i)
        require(recovered.schedules[i].points.front().position == observations[i].observed.position
                    && recovered.schedules[i].points.front().seconds == table->info().seconds,
                "fresh schedule begins at the actual pose and current clock");
    std::cout << "fresh_group_agents=" << observations.size() << " reverse=" << reverse
              << " frame=" << frame << " recovery_ms="
              << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now()
                                                           - started)
                     .count()
              << '\n';
}
void largeGroup(std::size_t count = 64, bool reverse = false) {
    constexpr float dt = .03125F;
    NavigationEngine engine;
    const float extent = static_cast<float>(std::min(count, std::size_t{64})) + 2;
    const auto lastLayer = (count - 1) / 64;
    const float ceiling = static_cast<float>(lastLayer) * 4 + 4;
    const float sign = reverse ? -1.F : 1.F;
    require(static_cast<bool>(
                engine.buildVolume(TriangleSoup{}, {{-8, -extent, -4}, {8, extent, ceiling}})),
            "large group volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "large group clock");
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> observations;
    std::vector<std::uint64_t> owners;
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
        const auto layer = i / 64;
        observed.position = {
            -6 * sign, 3 - extent + 2 * static_cast<float>(i % 64), static_cast<float>(layer) * 4};
        require(engine.navigate(*handle,
                                observed.position,
                                {6 * sign, observed.position.y, observed.position.z})
                        .pathStatus
                    == PathStatus::success,
                "large group route");
        observations.push_back({*handle, observed});
        owners.push_back(i + 1);
    }
    if (reverse) {
        std::reverse(observations.begin(), observations.end());
        std::reverse(owners.begin(), owners.end());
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
                requests.push_back({owners[i], .4F + config.trackingMargin, previews[i].points});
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
                    "observed moving agents admitted together");
            std::cout << "group_agents=" << count << " recovery_ms=" << elapsed
                      << " points=" << table->info().points << '\n';
        }
        if (frame == 48 || frame == 96)
            refreshMovingGroup(engine, table, observations, owners, config, frame, reverse);
        std::vector<Vec3> before, after;
        for (const auto& observation : observations)
            before.push_back(observation.observed.position);
        bool complete = true;
        for (auto& observation : observations) {
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto command = engine.update(observation.agent, observation.observed, dt);
            require(command.movement.valid, "large group reserved execution");
            integrate(observation.observed, command.movement, dt);
        }
        for (const auto& observation : observations)
            after.push_back(observation.observed.position);
        require(motion_test::separatedSweeps(before, after, .8),
                "recovered body sweeps remain separate");
        if (complete) {
            for (const auto& observation : observations)
                require(observation.observed.velocity == Vec3{}
                            && observation.observed.acceleration == Vec3{},
                        "all recovered agents reach physical rest");
            std::cout << "recovered_arrivals=" << count << " reverse=" << reverse
                      << " steps=" << frame << '\n';
            return;
        }
    }
    require(false, "large recovered group must arrive within preview limit");
}

void coordinatedBraking(bool delayed = false, bool reverse = false) {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-12, -8, -8}, {12, 8, 8}})),
            "braking volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "braking clock");
    const float dt = delayed ? 1.F / 60.F : .03125F;
    const float direction = reverse ? -1.F : 1.F;
    auto config = NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192);
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> group;
    for (std::size_t i = 0; i < group.size(); ++i) {
        const auto binding =
            NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F);
        const auto handle = engine.agent([&](auto& agent) {
            agent.flight()
                .radius(.25F)
                .height(.5F)
                .speed(2)
                .acceleration(4)
                .deceleration(6)
                .jerk(32)
                .reservations(binding);
        });
        require(handle.has_value(), "braking agent");
        group[i] = {*handle, {}};
        group[i].observed.position = {-6 * direction, i == 0 ? -2.F : 2.F, 0};
        require(engine.navigate(*handle,
                                group[i].observed.position,
                                {6 * direction, group[i].observed.position.y, 0})
                        .pathStatus
                    == PathStatus::success,
                "braking initial route");
    }
    require(engine.recoverReservations(*table, group, config).status == PathStatus::success,
            "braking initial admission");
    std::size_t frame{};
    const auto step = [&] {
        require(table->advance(1, static_cast<double>(frame++) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "braking advance");
        for (auto& observation : group) {
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            const auto output = engine.update(observation.agent, observation.observed, dt);
            require(output.movement.valid, "braking or resumed step");
            require(output.movement.desiredAcceleration.length() <= 6.001F
                        && output.movement.desiredJerk.length() <= 32.001F,
                    "physical deceleration and jerk bounds");
            integrate(observation.observed, output.movement, dt);
        }
    };
    for (std::size_t warmup = 0; warmup < (delayed ? 40U : 20U); ++warmup)
        step();
    require(table->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                == ReservationStatus::success,
            "crossing clock");
    for (auto& observation : group) {
        require(observation.observed.velocity.length() > 1, "braking starts with momentum");
        require(engine.navigate(observation.agent,
                                observation.observed.position,
                                {6 * direction, -observation.observed.position.y, 0})
                        .pathStatus
                    == PathStatus::success,
                "crossing replan");
    }
    require(engine.recoverReservations(*table, group, config).status == PathStatus::noPath,
            "crossing recovery must refuse before braking");
    auto impossible = group;
    impossible[0].observed.position.x = 11.7F;
    impossible[0].observed.velocity = {2, 0, 0};
    const auto beforeRefusal = table->sample(1, 1, table->info().seconds);
    require(engine.recoverReservations(*table, impossible, config.brake()).status
                == PathStatus::noPath,
            "insufficient physical stopping distance must refuse braking");
    require(table->sample(1, 1, table->info().seconds).position == beforeRefusal.position,
            "failed braking preserves the admitted group");
    const auto braking = engine.recoverReservations(*table, group, config.brake());
    require(braking.status == PathStatus::success, "collision-free coordinated braking admission");
    const auto before = group[0].observed;
    step();
    require(group[0].observed.velocity.length() > 0
                && group[0].observed.position != before.position,
            "braking must integrate momentum instead of freezing the body");
    while (frame < 100
           && (group[0].observed.velocity != Vec3{} || group[0].observed.acceleration != Vec3{}))
        step();
    for (const auto& observation : group)
        require(observation.observed.velocity == Vec3{}
                    && observation.observed.acceleration == Vec3{}
                    && engine.status(observation.agent).state == NavigationEngineAgentState::moving,
                "braked bodies must rest without claiming destination arrival");
    for (std::size_t i = 0; i < group.size(); ++i)
        require(group[i].observed.position == braking.schedules[i].terminal.position,
                "braking preview and execution must coincide");
    // A rejected resume must keep the admitted braking mode, not accelerate into the crossing.
    require(table->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                == ReservationStatus::success,
            "resume clock");
    require(engine.recoverReservations(*table, group, config.brake(false)).status
                == PathStatus::noPath,
            "unsafe resume remains refused");
    step();
    require(group[0].observed.velocity == Vec3{}, "failed resume retains braking");
    if (!delayed)
        for (const auto& observation : group)
            require(engine.navigate(observation.agent,
                                    observation.observed.position,
                                    {6 * direction, observation.observed.position.y, 0})
                            .pathStatus
                        == PathStatus::success,
                    "safe resumed route");
    require(table->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                == ReservationStatus::success,
            "safe resume clock");
    if (delayed) {
        std::size_t previewPoints{};
        for (const auto& observation : group) {
            const auto preview = engine.reservationTrajectory(observation.agent,
                                                              observation.observed,
                                                              NavigationMotionScheduleSettings{}
                                                                  .start(table->info().seconds)
                                                                  .step(dt)
                                                                  .steps(2048));
            require(preview.status == PathStatus::success, "resume quota preview");
            previewPoints += preview.points.size();
        }
        const auto retained = table->sample(1, 1, table->info().seconds);
        auto quota = config;
        require(
            engine.recoverReservations(*table, group, quota.delay().points(previewPoints)).status
                == PathStatus::budgetExceeded,
            "inserted departure wait is included in the shared output point quota");
        require(table->sample(1, 1, table->info().seconds).position == retained.position,
                "temporal quota failure cannot partially publish the group");
        const auto now = table->info().seconds;
        const std::array occupied{NavigationTimedPoint{{0, 0, 0}, now},
                                  NavigationTimedPoint{{0, 0, 0}, now + 1000}};
        require(table->reserve(1, 99, 1, occupied).status == ReservationStatus::success,
                "stationary untouched peer admitted outside current braking occupancy");
        require(engine.recoverReservations(*table, group, config.delay()).status
                    == PathStatus::budgetExceeded,
                "bounded delay search cannot bypass a continuously occupied crossing");
        require(table->info().agents == 3 && table->sample(1, 1, now).position == retained.position,
                "failed scheduling preserves both group and untouched owner");
        require(table->release(1, 99) == ReservationStatus::success, "release external crossing");
    }
    const auto resumed = engine.recoverReservations(*table, group, config.delay(delayed));
    require(resumed.status == PathStatus::success, "safe resume admitted");
    if (delayed) {
        require(resumed.schedules[1].points[0].position == resumed.schedules[1].points[1].position,
                "crossing group resumes with an occupied departure wait");
        const double delay =
            resumed.schedules[1].points[1].seconds - resumed.schedules[1].points[0].seconds;
        const double ticks = delay / static_cast<double>(dt);
        const auto limits = NavigationReservationSettings{};
        require(delay > 0
                    && delay <= limits.delayStepSeconds
                                    * static_cast<double>(limits.maximumDelaySteps)
                    && std::abs(ticks - std::round(ticks)) < 1e-8,
                "departure respects delay budget and fixed simulation step");
    }
    while (frame < 2048
           && (engine.status(group[0].agent).state != NavigationEngineAgentState::succeeded
               || engine.status(group[1].agent).state != NavigationEngineAgentState::succeeded))
        step();
    for (const auto& observation : group)
        require(engine.status(observation.agent).state == NavigationEngineAgentState::succeeded,
                "braked group must resume to its destinations");
}
void priorityOrders(bool reverse, std::size_t count = 2) {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-10, -10, -4}, {10, 10, 4}})),
            "priority world");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "priority clock");
    constexpr float dt = .03125F;
    const float sign = reverse ? -1.F : 1.F;
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> group(count);
    const std::array starts{Vec3{-6 * sign, 0, 0}, Vec3{0, 0, 0}, Vec3{0, 3 * sign, 0}};
    const std::array goals{Vec3{6 * sign, 0, 0}, Vec3{0, 6 * sign, 0}, Vec3{6 * sign, 3 * sign, 0}};
    for (std::size_t i = 0; i < group.size(); ++i) {
        const auto handle = engine.agent([&](auto& agent) {
            agent.flight().radius(.25F).height(.5F).speed(2).reservations(
                NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F));
        });
        require(handle.has_value(), "priority actor");
        group[i].agent = *handle;
        group[i].observed.position = starts[i];
        require(engine.navigate(*handle, starts[i], goals[i]).pathStatus == PathStatus::success,
                "priority route");
    }
    auto config = NavigationReservationRecoverySettings{}.step(dt).steps(1024).points(4096).delay();
    require(engine.recoverReservations(*table, group, config).status != PathStatus::success
                && table->info().agents == 0,
            "input priority blocked by a stationary peer preserves table");
    const std::size_t orders = count == 2 ? 2 : 6;
    require(engine.recoverReservations(*table, group, config.orders(orders - 1)).status
                    != PathStatus::success
                && table->info().agents == 0,
            "priority attempt quota is enforced atomically");
    const auto admitted = engine.recoverReservations(*table, group, config.orders(orders));
    require(admitted.status == PathStatus::success,
            "second priority order clears the occupied crossing");
    require(admitted.schedules[0].points.front().position == starts[0]
                && admitted.schedules[1].points.front().position == starts[1],
            "output preserves caller order");
    std::size_t frame{};
    for (; frame < 1024; ++frame) {
        require(table->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "priority advance");
        bool complete = true;
        for (auto& observation : group) {
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto command = engine.update(observation.agent, observation.observed, dt);
            require(command.movement.valid, "reordered physical execution");
            integrate(observation.observed, command.movement, dt);
        }
        for (std::size_t i = 0; i < count; ++i)
            for (std::size_t j = i + 1; j < count; ++j)
                require(distance(group[i].observed.position, group[j].observed.position) > 1.F,
                        "reordered bodies remain separated");
        if (complete)
            break;
    }
    require(frame < 1024, "reordered bodies arrive");
    std::cout << "priority_reordered_arrivals=" << count << " reverse=" << reverse
              << " steps=" << frame << '\n';
}
} // namespace
int main() {
    try {
        recovery();
        largeGroup();
        largeGroup(128);
        largeGroup(128, true);
        coordinatedBraking();
        coordinatedBraking(true);
        coordinatedBraking(true, true);
        priorityOrders(false);
        priorityOrders(true);
        priorityOrders(false, 3);
        priorityOrders(true, 3);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
