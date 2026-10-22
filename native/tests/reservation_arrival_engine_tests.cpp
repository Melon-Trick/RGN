#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_reservation_cbs_budget.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "composition_journey_contract.h"
#include "reserved_capsule_cases.h"

using namespace rgn;
namespace {
struct FileCloser {
    void operator()(FILE* source) const noexcept {
        std::fclose(source);
    }
};
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
Vec3 transform(Vec3 point, const ReservedCapsuleCase* fixture) {
    return fixture && fixture->quarter_turn ? Vec3{-point.y + 2, point.x - 3, point.z} : point;
}
struct NativePlayback {
    std::span<const NavigationEngineAgentHandle> handles;
    std::span<MovementState> states;
    Vec3 goal, offset;
    float height;
    std::size_t maximumFrames;
};
struct PlaybackMetrics {
    std::uint64_t trace;
    std::size_t frames;
    double minimumGap;
};
PlaybackMetrics
playGroup(NavigationEngine& engine, NavigationReservations& table, NativePlayback playback) {
    const auto [handles, states, goal, offset, height, maximumFrames] = playback;
    const auto count = states.size();
    std::array<bool, 4> arrived{};
    auto trace = UINT64_C(14695981039346656037);
    std::size_t frames{};
    double minimumGap = std::numeric_limits<double>::infinity();
    constexpr float dt = .03125F;
    for (std::size_t frame = 0; frame < maximumFrames; ++frame) {
        std::array<MovementState, 4> previous;
        std::ranges::copy(states, previous.begin());
        const double time = static_cast<double>(frame) * static_cast<double>(dt);
        require(table.advance(1, time) == ReservationStatus::success, "native playback clock");
        for (std::size_t i = 0; i < count; ++i) {
            if (arrived[i])
                continue;
            const auto before = states[i].position;
            const auto command = engine.update(handles[i], states[i], dt);
            require(command.movement.valid && command.destination == goal,
                    "subset execution preserves the caller's original requested destination");
            states[i].position += command.movement.desiredVelocity * dt;
            states[i].velocity = command.movement.desiredVelocity;
            states[i].acceleration = command.movement.desiredAcceleration;
            states[i].forward = command.movement.desiredForward;
            states[i].up = command.movement.desiredUp;
            require(states[i].up == Vec3{0, 0, 1},
                    "fixed capsule centre follows upright Ground motion");
            require(table.checkStep(1,
                                    i + 1,
                                    height * .5F,
                                    {before + offset, time},
                                    {states[i].position + offset, time + static_cast<double>(dt)})
                            .status
                        == ReservationStatus::success,
                    "every actual chord respects the published swept reservation");
            arrived[i] = command.state == NavigationEngineAgentState::succeeded;
        }
        for (std::size_t i = 0; i < count; ++i) {
            const std::array point{
                states[i].position.x, states[i].position.y, states[i].position.z};
            trace = capsule_trace_hash(trace, point.data());
            for (std::size_t j = 0; j < i; ++j) {
                const auto p = [](Vec3 value) { return std::array{value.x, value.y, value.z}; };
                const auto measured = capsule_swept_gap(p(previous[i].position).data(),
                                                        p(states[i].position).data(),
                                                        p(previous[j].position).data(),
                                                        p(states[j].position).data(),
                                                        height);
                minimumGap = std::min(minimumGap, measured);
                require(measured >= -1e-6,
                        "independent enclosing spheres remain disjoint throughout every tick");
            }
        }
        ++frames;
        if (std::ranges::all_of(std::span{arrived}.first(count), [](bool value) { return value; }))
            break;
    }
    require(std::ranges::all_of(std::span{arrived}.first(count), [](bool value) { return value; }),
            "all native subset controllers arrive");
    for (std::size_t i = 0; i < count; ++i) {
        require(distance(states[i].position, goal) <= 3,
                "actual stop lies in original requested region");
        require(states[i].velocity == Vec3{} && states[i].acceleration == Vec3{},
                "native capsule arrival is at rest");
        for (std::size_t j = 0; j < i; ++j)
            require(distance(states[i].position, states[j].position) >= height + .1F - 1e-6F,
                    "parked bodies retain tracking separation");
    }
    return {trace, frames, minimumGap};
}
// A complete two-member Ground journey using existing public owners. Each replan is an
// explicit caller-authorized operation; these tests do NOT establish a shared cumulative
// work grant across the two calls or an atomic transaction with an external physics engine.
enum class GroundChange {
    none,
    detour,
    disconnected,
    cancelled,
    points
};
TriangleSoup crossedGroundFloor(GroundChange change, float sign) {
    std::vector<Triangle> triangles;
    const auto rectangle = [&](float x0, float y0, float x1, float y1) {
        triangles.push_back({{x0, y0, 0}, {x1, y1, 0}, {x0, y1, 0}});
        triangles.push_back({{x0, y0, 0}, {x1, y0, 0}, {x1, y1, 0}});
    };
    if (change == GroundChange::none)
        rectangle(-16, -16, 16, 16);
    else {
        const float x0 = sign > 0 ? 2.F : -3.F, x1 = x0 + 1.F;
        rectangle(-16, -16, x0, 16);
        rectangle(x1, -16, 16, 16);
        if (change != GroundChange::disconnected) {
            rectangle(x0, -16, x1, -2);
            rectangle(x0, 2, x1, 16);
        }
    }
    return TriangleSoup(std::move(triangles));
}
double crossedGroundGap(Vec3 a, Vec3 a1, Vec3 b, Vec3 b1) {
    const auto point = [](Vec3 value) { return std::array{value.x, value.y, value.z}; };
    return capsule_swept_gap(
        point(a).data(), point(a1).data(), point(b).data(), point(b1).data(), .4F);
}
void crossedGroundJourney(bool reverse, GroundChange change) {
    NavigationEngine engine;
    const float sign = reverse ? -1.F : 1.F;
    const Aabb bounds{{-16, -16, -1}, {16, 16, 4}};
    const auto region = engine.buildGround(
        crossedGroundFloor(GroundChange::none, sign), bounds, GroundBuildSettings{});
    require(bool(region), "ground build");
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(2).points(65536).delayStep(.125).delaySteps(128));
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    std::array<NavigationEngineAgentHandle, 2> handles;
    std::array<MovementState, 2> states;
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observations;
    std::array<Vec3, 2> goals{Vec3{6 * sign, 0, 0}, Vec3{0, 6 * sign, 0}};
    for (std::size_t i = 0; i < 2; ++i) {
        const auto binding =
            NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.2F, {0, 0, .2F});
        const auto actor = engine.agent([&](auto& setup) {
            setup.radius(.2F)
                .height(.4F)
                .speed(2)
                .acceleration(4)
                .deceleration(4)
                .jerk(20)
                .reservations(binding);
        });
        require(bool(actor), "actor");
        handles[i] = *actor;
        states[i].position = i == 0 ? Vec3{-6 * sign, 0, 0} : Vec3{0, -6 * sign, 0};
        observations[i] = {handles[i], states[i]};
    }
    auto recovery = NavigationReservationRecoverySettings{}
                        .cbs(NavigationReservationCbsSettings{}
                                 .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
                                 .factor(1.25)
                                 .expansions(1000000))
                        .step(.03125F)
                        .steps(4096)
                        .points(65536)
                        .delay()
                        .margin(.05F);
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    recovery.cbsSettings.execution.cancellationFlag = cancellation;
    const auto catalog = NavigationReservationRouteCatalogSettings{}.routes(1);
    auto admitted =
        engine.navigateReservationCatalog(*table, observations, goals, catalog, recovery);
    std::cout << "initial reverse=" << reverse << " change=" << static_cast<int>(change)
              << " status=" << int(admitted.catalog.recovery.status)
              << " routes=" << admitted.preparedRoutes << " points=" << table->info().points << '\n'
              << std::flush;
    require(admitted.catalog.recovery.status == PathStatus::success, "initial admission");
    std::array<bool, 2> arrived{};
    std::size_t frames{};
    double gap = std::numeric_limits<double>::infinity();
    bool changed{};
    for (std::size_t frame = 0; frame < 4096; ++frame) {
        const double time = double(frame) * double(recovery.timeStep);
        require(table->advance(1, time) == ReservationStatus::success, "advance");
        if (change != GroundChange::none && frame == 8) {
            const auto old = table->info();
            std::array ids{engine.status(handles[0]).request, engine.status(handles[1]).request};
            require(bool(engine.replaceGround(region.region,
                                              crossedGroundFloor(change, sign),
                                              bounds,
                                              GroundBuildSettings{})),
                    "replace Ground");
            for (std::size_t i = 0; i < 2; ++i)
                observations[i].observed = states[i];
            const auto before = states;
            std::array<std::vector<NavigationReservationSample>, 2> samples;
            for (std::size_t i = 0; i < 2; ++i)
                for (const auto& point : admitted.catalog.recovery.schedules[i].points)
                    samples[i].push_back(table->sample(1, i + 1, point.seconds));
            auto attempt = recovery;
            if (change == GroundChange::cancelled)
                cancellation->store(true);
            if (change == GroundChange::points)
                attempt.points(3);
            auto replanned =
                engine.replanReservationCatalog(*table, observations, catalog, attempt);
            const auto expected = change == GroundChange::detour         ? PathStatus::success
                                  : change == GroundChange::disconnected ? PathStatus::noPath
                                  : change == GroundChange::cancelled    ? PathStatus::cancelled
                                                                      : PathStatus::budgetExceeded;
            require(replanned.catalog.recovery.status == expected, "typed perturbation result");
            if (change == GroundChange::cancelled)
                require(replanned.fineQueries == 0, "interruption before route preparation");
            std::cout << "perturb reverse=" << reverse << " change=" << static_cast<int>(change)
                      << " status=" << int(replanned.catalog.recovery.status)
                      << " routes=" << replanned.preparedRoutes
                      << " moving=" << (states[0].velocity.length() > 0) << ","
                      << (states[1].velocity.length() > 0) << '\n'
                      << std::flush;
            for (std::size_t i = 0; i < 2; ++i)
                require(states[i].position == before[i].position
                            && states[i].velocity == before[i].velocity
                            && states[i].acceleration == before[i].acceleration
                            && states[i].forward == before[i].forward
                            && states[i].up == before[i].up
                            && engine.status(handles[i]).request == ids[i],
                        "replan preserves observations and intent identities");
            if (replanned.catalog.recovery.status != PathStatus::success) {
                require(table->info().points == old.points && table->info().agents == old.agents
                            && table->info().revision == old.revision
                            && table->info().seconds == old.seconds,
                        "refusal preserves whole table metadata");
                for (std::size_t i = 0; i < 2; ++i) {
                    std::size_t index{};
                    for (const auto& point : admitted.catalog.recovery.schedules[i].points) {
                        const auto actual = table->sample(1, i + 1, point.seconds);
                        const auto& sample = samples[i][index++];
                        require(actual.status == sample.status && actual.position == sample.position
                                    && actual.velocity == sample.velocity
                                    && actual.nextSeconds == sample.nextSeconds
                                    && actual.radius == sample.radius,
                                "refusal preserves every old schedule knot sample");
                    }
                }
                std::cout << "result reverse=" << reverse << " change=" << static_cast<int>(change)
                          << " refused=" << int(replanned.catalog.recovery.status)
                          << " frames=" << frame << '\n'
                          << std::flush;
                return;
            }
            changed = true;
        }
        const auto previous = states;
        for (std::size_t i = 0; i < 2; ++i) {
            if (arrived[i])
                continue;
            const auto command = engine.update(handles[i], states[i], recovery.timeStep);
            if (!command.movement.valid)
                std::cout << "invalid frame=" << frame << " member=" << i
                          << " state=" << int(command.state) << '\n'
                          << std::flush;
            require(command.movement.valid && command.destination == goals[i],
                    "admitted command preserves the original goal");
            states[i].position += command.movement.desiredVelocity * recovery.timeStep;
            states[i].velocity = command.movement.desiredVelocity;
            states[i].acceleration = command.movement.desiredAcceleration;
            states[i].forward = command.movement.desiredForward;
            states[i].up = command.movement.desiredUp;
            require(table->checkStep(1,
                                     i + 1,
                                     .2F,
                                     {previous[i].position + Vec3{0, 0, .2F}, time},
                                     {states[i].position + Vec3{0, 0, .2F},
                                      time + double(recovery.timeStep)})
                            .status
                        == ReservationStatus::success,
                    "physical movement in reserved tube");
            arrived[i] = command.state == NavigationEngineAgentState::succeeded;
        }
        gap = std::min(gap,
                       crossedGroundGap(previous[0].position,
                                        states[0].position,
                                        previous[1].position,
                                        states[1].position));
        require(gap >= -1e-6, "independent continuous separation");
        ++frames;
        if (arrived[0] && arrived[1])
            break;
    }
    require(arrived[0] && arrived[1], "both agents arrive");
    for (const auto& state : states)
        require(state.velocity == Vec3{} && state.acceleration == Vec3{}, "arrivals are at rest");
    std::cout << "result reverse=" << reverse << " change=" << static_cast<int>(change)
              << " arrived=2 frames=" << frames << " gap=" << gap << " changed=" << changed << '\n'
              << std::flush;
}

