#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
void occupiedTarget(bool reverse) {
    NavigationEngine engine;
    auto built = Volume::empty({{-12, -12, -6}, {12, 12, 6}}, {.5F, 0});
    require(built && engine.addVolume(built.volume), "ranked formation volume");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "ranked clock");
    const float sign = reverse ? -1.F : 1.F;
    const std::array blocked{NavigationTimedPoint{{}, 0}, NavigationTimedPoint{{}, 100}};
    require(table->reserve(1, 99, .5F, blocked).status == ReservationStatus::success,
            "occupied cheaper target");
    auto agent = engine.agent([&](auto& a) {
        a.flight().radius(.2F).height(.4F).speed(2).reservations(
            NavigationReservationExecution{}.source(table).owner(1, 1).body(.3F));
    });
    require(agent.has_value(), "ranked formation agent");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 1> group;
    group[0].agent = *agent;
    group[0].observed.position = {-4 * sign, 0, 0};
    const std::array slots{NavigationFormationSlot{11, {}, .5F},
                           NavigationFormationSlot{22, {-4 * sign, 6, 0}, .5F}};
    auto config =
        NavigationFormationSettings{}.layout(NavigationFormationShape::custom).assignments(1);
    const auto recovery = NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192);
    const auto before = engine.status(*agent).request;
    const auto refused = engine.navigateFormation(*table, group, {}, config, recovery, slots);
    require(refused.placement.status == PathStatus::success
                && refused.placement.assignments[0].slot == 11
                && refused.admission.conflict.status == ReservationStatus::conflict
                && engine.status(*agent).request == before,
            "one matching preserves the historical conflict and live request");
    config.assignments(8);
    const auto result = engine.navigateFormation(*table, group, {}, config, recovery, slots);
    require(result.placement.status == PathStatus::success
                && result.placement.assignments[0].slot == 22
                && result.admission.status == PathStatus::success
                && table->sample(1, 99, 50).position == Vec3{},
            "ranked fallback admits the free target and preserves external occupancy");
    std::size_t step{};
    for (; step < 2048 && engine.status(*agent).state != NavigationEngineAgentState::succeeded;
         ++step) {
        require(table->advance(1, static_cast<double>(step) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "ranked replay clock");
        const auto output = engine.update(*agent, group[0].observed, dt);
        require(output.movement.valid, "ranked replay movement");
        auto& state = group[0].observed;
        state.position += output.movement.desiredVelocity * dt;
        state.velocity = output.movement.desiredVelocity;
        state.acceleration = output.movement.desiredAcceleration;
        state.forward = output.movement.desiredForward;
        state.up = output.movement.desiredUp;
        require(state.position.length() > .7F, "ranked body avoids the occupied target");
    }
    require(step < 2048 && distance(group[0].observed.position, slots[1].position) < .3F,
            "ranked alternative physically arrives");
}
void narrowPassage(bool reverse, std::ostream* csv) {
    NavigationEngine engine;
    auto built = Volume::empty({{-12, -12, -6}, {12, 12, 6}}, {.25F, 0});
    require(static_cast<bool>(built), "volume");
    auto wall = built.volume->volumeBounds();
    wall.min.x = -.5F;
    wall.max.x = .5F;
    require(built.volume->setOccupied(wall, true) > 0, "separating wall");
    auto slit = wall;
    slit.min.y = -1;
    slit.max.y = 1;
    require(built.volume->setOccupied(slit, false) > 0, "narrow flight passage");
    require(static_cast<bool>(engine.addVolume(built.volume)), "world provider");
    if (csv) {
        for (const auto& [kind, box] :
             std::array{std::pair{"wall", wall}, std::pair{"gap", slit}}) {
            const auto low = built.volume->voxelBounds(*built.volume->worldToVoxel(box.min)).min;
            const auto cap = built.volume->volumeBounds().max - Vec3{.125F, .125F, .125F};
            const Vec3 upper{
                std::min(box.max.x, cap.x), std::min(box.max.y, cap.y), std::min(box.max.z, cap.z)};
            const auto high = built.volume->voxelBounds(*built.volume->worldToVoxel(upper)).max;
            *csv << reverse << ',' << kind << ",0,0," << low.x << ',' << low.y << ',' << low.z
                 << ",0\n";
            *csv << reverse << ',' << kind << ",1,0," << high.x << ',' << high.y << ',' << high.z
                 << ",0\n";
        }
    }
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> group;
    MovementControllerSettings movement;
    movement.waypointTolerance = .1F;
    const auto point = [reverse](float x, float y) { return Vec3{reverse ? -x : x, y, 0}; };
    NavigationFormation geometric(
        NavigationFormationSettings{}.layout(NavigationFormationShape::custom));
    for (std::size_t i = 0; i < group.size(); ++i) {
        const float radius = i == 0 ? 1.2F : .2F;
        auto agent = engine.agent([&](auto& a) {
            a.flight()
                .radius(radius)
                .height(radius * 2)
                .speed(2)
                .movement(movement)
                .reservations(NavigationReservationExecution{}.source(table).owner(1, i + 1).body(
                    radius + .1F));
        });
        require(agent.has_value(), "agent");
        group[i].agent = *agent;
        group[i].observed.position = i == 0 ? point(-5, 0) : point(-7, 4);
        require(geometric.add({i + 1, group[i].observed.position, radius, 2, 0}),
                "geometric agent");
    }
    const std::array slots{NavigationFormationSlot{11, point(5, 0), 1.5F},
                           NavigationFormationSlot{22, point(-9, 4), 1.5F}};
    require(geometric.slots(slots) && geometric.execute(), "geometric matching");
    require(geometric.result()->status == PathStatus::success
                && geometric.result()->assignments[0].slot == 11,
            "geometric matching chooses an inaccessible target for the large body");
    const auto config = NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const auto recovery =
        NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(8192).delay().orders(2);
    const auto result = engine.navigateFormation(*table, group, {}, config, recovery, slots);
    std::cout << "formation_navigation reverse=" << reverse
              << " placement=" << static_cast<int>(result.placement.status)
              << " admission=" << static_cast<int>(result.admission.status)
              << " evaluations=" << result.placement.evaluations << '\n';
    require(result.placement.status == PathStatus::success, "reachable matching");
    require(result.placement.assignments[0].slot == 22
                && result.placement.assignments[1].slot == 11,
            "fine assignment must respect each agent's body clearance");
    require(result.admission.status == PathStatus::success, "physical schedule admission");
    const auto oldRequest = engine.status(group[0].agent).request;
    const auto oldSample = table->sample(1, 1, 2);
    auto limited = config;
    limited.evaluations(1);
    const auto refused = engine.navigateFormation(*table, group, {}, limited, recovery, slots);
    require(refused.admission.status == PathStatus::budgetExceeded
                && engine.status(group[0].agent).request == oldRequest
                && table->sample(1, 1, 2).position == oldSample.position,
            "failed assignment preserves live group");
    std::size_t step{};
    for (; step < 2048; ++step) {
        require(table->advance(1, static_cast<double>(step) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "tick");
        bool complete = true;
        for (std::size_t i = 0; i < group.size(); ++i) {
            auto& observation = group[i];
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto output = engine.update(observation.agent, observation.observed, dt);
            require(output.movement.valid, "actual reserved movement");
            observation.observed.position += output.movement.desiredVelocity * dt;
            observation.observed.velocity = output.movement.desiredVelocity;
            observation.observed.acceleration = output.movement.desiredAcceleration;
            observation.observed.forward = output.movement.desiredForward;
            observation.observed.up = output.movement.desiredUp;
            if (csv)
                *csv << reverse << ",trace," << i << ','
                     << static_cast<double>(step + 1) * static_cast<double>(dt) << ','
                     << observation.observed.position.x << ',' << observation.observed.position.y
                     << ',' << observation.observed.position.z << ',' << (i == 0 ? 1.2F : .2F)
                     << '\n';
        }
        require(distance(group[0].observed.position, group[1].observed.position) > 1.4F,
                "physical bodies separated");
        if (complete)
            break;
    }
    require(step < 2048, "complete physical arrival");
    for (std::size_t i = 0; i < group.size(); ++i)
        require(distance(group[i].observed.position, result.placement.assignments[i].position)
                    <= movement.waypointTolerance,
                "actual assigned target");
    std::cout << "formation_arrivals=2 steps=" << step << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--alternatives") {
            occupiedTarget(false);
            occupiedTarget(true);
            return 0;
        }
        std::ofstream csv;
        if (argc > 1) {
            csv.open(argv[1]);
            csv << "reverse,kind,agent,seconds,x,y,z,radius\n";
        }
        for (const bool reverse : {false, true}) {
            narrowPassage(reverse, csv ? &csv : nullptr);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
