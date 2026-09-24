#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <chrono>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <string>
#include <vector>

#include "beyond_the_stars/engine/navigation_engine_settings.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
void formationGroup(bool reverse,
                    std::size_t count,
                    bool fineAssignment,
                    std::ostream* evidence,
                    std::size_t workers) {
    NavigationEngineSettings engineSettings;
    engineSettings.workers(workers);
    NavigationEngine engine(engineSettings);
    auto built = Volume::empty({{-24, -24, -12}, {24, 24, 12}}, {1, 0});
    require(static_cast<bool>(built) && static_cast<bool>(engine.addVolume(built.volume)), "world");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> group;
    NavigationFormation placement(NavigationFormationSettings{}
                                      .layout(NavigationFormationShape::custom)
                                      .gridColumns(4)
                                      .separation(5)
                                      .bodyMargin(.1F));
    NavigationTransform frame;
    frame.translation = {reverse ? -12.F : 12.F, 0, 0};
    require(placement.frame(frame), "formation frame");
    std::vector<NavigationFormationSlot> slots;
    MovementControllerSettings movement;
    movement.waypointTolerance = .1F;
    // Explicit planar slots permit a controlled four-by-N group, and leave world-space routing
    // to the real domain. Assignment and physical execution remain separate contracts.
    for (std::size_t i = 0; i < count; ++i) {
        const float y = (static_cast<float>(i % 4) - 1.5F) * 5;
        const auto row = i / 4;
        const auto lastRow = (count - 1) / 4;
        const float z = (static_cast<float>(row) - static_cast<float>(lastRow) * .5F) * 3;
        const float radius = i % 2 == 0 ? .25F : .35F;
        const float speed = i % 3 == 0 ? 2.F : 3.F;
        auto agent = engine.agent([&](auto& a) {
            a.flight()
                .radius(radius)
                .height(radius * 2)
                .speed(speed)
                .movement(movement)
                .reservations(NavigationReservationExecution{}.source(table).owner(1, i + 1).body(
                    radius + .1F));
        });
        require(agent.has_value(), "formation agent");
        MovementState state;
        state.position = {reverse ? 12.F : -12.F, y, z};
        group.push_back({*agent, state});
        require(placement.add(NavigationFormationAgent{}
                                  .identity(i + 1)
                                  .at(state.position)
                                  .bodyRadius(radius)
                                  .speed(speed)),
                "formation membership");
        slots.push_back(NavigationFormationSlot{}
                            .identity(i + 1)
                            .at({reverse ? -12.F : 12.F, y, z})
                            .bodyClearance(1));
    }
    require(placement.slots(slots) && placement.execute(), "formation assignment");
    const auto* assignment = placement.result();
    require(assignment && assignment->status == PathStatus::success, "formation targets");
    std::vector<Vec3> goals(count);
    for (const auto& target : assignment->assignments)
        goals.at(target.agent - 1) = target.position;
    auto settings = NavigationReservationRecoverySettings{}
                        .step(dt)
                        .steps(2048)
                        .agents(count)
                        .points(count * 2048)
                        .delay()
                        .orders(2);
    const auto start = std::chrono::steady_clock::now();
    const auto formation = NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const auto admit = [&] {
        if (!fineAssignment)
            return engine.navigateReservations(*table, group, goals, settings);
        for (std::size_t i = 0; i < count; ++i)
            slots[i].position = goals[i];
        auto formed = engine.navigateFormation(*table, group, frame, formation, settings, slots);
        require(formed.placement.status == PathStatus::success, "fine physical assignment");
        for (std::size_t i = 0; i < count; ++i)
            goals[i] = formed.placement.assignments[i].position;
        return formed.admission;
    };
    const auto initial = admit();
    require(initial.status == PathStatus::success, "idle group must publish targets and schedules");
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    for (const auto& observation : group)
        require(engine.status(observation.agent).request != 0, "new group request identity");
    std::size_t step{};
    bool retargeted = false;
    for (; step < 2048; ++step) {
        require(table->advance(1, static_cast<double>(step) * static_cast<double>(dt))
                    == ReservationStatus::success,
                "tick");
        if (step == 16) {
            // Preserve momentum while changing the whole formation's destination. A superseded
            // queued waypoint must not reappear after arrival or after a later world invalidation.
            for (std::size_t i = 0; i < count; ++i) {
                require(engine.appendDestination(group[i].agent, group[i].observed.position),
                        "queue");
                goals[i].x += reverse ? 2.F : -2.F;
            }
            const auto old = engine.status(group.front().agent).request;
            const auto replaced = admit();
            require(replaced.status == PathStatus::success, "moving group retarget");
            require(engine.status(group.front().agent).request != old,
                    "retarget changes request identity");
            retargeted = true;
        }
        bool complete = true;
        for (std::size_t i = 0; i < count; ++i) {
            auto& member = group[i];
            if (engine.status(member.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto frameOutput = engine.update(member.agent, member.observed, dt);
            require(frameOutput.movement.valid, "physical reserved movement");
            member.observed.position += frameOutput.movement.desiredVelocity * dt;
            member.observed.velocity = frameOutput.movement.desiredVelocity;
            member.observed.acceleration = frameOutput.movement.desiredAcceleration;
            member.observed.forward = frameOutput.movement.desiredForward;
            member.observed.up = frameOutput.movement.desiredUp;
            if (evidence)
                *evidence << fineAssignment << ',' << reverse << ',' << count << ',' << i << ','
                          << static_cast<double>(step + 1) * static_cast<double>(dt) << ','
                          << member.observed.position.x << ',' << member.observed.position.y << ','
                          << member.observed.position.z << '\n';
            for (std::size_t peer = 0; peer < i; ++peer)
                require(distance(member.observed.position, group[peer].observed.position) > 1,
                        "formation bodies separated");
        }
        if (complete)
            break;
    }
    require(retargeted && step < 2048, "complete physical formation arrival");
    for (std::size_t i = 0; i < count; ++i)
        require(distance(group[i].observed.position, goals[i]) <= movement.waypointTolerance
                    && engine.status(group[i].agent).destination == goals[i],
                "new goals persist and old waypoints are gone");
    std::cout << "formation_group fine=" << fineAssignment << " reverse=" << reverse
              << " agents=" << count << " steps=" << step << " admission_ms=" << elapsed << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream out;
        if (argc > 1) {
            out.open(argv[1]);
            out << "fine,reverse,count,agent,seconds,x,y,z\n";
        }
        for (const std::size_t count : {4U, 16U})
            for (const bool reverse : {false, true})
                for (const bool fine : {false, true})
                    formationGroup(reverse,
                                   count,
                                   fine,
                                   out ? &out : nullptr,
                                   argc > 2 ? std::stoul(argv[2])
                                            : NavigationEngineSettings{}.workerCount);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
