#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/navigation_cbs_reservations.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

#include "allocation_failure.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
auto table() {
    auto result = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(128).points(65536).delayStep(.125).delaySteps(32));
    require(result->advance(1, 0) == ReservationStatus::success, "table clock");
    return result;
}
NavigationPreparedReservation route(const std::shared_ptr<NavigationReservations>& table,
                                    std::uint64_t owner,
                                    std::vector<NavigationTimedPoint> points) {
    NavigationPreparedReservation result;
    result.execution.source(table).owner(1, owner).body(.1F);
    result.observed.position = points.front().position;
    result.schedule.status = PathStatus::success;
    result.schedule.terminal.position = points.back().position;
    result.schedule.steps = points.size() - 1;
    result.schedule.points = std::move(points);
    result.canWait = true;
    return result;
}
NavigationReservationRecoverySettings recovery() {
    return NavigationReservationRecoverySettings{}
        .step(.03125F)
        .hold(1)
        .margin(.02F)
        .delay()
        .orders(2)
        .agents(128)
        .points(65536)
        .steps(4096);
}
void simultaneousCycle(bool reverse) {
    auto reservations = table();
    const float sign = reverse ? -1.F : 1.F;
    std::array agents{route(reservations,
                            1,
                            {{{-2 * sign, 0, 0}, 0},
                             {{0, -2, 0}, 1},
                             {{2 * sign, 0, 0}, 2},
                             {{2 * sign, 0, 0}, 3}}),
                      route(reservations,
                            2,
                            {{{2 * sign, 0, 0}, 0},
                             {{0, 2, 0}, 1},
                             {{-2 * sign, 0, 0}, 2},
                             {{-2 * sign, 0, 0}, 3}})};
    const auto settings = recovery();
    const auto priority =
        publishMotionReservations(*reservations, {agents.begin(), agents.end()}, settings);
    require(priority.status == PathStatus::budgetExceeded && reservations->info().agents == 0,
            "retained negative: neither priority can leave while all other starts stay occupied");
    const auto preview = previewCbsMotionReservations(*reservations, agents, settings);
    require(preview.status == PathStatus::success && reservations->info().agents == 0,
            "CBS permits simultaneous physical departures without publishing preview");
    const auto published = publishCbsMotionReservations(*reservations, agents, settings);
    require(published.status == PathStatus::success && reservations->info().agents == 2,
            "cycle published atomically");
    for (std::size_t a = 0; a < agents.size(); ++a) {
        const auto& points = published.schedules[a].points;
        require(points.size() == agents[a].schedule.points.size(), "zero optimal delay");
        for (std::size_t i = 1; i < points.size(); ++i)
            require(reservations->checkStep(1, a + 1, .1F, points[i - 1], points[i]).status
                        == ReservationStatus::success,
                    "every physical segment admitted");
    }
}
void quotasAndConstraints() {
    auto reservations = table();
    std::array agents{route(reservations, 1, {{{-2, 0, 0}, 0}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}}),
                      route(reservations, 2, {{{0, -2, 0}, 0}, {{0, 2, 0}, 2}, {{0, 2, 0}, 3}})};
    auto settings = recovery();
    const auto preview = previewCbsMotionReservations(*reservations, agents, settings);
    require(preview.status == PathStatus::success, "CBS branches at continuous crossing");
    require(preview.schedules[0].points.size() + preview.schedules[1].points.size() == 7,
            "one departure delayed, one exact route retained");
    for (int kind = 0; kind < 4; ++kind) {
        NavigationReservationCbsSettings quota;
        if (kind == 0)
            quota.maximumNodes = 1;
        if (kind == 1)
            quota.maximumExpansions = 1;
        if (kind == 2)
            quota.maximumBytes = 1;
        if (kind == 3)
            quota.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
        const auto refused = publishCbsMotionReservations(*reservations, agents, settings, quota);
        require(refused.status == PathStatus::budgetExceeded && refused.schedules.empty()
                    && reservations->info().agents == 0,
                "all quotas preserve table and output");
        require(!quota.memoryBudget || quota.memoryBudget->used() == 0, "shared charges released");
    }
    auto noWait = agents;
    for (auto& agent : noWait)
        agent.canWait = false;
    require(previewCbsMotionReservations(*reservations, noWait, settings).status
                == PathStatus::noPath,
            "engaged actions cannot acquire artificial departure waits");
    auto moving = agents;
    for (auto& agent : moving)
        agent.observed.velocity = {1, 0, 0};
    require(previewCbsMotionReservations(*reservations, moving, settings).status
                == PathStatus::noPath,
            "a moving observation cannot be stopped by canWait");
    QueryControl cancelled;
    cancelled.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(publishCbsMotionReservations(*reservations, agents, settings, {}, cancelled).status
                    == PathStatus::cancelled
                && reservations->info().agents == 0,
            "cancellation atomic");
    QueryControl deadline;
    deadline.deadline = std::chrono::steady_clock::now();
    require(previewCbsMotionReservations(*reservations, agents, settings, {}, deadline).status
                == PathStatus::timedOut,
            "deadline bounded");
    require(
        previewCbsMotionReservations(
            *reservations, agents, settings, NavigationReservationCbsSettings{}.control(cancelled))
                .status
            == PathStatus::cancelled,
        "configured cancellation reaches standalone CBS preview");
    require(
        previewCbsMotionReservations(
            *reservations, agents, settings, NavigationReservationCbsSettings{}.control(deadline))
                .status
            == PathStatus::timedOut,
        "configured deadline reaches standalone CBS preview");
    auto token = std::make_shared<std::atomic_bool>(false);
    QueryControl execution;
    execution.cancellationFlag = token;
    const auto late = motion_detail::publishCbsMotionReservationsChecked(
        *reservations,
        agents,
        settings,
        NavigationReservationCbsSettings{}.control(execution),
        {},
        [&] {
            token->store(true);
            return PathStatus::success;
        },
        {});
    require(late.status == PathStatus::cancelled && late.schedules.empty()
                && late.conflict.status != ReservationStatus::success
                && reservations->info().agents == 0,
            "configured cancellation after validation prevents publication");
    const std::array obstacle{NavigationTimedPoint{{0, 0, 0}, 0},
                              NavigationTimedPoint{{0, 0, 0}, 20}};
    require(reservations->reserve(1, 99, .25F, obstacle).status == ReservationStatus::success,
            "third party installed");
    const auto blocked = publishCbsMotionReservations(*reservations, agents, settings);
    require(blocked.status == PathStatus::noPath && reservations->info().agents == 1
                && reservations->sample(1, 99, 0).status == ReservationStatus::success,
            "third-party occupancy is retained after no solution");
}
void physicalExecution(bool reverse, std::ostream* evidence) {
    constexpr float dt = .03125F;
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-10, -10, -4}, {10, 10, 4}})),
            "physical volume");
    auto reservations = table();
    const float sign = reverse ? -1.F : 1.F;
    const std::array starts{Vec3{-4 * sign, 0, 0}, Vec3{0, -6 * sign, 0}};
    const std::array goals{Vec3{4 * sign, 0, 0}, Vec3{0, 6 * sign, 0}};
    std::array<NavigationEngineAgentHandle, 2> handles;
    std::array<NavigationPreparedReservation, 2> agents;
    std::array<MovementState, 2> observed;
    for (std::size_t a = 0; a < agents.size(); ++a) {
        agents[a].execution.source(reservations).owner(1, a + 1).body(.4F);
        const auto handle = engine.agent([&](auto& agent) {
            agent.flight()
                .radius(.2F)
                .height(.4F)
                .speed(a == 0 ? 2.F : 3.F)
                .reservations(agents[a].execution);
        });
        require(handle.has_value(), "physical agent with individual speed");
        handles[a] = *handle;
        observed[a].position = starts[a];
        require(engine.navigate(*handle, starts[a], goals[a]).pathStatus == PathStatus::success,
                "fine route accepted for this body");
        agents[a].observed = observed[a];
        agents[a].canWait = true;
        agents[a].schedule = engine.reservationTrajectory(
            *handle, observed[a], NavigationMotionScheduleSettings{}.step(dt).steps(4096).hold(1));
        require(agents[a].schedule.status == PathStatus::success, "actual controller forecast");
    }
    NavigationReservationCbsSettings cbs;
    cbs.maximumExpansions = 4000000;
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observations;
    for (std::size_t a = 0; a < agents.size(); ++a)
        observations[a] = {handles[a], observed[a]};
    const auto published =
        engine.recoverReservations(*reservations, observations, recovery().cbs(cbs));
    require(published.status == PathStatus::success, "physical CBS admission");
    std::size_t frame{};
    for (; frame < 4096; ++frame) {
        require(reservations->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "physical clock");
        bool complete = true;
        for (std::size_t a = 0; a < agents.size(); ++a) {
            if (engine.status(handles[a]).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto command = engine.update(handles[a], observed[a], dt);
            require(command.movement.valid, "reserved CBS command remains physically executable");
            observed[a].position += command.movement.desiredVelocity * dt;
            observed[a].velocity = command.movement.desiredVelocity;
            observed[a].acceleration = command.movement.desiredAcceleration;
            observed[a].forward = command.movement.desiredForward;
            observed[a].up = command.movement.desiredUp;
            if (evidence)
                *evidence << (reverse ? "reverse" : "forward") << ',' << frame + 1 << ',' << a
                          << ',' << static_cast<double>(frame + 1) * static_cast<double>(dt) << ','
                          << observed[a].position.x << ',' << observed[a].position.y << ','
                          << observed[a].position.z << ',' << observed[a].velocity.length() << ','
                          << (a == 0 ? 2 : 3) << '\n';
        }
        if (complete)
            break;
    }
    require(frame < 4096, "physical group arrives in both directions");
    std::cout << "CBS physical " << (reverse ? "reverse" : "forward") << ": " << frame
              << " fixed frames, individual speeds 2/3\n";
}
void failuresAndCallbacks() {
    auto reservations = table();
    const std::array agents{
        route(reservations, 1, {{{-2, 0, 0}, 0}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}}),
        route(reservations, 2, {{{0, -2, 0}, 0}, {{0, 2, 0}, 2}, {{0, 2, 0}, 3}})};
    const auto settings = recovery().cbs();
    const auto refused =
        motion_detail::publishCbsMotionReservationsChecked(*reservations,
                                                           agents,
                                                           settings,
                                                           settings.cbsSettings,
                                                           {},
                                                           [] { return PathStatus::staleVolume; },
                                                           {});
    require(refused.status == PathStatus::staleVolume
                && refused.conflict.status == ReservationStatus::stale && refused.schedules.empty()
                && reservations->info().agents == 0,
            "late terrain refusal exposes no successful reservation or schedule");
    bool validated{};
    const auto interrupted = motion_detail::publishCbsMotionReservationsChecked(
        *reservations,
        agents,
        settings,
        settings.cbsSettings,
        {},
        [&] {
            validated = true;
            return PathStatus::success;
        },
        [&] { return validated ? PathStatus::cancelled : PathStatus::success; });
    require(validated && interrupted.status == PathStatus::cancelled
                && interrupted.conflict.status != ReservationStatus::success
                && interrupted.schedules.empty() && reservations->info().agents == 0,
            "last cancellation before commit preserves all owners");
    auto sameGoal = agents;
    sameGoal[1].schedule.points[1].position = sameGoal[0].schedule.points.back().position;
    sameGoal[1].schedule.points.back().position = sameGoal[0].schedule.points.back().position;
    sameGoal[1].schedule.terminal.position = sameGoal[0].schedule.points.back().position;
    require(previewCbsMotionReservations(
                *reservations, sameGoal, settings, NavigationReservationCbsSettings{}.nodes(1))
                    .status
                == PathStatus::noPath,
            "coincident held goals prove noPath before consuming the CBS tree budget");
    std::size_t failures{};
    for (std::size_t ordinal = 0; ordinal < 512; ++ordinal) {
        NavigationReservationRecovery result;
        bool escaped{};
        allocation_failure::arm(ordinal);
        try {
            result = publishCbsMotionReservations(*reservations, agents, settings);
        } catch (const std::bad_alloc&) {
            escaped = true;
        }
        const bool injected = allocation_failure::disarm();
        require(!escaped, "allocation refusal stays within the public CBS result contract");
        if (!injected) {
            require(failures > 0 && result.status == PathStatus::success,
                    "allocation sweep completes");
            break;
        }
        ++failures;
        require(result.status == PathStatus::budgetExceeded
                    && result.conflict.status == ReservationStatus::budgetExceeded
                    && result.schedules.empty() && reservations->info().agents == 0,
                "every allocation refusal preserves publication and coherent diagnostics");
        require(ordinal + 1 < 512, "allocation sweep covers every ordinary call site");
    }
    std::cout << "CBS: " << failures << " ordinary allocation refusals passed\n";
}
void largeGroup() {
    auto reservations = table();
    std::vector<NavigationPreparedReservation> agents;
    for (std::size_t a = 0; a < 64; ++a) {
        const float y = static_cast<float>(a) * 2;
        agents.push_back(
            route(reservations, a + 1, {{{-2, y, 0}, 0}, {{2, y, 0}, 2}, {{2, y, 0}, 3}}));
    }
    NavigationReservationCbsSettings cbs;
    cbs.memoryBudget = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    const auto result = publishCbsMotionReservations(*reservations, agents, recovery(), cbs);
    require(result.status == PathStatus::success && result.schedules.size() == 64
                && reservations->info().agents == 64 && cbs.memoryBudget->used() == 0,
            "64-agent root uses bounded shared memory and releases search storage");
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream evidence;
        if (argc > 1) {
            evidence.open(argv[1]);
            require(static_cast<bool>(evidence), "CSV output");
            evidence << std::setprecision(10)
                     << "direction,frame,agent,seconds,x,y,z,speed,maximum_speed\n";
        }
        simultaneousCycle(false);
        simultaneousCycle(true);
        quotasAndConstraints();
        physicalExecution(false, evidence.is_open() ? &evidence : nullptr);
        physicalExecution(true, evidence.is_open() ? &evidence : nullptr);
        largeGroup();
        failuresAndCallbacks();
        std::cout << "Physical CBS reservations passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