void execute(bool reverse, std::size_t count = 4, const ReservedCapsuleCase* fixture = nullptr) {
    NavigationEngine engine;
    const TriangleSoup floor(std::vector<Triangle>{{{-16, -16, 0}, {16, 16, 0}, {-16, 16, 0}},
                                                   {{-16, -16, 0}, {16, -16, 0}, {16, 16, 0}}});
    const Aabb bounds{{-16, -16, -1}, {16, 16, 4}};
    const auto region = fixture ? engine.buildGround(floor, bounds, GroundBuildSettings{})
                                : engine.buildGround(floor, bounds);
    require(bool(region), "native Ground region");
    const float height = fixture ? fixture->height : .6F;
    const float bodyRadius = height * .5F;
    const Vec3 offset{0, 0, bodyRadius};
    const Vec3 goal = transform({8, 0, 0}, fixture);
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}
            .agents(8)
            .points(65536)
            .delayStep(fixture ? .05 : .125)
            .delaySteps(fixture ? static_cast<std::size_t>(fixture->delay_steps) : 128U));
    require(table->advance(1, 0) == ReservationStatus::success, "native group clock");
    std::array<NavigationEngineAgentHandle, 4> handles;
    std::array<MovementState, 4> states;
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 4> observations;
    std::array<Vec3, 4> goals;
    for (std::size_t i = 0; i < count; ++i) {
        const auto body =
            NavigationReservationExecution{}.source(table).owner(1, i + 1).body(bodyRadius, offset);
        auto handle = engine.agent([&](auto& actor) {
            actor.radius(.3F)
                .height(height)
                .speed(2)
                .movement(MovementControllerSettings{}.arrivalRadius(3))
                .reservations(body);
            if (fixture)
                actor.speed(fixture->speed)
                    .acceleration(fixture->acceleration)
                    .deceleration(fixture->deceleration)
                    .jerk(fixture->jerk);
        });
        require(bool(handle), "native Ground participant");
        handles[i] = *handle;
        states[i].position = transform({-8, (static_cast<float>(i) - 1.5F) * 2, 0}, fixture);
        observations[i] = {*handle, states[i]};
        goals[i] = goal;
    }
    if (reverse) {
        std::ranges::reverse(observations);
        std::ranges::reverse(goals);
    }
    auto cbs = NavigationReservationCbsSettings{}.expansions(8000000);
    if (fixture)
        cbs.search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
            .factor(1.25)
            .budget(NavigationReservationCbsBudgetMode::timeAndMemory)
            .seconds(1)
            .nodes(0)
            .expansions(0)
            .bytes(std::size_t{64} * 1024U * 1024U);
    const auto result = engine.navigateReservationCatalog(
        *table,
        std::span{observations}.first(count),
        std::span{goals}.first(count),
        NavigationReservationRouteCatalogSettings{}.strategy(
            NavigationReservationRouteAlgorithm::arrivalSubregions),
        NavigationReservationRecoverySettings{}
            .cbs(cbs)
            .step(.03125F)
            .steps(8192)
            .points(65536)
            .delay()
            .margin(.05F));
    require(result.catalog.recovery.status == PathStatus::success,
            "native Ground subsets publish atomically");
    require(result.fineQueries == (count == 1 ? 2U : 16U) && result.preparedRoutes > count,
            "shared native strategy actually prepares subsets");
    const auto playback = playGroup(engine,
                                    *table,
                                    {std::span{handles}.first(count),
                                     std::span{states}.first(count),
                                     goal,
                                     offset,
                                     height,
                                     fixture ? 1920U : 8192U});
    std::cout << "Ground subset reverse=" << reverse << " queries=" << result.fineQueries << '\n';
    if (fixture)
        std::cout << "capsule-case " << fixture->id << " native arrived=" << count
                  << " trace=" << playback.trace << " frames=" << playback.frames
                  << " gap=" << std::setprecision(17) << playback.minimumGap << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(capsule_oracle_contract(.25F) && capsule_oracle_contract(1)
                    && capsule_oracle_contract(4),
                "independent swept-sphere oracle negative and boundary cases at three scales");
        if (argc == 1)
            composition_journey_test::journeys();
        for (auto change : {GroundChange::none,
                            GroundChange::detour,
                            GroundChange::disconnected,
                            GroundChange::cancelled,
                            GroundChange::points})
            for (bool reverse : {false, true})
                crossedGroundJourney(reverse, change);
        execute(false, 1);
        execute(false);
        execute(true);
        if (argc == 2) {
            std::unique_ptr<FILE, FileCloser> source(fopen(argv[1], "r"));
            require(bool(source), "shared capsule fixture opens");
            ReservedCapsuleCase fixture{};
            std::size_t cases{};
            while (read_capsule_case(source.get(), &fixture) == 9) {
                execute(fixture.reverse != 0, 4, &fixture);
                ++cases;
            }
            require(cases == 48 && feof(source.get()), "complete shared capsule corpus consumed");
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
