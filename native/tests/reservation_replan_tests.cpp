#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/reservation/recovery_validation.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <latch>
#include <limits>
#include <memory>
#include <ratio>
#include <semaphore>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "rgn/engine/navigation_engine_settings.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_formation.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"
using namespace rgn;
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
struct ReplanCallbackFixture {
    using Planning = engine_detail::ServicePlanning;
    NavigationService service;
    std::shared_ptr<MutableProvider> provider = std::make_shared<MutableProvider>();
    std::shared_ptr<NavigationReservations> table = std::make_shared<NavigationReservations>();
    NavigationReservationRecoverySettings settings =
        NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192);
    std::array<Planning::ReservationReplan, 2> requests;
    std::array<NavigationServiceOutput, 2> before;
    NavigationReservationRecovery initial;

    explicit ReplanCallbackFixture(bool reverse) {
        require(service.registerProvider(provider).has_value(), "callback provider");
        require(table->advance(1, 0) == ReservationStatus::success, "callback table clock");
        std::array<NavigationReservationObservation<NavigationAgentHandle>, 2> observations;
        for (std::size_t i = 0; i < requests.size(); ++i) {
            NavigationAgentProfile profile;
            profile.domains = NavigationDomainSet{navigation_domains::volume};
            profile.radius = .25F;
            profile.height = .5F;
            profile.maximumSpeed = 2;
            const auto handle = service.registerAgent(profile);
            require(handle.has_value(), "callback agent");
            require(service.setReservationExecution(
                        *handle,
                        NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F)),
                    "callback execution binding");
            const Vec3 start{reverse ? 8.F : -8.F, i == 0 ? -4.F : 4.F, 0};
            const Vec3 goal{-start.x, start.y, 0};
            require(service.navigate(*handle, start, goal).has_value(), "callback initial request");
            observations[i] = {*handle, {}};
            observations[i].observed.position = start;
            requests[i].observation = observations[i];
            requests[i].destination = Vec3{reverse ? -6.F : 6.F, start.y, 0};
            requests[i].newRequest = true;
            before[i] = service.status(*handle);
        }
        initial = service.recoverReservations(*table, observations, settings);
        require(initial.status == PathStatus::success, "callback initial publication");
    }
    void unchanged() const {
        for (std::size_t i = 0; i < requests.size(); ++i) {
            const auto actual = service.status(requests[i].observation.agent);
            require(actual.request == before[i].request
                        && actual.destination == before[i].destination,
                    "callback refusal preserves live request and destination");
            for (const auto& point : initial.schedules[i].points) {
                const auto sample = table->sample(1, i + 1, point.seconds);
                require(sample.status == ReservationStatus::success
                            && sample.position == point.position,
                        "callback refusal preserves every published schedule knot");
            }
        }
    }
    NavigationReservationRecovery run(const Planning::ReservationAdmissionStrategy& admission = {},
                                      const std::function<PathStatus()>& generations = {}) {
        return Planning::replanReservations(
            service, *table, requests, settings, generations, admission);
    }
};
void heldCallbackControl(bool reverse) {
    ReplanCallbackFixture f(reverse);
    f.requests[0].destination.reset();
    f.requests[0].newRequest = false;
    f.requests[0].settings.pathfinding.execution.cancellationFlag =
        std::make_shared<std::atomic_bool>(true);
    unsigned calls{};
    const auto result = f.run(
        [&](const auto&, const auto&, const auto& validate, const auto& interrupt, auto, auto) {
            ++calls;
            require(interrupt() == PathStatus::success && validate() == PathStatus::success,
                    "held replacement has no prepared controller to interrupt or revalidate");
            f.unchanged();
            engine_detail::ServicePlanning::ReservationAdmission refused;
            refused.recovery.status = PathStatus::noPath;
            return refused;
        });
    require(calls == 1 && result.status == PathStatus::noPath, "held callback refusal");
    f.unchanged();
}
void callbackRefusalAttribution(bool reverse, bool generationFirst) {
    ReplanCallbackFixture f(reverse);
    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    f.requests[0].settings.pathfinding.execution.cancellationFlag = cancellation;
    unsigned generations{};
    const auto result = f.run(
        [&](const auto&, const auto&, const auto& validate, const auto& interrupt, auto, auto) {
            cancellation->store(true);
            if (generationFirst)
                require(validate() == PathStatus::staleVolume && generations == 1,
                        "owner generation check precedes query interruption");
            require(interrupt() == PathStatus::cancelled,
                    "callback sees the retained query control");
            engine_detail::ServicePlanning::ReservationAdmission refused;
            refused.recovery.status = PathStatus::cancelled;
            refused.recovery.failedAgent = 1;
            return refused;
        },
        generationFirst ? std::function<PathStatus()>{[&] {
            ++generations;
            return PathStatus::staleVolume;
        }}
                        : std::function<PathStatus()>{});
    require(result.status == PathStatus::cancelled && result.failedAgent == 1,
            "nonaccepted admission keeps its supplied attribution despite a prior interrupt");
    f.unchanged();
}
void callbackSourceRefusal(bool reverse) {
    ReplanCallbackFixture f(reverse);
    unsigned calls{};
    const auto result = f.run({}, [&] {
        ++calls;
        ++f.provider->generation;
        return PathStatus::success;
    });
    require(calls > 0 && result.status == PathStatus::staleVolume && result.failedAgent == 0,
            "native publication attributes the stale prepared route after owner callbacks");
    f.unchanged();
}
void callbackPublishedHandoff(bool reverse) {
    ReplanCallbackFixture f(reverse);
    unsigned calls{};
    const auto result = f.run([&](const auto&,
                                  const auto& candidates,
                                  const auto& validate,
                                  const auto& interrupt,
                                  auto,
                                  auto) {
        ++calls;
        f.unchanged();
        auto published = motion_detail::recoverMotionReservationsChecked(
            *f.table, candidates, f.settings, validate, interrupt);
        require(published.status == PathStatus::success, "delegated native admission publishes");
        for (std::size_t i = 0; i < f.requests.size(); ++i)
            require(f.service.status(f.requests[i].observation.agent).request
                        == f.before[i].request,
                    "publication callback cannot install the replacement controller");
        return engine_detail::ServicePlanning::ReservationAdmission{std::move(published), true};
    });
    require(calls == 1 && result.status == PathStatus::success, "delegated admission handoff");
    for (std::size_t i = 0; i < f.requests.size(); ++i) {
        const auto actual = f.service.status(f.requests[i].observation.agent);
        require(actual.request != f.before[i].request
                    && actual.destination == *f.requests[i].destination,
                "successful publication transfers both live requests afterwards");
    }
}
void callbackOwnership(bool reverse) {
    heldCallbackControl(reverse);
    callbackRefusalAttribution(reverse, false);
    callbackRefusalAttribution(reverse, true);
    callbackSourceRefusal(reverse);
    callbackPublishedHandoff(reverse);
    std::cout << "collective callback ownership reverse=" << reverse << " cases=5\n";
}
struct EngineReconciliationFixture {
    NavigationEngine engine{NavigationEngineSettings{}.workers(1)};
    std::shared_ptr<MutableProvider> provider = std::make_shared<MutableProvider>();
    std::shared_ptr<NavigationReservations> table = std::make_shared<NavigationReservations>();
    NavigationReservationRecoverySettings settings =
        NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192);
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observations;
    std::array<Vec3, 2> goals;
    std::array<NavigationEngineFrame, 2> before;
    NavigationReservationRecovery initial;

    explicit EngineReconciliationFixture(bool reverse) {
        require(static_cast<bool>(engine.registerProvider(provider)), "adapter provider");
        require(table->advance(1, 0) == ReservationStatus::success, "adapter table clock");
        for (std::size_t i = 0; i < observations.size(); ++i) {
            const auto handle = engine.agent([&](auto& agent) {
                agent.flight().radius(.25F).height(.5F).speed(2).reservations(
                    NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F));
            });
            require(handle.has_value(), "adapter agent");
            const Vec3 start{reverse ? 8.F : -8.F, i == 0 ? -4.F : 4.F, 0};
            observations[i] = {*handle, {}};
            observations[i].observed.position = start;
            goals[i] = {reverse ? -6.F : 6.F, start.y, 0};
            require(static_cast<bool>(engine.navigate(*handle, start, {-start.x, start.y, 0})),
                    "adapter initial request");
            before[i] = engine.status(*handle);
        }
        initial = engine.recoverReservations(*table, observations, settings);
        require(initial.status == PathStatus::success, "adapter initial publication");
    }
    NavigationReservationRecovery
    navigate(bool catalog,
             std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> group) {
        return catalog ? engine
                             .navigateReservationCatalog(
                                 *table,
                                 group,
                                 goals,
                                 NavigationReservationRouteCatalogSettings{}.routes(1),
                                 settings)
                             .catalog.recovery
                       : engine.navigateReservations(*table, group, goals, settings);
    }
    void unchanged() const {
        for (std::size_t i = 0; i < observations.size(); ++i) {
            const auto actual = engine.status(observations[i].agent);
            require(actual.request == before[i].request
                        && actual.destination == before[i].destination,
                    "adapter refusal preserves both requests and destinations");
            for (const auto& point : initial.schedules[i].points)
                require(table->sample(1, i + 1, point.seconds).position == point.position,
                        "adapter refusal preserves every old schedule knot");
        }
    }
};
void adapterPublication(bool reverse, bool catalog) {
    EngineReconciliationFixture f(reverse);
    require(f.engine.appendDestination(f.observations[0].agent, {-2, -4, 0}),
            "adapter retains an old destination suffix");
    const auto published = f.navigate(catalog, f.observations);
    require(published.status == PathStatus::success, "adapter retarget publication");
    for (std::size_t i = 0; i < f.observations.size(); ++i) {
        const auto actual = f.engine.status(f.observations[i].agent);
        require(actual.request != f.before[i].request && actual.destination == f.goals[i],
                "adapter publishes each new goal with its new request");
        require(distance(published.schedules[i].points.back().position, f.goals[i])
                    <= MovementControllerSettings{}.waypointTolerance,
                "adapter schedule reaches the configured arrival region");
        f.before[i] = actual;
    }
    const auto replanned =
        catalog
            ? f.engine
                  .replanReservationCatalog(*f.table,
                                            f.observations,
                                            NavigationReservationRouteCatalogSettings{}.routes(1),
                                            f.settings)
                  .catalog.recovery
            : f.engine.replanReservations(*f.table, f.observations, f.settings);
    require(replanned.status == PathStatus::success, "adapter replan retained goals");
    f.initial = f.engine.recoverReservations(*f.table, f.observations, f.settings);
    require(f.initial.status == PathStatus::success, "adapter recovery after retarget and replan");
    f.unchanged();
}
void adapterInvalidDestination(bool reverse, bool catalog) {
    EngineReconciliationFixture f(reverse);
    f.goals[1].x = std::numeric_limits<float>::quiet_NaN();
    const auto retained = f.engine.runtimeStats().retainedPayloadBytes;
    const auto refused = f.navigate(catalog, f.observations);
    require(refused.status == PathStatus::invalidRequest && refused.failedAgent == 1,
            "adapter invalid final destination refuses without publication");
    require(f.engine.runtimeStats().retainedPayloadBytes == retained,
            "adapter releases the staged prefix destination queue");
    f.unchanged();
}
void adapterInvalidMember(bool reverse, bool catalog) {
    EngineReconciliationFixture f(reverse);
    auto invalid = f.observations;
    invalid[1].agent = {};
    const auto refused = f.navigate(catalog, invalid);
    require(refused.status == PathStatus::invalidRequest && refused.failedAgent == 1,
            "adapter attributes the invalid final binding");
    f.unchanged();
}
struct PendingQueryGate {
    std::atomic_bool waiting{false};
    std::binary_semaphore entered{0};
    std::latch released{1};
};
struct ReleasePendingQuery {
    std::shared_ptr<PendingQueryGate> gate;
    explicit ReleasePendingQuery(std::shared_ptr<PendingQueryGate> selectedGate)
        : gate(std::move(selectedGate)) {}
    ReleasePendingQuery(const ReleasePendingQuery&) = delete;
    ReleasePendingQuery& operator=(const ReleasePendingQuery&) = delete;
    ReleasePendingQuery(ReleasePendingQuery&&) = delete;
    ReleasePendingQuery& operator=(ReleasePendingQuery&&) = delete;
    ~ReleasePendingQuery() {
        gate->released.count_down();
    }
};
void adapterPendingRequest(bool reverse, bool catalog) {
    EngineReconciliationFixture f(reverse);
    const auto gate = std::make_shared<PendingQueryGate>();
    const ReleasePendingQuery release{gate};
    // Pause outside operationMutex while the public async worker queries its provider.
    // The guard releases it on every assertion exit; callback ownership keeps the gate alive.
    f.provider->onQuery = [gate] {
        if (!gate->waiting.exchange(true))
            gate->entered.release();
        gate->released.wait();
    };
    const auto request = f.engine.navigateAsync(
        f.observations[1].agent, f.observations[1].observed.position, f.goals[1]);
    require(request.valid() && !request.ready(), "adapter pending async request");
    require(gate->entered.try_acquire_for(std::chrono::seconds(5)), "adapter worker enters query");
    f.before[1] = f.engine.status(f.observations[1].agent);
    const auto refused = f.navigate(catalog, f.observations);
    require(refused.status == PathStatus::invalidRequest && refused.failedAgent == 1
                && !request.ready(),
            "adapter does not replace or run pending async work");
    f.unchanged();
    require(request.cancel(), "adapter cancels its fixture job");
}
void engineReconciliation(bool reverse, bool catalog) {
    adapterPublication(reverse, catalog);
    adapterInvalidDestination(reverse, catalog);
    adapterInvalidMember(reverse, catalog);
    adapterPendingRequest(reverse, catalog);
    std::cout << "engine reconciliation reverse=" << reverse << " catalog=" << catalog
              << " cases=4\n";
}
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
        for (std::size_t i = 0; i < group.size(); ++i) {
            const auto route = engine.route(group[i].agent);
            require(bool(route), "replanned route remains available during point validation");
            for (const auto& point : route->path.points)
                *evidence << reverse << ",route," << i << ",0," << point.position.x << ','
                          << point.position.y << ',' << point.position.z << '\n';
        }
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
        callbackOwnership(false);
        callbackOwnership(true);
        for (const bool reverse : {false, true})
            for (const bool catalog : {false, true})
                engineReconciliation(reverse, catalog);
        editedVolume(false, output ? &output : nullptr);
        editedVolume(true, output ? &output : nullptr);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
