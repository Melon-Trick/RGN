#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <utility>
#include <vector>

#include "beyond_the_stars/engine/navigation_engine_settings.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
class MutableProvider final : public INavigationProvider {
public:
    NavDomain domain() const noexcept override {
        return navigation_domains::volume;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{-12, -12, -6}, {12, 12, 6}};
    }
    std::uint64_t revision() const noexcept override {
        return generation;
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        if (onQuery)
            onQuery();
        if (blockSecond && start.y > 0)
            return {PathStatus::noPath, {}, "closed lane"};
        if (projectGoal)
            goal.x += 2;
        Path path;
        path.points = {{start}, {{0, start.y, detour}}, {goal}};
        path.length =
            distance(start, path.points[1].position) + distance(path.points[1].position, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }
    std::uint64_t generation{1};
    float detour{};
    bool blockSecond{};
    bool projectGoal{};
    std::function<void()> onQuery;
};
void atomicRefusals() {
    NavigationEngine engine;
    auto provider = std::make_shared<MutableProvider>();
    require(static_cast<bool>(engine.registerProvider(provider)), "mutable provider");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "atomic clock");
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    NavigationRequestSettings query;
    query.pathfinding.execution.addRuntimeCancellationFlag(cancelled);
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> group;
    for (std::size_t i = 0; i < 2; ++i) {
        auto agent = engine.agent([&](auto& a) {
            a.flight().radius(.25F).speed(2).reservations(
                NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F));
        });
        require(agent.has_value(), "atomic agent");
        group[i] = {*agent, {}};
        group[i].observed.position = {-8, i == 0 ? -4.F : 4.F, 0};
        require(engine.navigate(*agent,
                                group[i].observed.position,
                                {8, group[i].observed.position.y, 0},
                                query)
                        .pathStatus
                    == PathStatus::success,
                "atomic initial route");
    }
    const auto config = NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192);
    require(engine.recoverReservations(*table, group, config).status == PathStatus::success,
            "atomic initial admission");
    const auto route = engine.route(group[0].agent);
    const auto oldSample = table->sample(1, 1, 2);
    const auto unchanged = [&] {
        require(table->sample(1, 1, 2).position == oldSample.position
                    && engine.route(group[0].agent)->path.length == route->path.length,
                "prepared first agent must not be published on group failure");
    };
    const std::array goals{Vec3{6, -4, 0}, Vec3{6, 4, 0}};
    const auto oldRequest = engine.status(group[0].agent).request;
    require(engine.appendDestination(group[0].agent, {-8, -4, 0}), "retain queued destination");
    auto insufficient = config;
    insufficient.points(2);
    require(engine.navigateReservations(*table, group, goals, insufficient).status
                == PathStatus::budgetExceeded,
            "new goals must not bypass preview budget");
    unchanged();
    require(engine.status(group[0].agent).request == oldRequest
                && engine.status(group[0].agent).destination == Vec3{8, -4, 0},
            "refused retarget preserves request and destination");
    require(engine.navigateReservations(*table, group, std::span(goals).first(1), config).status
                == PathStatus::invalidRequest,
            "mismatched goals rejected");
    require(engine.navigateReservations(*table, group, {}, config).status
                == PathStatus::invalidRequest,
            "empty goals rejected");
    ++provider->generation;
    provider->detour = 2;
    provider->blockSecond = true;
    require(engine.replanReservations(*table, group, config).status == PathStatus::noPath,
            "second agent impossible");
    unchanged();
    require(engine.navigateReservations(*table, group, goals, config).status == PathStatus::noPath,
            "last agent refusal preserves all old goals");
    unchanged();
    require(engine.status(group[0].agent).request == oldRequest
                && engine.status(group[0].agent).destination == Vec3{8, -4, 0},
            "partial retarget does not replace identity");
    const std::array formationSlots{NavigationFormationSlot{1, goals[0], .6F},
                                    NavigationFormationSlot{2, goals[1], .6F}};
    const auto formationSettings =
        NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const auto form = [&] {
        return engine.navigateFormation(
            *table, group, {}, formationSettings, config, formationSlots);
    };
    require(form().admission.status == PathStatus::noPath, "infeasible formation preserves routes");
    unchanged();
    provider->blockSecond = false;
    ++provider->generation;
    provider->onQuery = [&] { cancelled->store(true); };
    require(engine.replanReservations(*table, group, config).status == PathStatus::cancelled,
            "cancellation preserved");
    unchanged();
    require(form().admission.status == PathStatus::cancelled,
            "cancelled formation preserves routes");
    unchanged();
    cancelled->store(false);
    provider->onQuery = [&] { ++provider->generation; };
    require(form().admission.status == PathStatus::staleVolume,
            "formation generation changed during costs");
    unchanged();
    provider->onQuery = {};
    cancelled->store(false);
    provider->projectGoal = true;
    ++provider->generation;
    require(form().admission.status == PathStatus::noPath,
            "projected endpoints are not assigned target arrivals");
    unchanged();
    provider->projectGoal = false;
    ++provider->generation;
    auto duplicate = group;
    duplicate[1] = duplicate[0];
    require(engine.replanReservations(*table, duplicate, config).status
                == PathStatus::invalidRequest,
            "duplicate observations refuse");
    unchanged();
    const std::array obstacle{NavigationTimedPoint{{0, -4, 2}, 0},
                              NavigationTimedPoint{{0, -4, 2}, 100}};
    require(table->reserve(1, 99, 1, obstacle).status == ReservationStatus::success,
            "untouched occupant");
    require(engine.replanReservations(*table, group, config).status == PathStatus::noPath,
            "retained peer blocks new geometry");
    unchanged();
    require(table->info().agents == 3, "untouched occupant retained");
    std::cout << "atomic refusals: impossible route, cancellation, duplicate and untouched owner\n";
}
void editedVolume(bool reverse, std::ostream* evidence) {
    NavigationEngine engine;
    auto built = Volume::empty({{-12, -12, -6}, {12, 12, 6}}, {.5F, 0});
    require(static_cast<bool>(built), "volume build");
    require(static_cast<bool>(engine.addVolume(built.volume)), "register volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "table clock");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> group;
    auto config = NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192).delay();
    for (std::size_t i = 0; i < group.size(); ++i) {
        auto handle = engine.agent([&](auto& a) {
            a.flight().radius(.25F).height(.5F).speed(3).reservations(
                NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.4F));
        });
        require(handle.has_value(), "agent");
        group[i].agent = *handle;
        group[i].observed.position = {reverse ? 8.F : -8.F, i == 0 ? -4.F : 4.F, 0};
        auto goal = group[i].observed.position;
        goal.x = -goal.x;
        require(engine.navigate(*handle, group[i].observed.position, goal).pathStatus
                    == PathStatus::success,
                "initial route");
    }
    require(engine.recoverReservations(*table, group, config).status == PathStatus::success,
            "initial schedules");
    const auto oldRoute = engine.route(group[0].agent);
    const auto oldSample = table->sample(1, 1, 2);
    // A wall through both original corridors. Routes must use free space above/below/around it.
    const Aabb wall{{-1, -7, -2}, {1, 7, 2}};
    require(built.volume->setOccupied(wall, true) > 0, "edit occupancy");
    if (evidence) {
        const auto low = built.volume->voxelBounds(*built.volume->worldToVoxel(wall.min)).min;
        const auto high = built.volume->voxelBounds(*built.volume->worldToVoxel(wall.max)).max;
        for (auto corner : {low, high})
            *evidence << reverse << ",wall,0,0," << corner.x << ',' << corner.y << ',' << corner.z
                      << '\n';
    }

    if (!reverse)
        engine.notifyNavigationChanged(wall);
    for (int i = 0; i < 3; ++i) {
        const auto refused = engine.update(group[0].agent, group[0].observed, dt);
        require(refused.state == NavigationEngineAgentState::awaitingPath
                    && !refused.movement.valid,
                "reserved route cannot bypass coordinated replan");
    }
    require(engine.runtimeStats().automaticRepaths == 0, "no individual async job");
    const auto stale = engine.recoverReservations(*table, group, config);
    require(stale.status == PathStatus::staleVolume, "old route not recovered across edit");
    auto quota = config;
    quota.points(2);
    require(engine.replanReservations(*table, group, quota).status == PathStatus::budgetExceeded,
            "preview quota");
    require(table->sample(1, 1, 2).position == oldSample.position
                && engine.route(group[0].agent)->path.points.size() == oldRoute->path.points.size(),
            "refusal leaves group untouched");
    const auto started = std::chrono::steady_clock::now();
    const auto replanned = engine.replanReservations(*table, group, config);
    const auto replanMs =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
            .count();
    if (replanned.status != PathStatus::success)
        std::cerr << "replan status=" << static_cast<int>(replanned.status)
                  << " agent=" << replanned.failedAgent << '\n';
    require(replanned.status == PathStatus::success, "new routes admitted together");
    const auto newRoute = engine.route(group[0].agent);
    require(newRoute && newRoute->path.length > oldRoute->path.length,
            "route detours around new occupied cells");
    if (evidence) {
        for (const auto& point : oldRoute->path.points)
            *evidence << reverse << ",old,0,0," << point.position.x << ',' << point.position.y
                      << ',' << point.position.z << '\n';
        for (std::size_t i = 0; i < group.size(); ++i)
            for (const auto& point : engine.route(group[i].agent)->path.points)
                *evidence << reverse << ",route," << i << ",0," << point.position.x << ','
                          << point.position.y << ',' << point.position.z << '\n';
    }
    std::size_t frame{};
    for (; frame < 2048; ++frame) {
        require(table->advance(1, static_cast<double>(frame) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "clock");
        bool complete = true;
        for (std::size_t i = 0; i < group.size(); ++i) {
            auto& observation = group[i];
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            auto output = engine.update(observation.agent, observation.observed, dt);
            require(output.movement.valid, "replanned physical step");
            observation.observed.position += output.movement.desiredVelocity * dt;
            observation.observed.velocity = output.movement.desiredVelocity;
            observation.observed.acceleration = output.movement.desiredAcceleration;
            observation.observed.forward = output.movement.desiredForward;
            observation.observed.up = output.movement.desiredUp;
            require(!wall.expanded(.25F).contains(observation.observed.position),
                    "no body enters edited wall");
            if (evidence)
                *evidence << reverse << ",physical," << i << ','
                          << static_cast<double>(frame + 1) * static_cast<double>(dt) << ','
                          << observation.observed.position.x << ','
                          << observation.observed.position.y << ','
                          << observation.observed.position.z << '\n';
        }
        require(distance(group[0].observed.position, group[1].observed.position) > .8F,
                "physical separation");
        if (complete)
            break;
    }
    require(frame < 2048, "both agents arrive after edit");
    std::cout << "edited_volume reverse=" << reverse << " steps=" << frame
              << " agents=2 replan_ms=" << replanMs << "\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream output;
        if (argc > 1) {
            output.open(argv[1]);
            output << "reverse,kind,agent,seconds,x,y,z\n";
        }
        atomicRefusals();
        editedVolume(false, output ? &output : nullptr);
        editedVolume(true, output ? &output : nullptr);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
