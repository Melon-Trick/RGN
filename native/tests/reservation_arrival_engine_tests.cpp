#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace rgn;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void execute(bool reverse, std::size_t count = 4) {
    NavigationEngine engine;
    const TriangleSoup floor(std::vector<Triangle>{{{-16, -16, 0}, {16, 16, 0}, {-16, 16, 0}},
                                                   {{-16, -16, 0}, {16, -16, 0}, {16, 16, 0}}});
    require(bool(engine.buildGround(floor, {{-16, -16, -1}, {16, 16, 4}})), "native Ground region");
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(8).points(65536).delayStep(.125).delaySteps(128));
    require(table->advance(1, 0) == ReservationStatus::success, "native group clock");
    std::array<NavigationEngineAgentHandle, 4> handles;
    std::array<MovementState, 4> states;
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 4> observations;
    std::array<Vec3, 4> goals;
    for (std::size_t i = 0; i < count; ++i) {
        const auto body =
            NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.3F, {0, 0, .3F});
        auto handle = engine.agent([&](auto& actor) {
            actor.radius(.3F)
                .height(.6F)
                .speed(2)
                .movement(MovementControllerSettings{}.arrivalRadius(3))
                .reservations(body);
        });
        require(bool(handle), "native Ground participant");
        handles[i] = *handle;
        states[i].position = {-8, (static_cast<float>(i) - 1.5F) * 2, 0};
        observations[i] = {*handle, states[i]};
        goals[i] = {8, 0, 0};
    }
    if (reverse) {
        std::ranges::reverse(observations);
        std::ranges::reverse(goals);
    }
    const auto result = engine.navigateReservationCatalog(
        *table,
        std::span{observations}.first(count),
        std::span{goals}.first(count),
        NavigationReservationRouteCatalogSettings{}.strategy(
            NavigationReservationRouteAlgorithm::arrivalSubregions),
        NavigationReservationRecoverySettings{}
            .cbs(NavigationReservationCbsSettings{}.expansions(8000000))
            .step(.03125F)
            .steps(8192)
            .points(65536)
            .delay()
            .margin(.05F));
    require(result.catalog.recovery.status == PathStatus::success,
            "native Ground subsets publish atomically");
    require(result.fineQueries == (count == 1 ? 2U : 16U) && result.preparedRoutes > count,
            "shared native strategy actually prepares subsets");
    std::array<bool, 4> arrived{};
    constexpr float dt = .03125F;
    for (std::size_t frame = 0; frame < 8192; ++frame) {
        const double time = static_cast<double>(frame) * static_cast<double>(dt);
        require(table->advance(1, time) == ReservationStatus::success, "native playback clock");
        for (std::size_t i = 0; i < count; ++i) {
            if (arrived[i])
                continue;
            const auto before = states[i].position;
            const auto command = engine.update(handles[i], states[i], dt);
            require(command.movement.valid && command.destination == Vec3{8, 0, 0},
                    "subset execution preserves the caller's original requested destination");
            states[i].position += command.movement.desiredVelocity * dt;
            states[i].velocity = command.movement.desiredVelocity;
            states[i].acceleration = command.movement.desiredAcceleration;
            states[i].forward = command.movement.desiredForward;
            states[i].up = command.movement.desiredUp;
            require(table->checkStep(
                             1,
                             i + 1,
                             .3F,
                             {before + Vec3{0, 0, .3F}, time},
                             {states[i].position + Vec3{0, 0, .3F}, time + static_cast<double>(dt)})
                            .status
                        == ReservationStatus::success,
                    "every actual chord respects the published swept reservation");
            arrived[i] = command.state == NavigationEngineAgentState::succeeded;
        }
        if (std::ranges::all_of(std::span{arrived}.first(count), [](bool value) { return value; }))
            break;
    }
    require(std::ranges::all_of(std::span{arrived}.first(count), [](bool value) { return value; }),
            "all native subset controllers arrive");
    for (std::size_t i = 0; i < count; ++i) {
        require(distance(states[i].position, {8, 0, 0}) <= 3,
                "actual stop lies in original requested region");
        for (std::size_t j = 0; j < i; ++j)
            require(distance(states[i].position, states[j].position) >= .7F,
                    "parked bodies retain tracking separation");
    }
    std::cout << "Ground subset reverse=" << reverse << " queries=" << result.fineQueries << '\n';
}
} // namespace
int main() {
    try {
        execute(false, 1);
        execute(false);
        execute(true);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
