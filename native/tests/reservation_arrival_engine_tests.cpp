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
#include <vector>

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
