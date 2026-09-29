#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* reason) {
    if (!value)
        throw std::runtime_error(reason);
}
void replay(bool reverse) {
    NavigationEngine engine;
    require(static_cast<bool>(engine.buildVolume(TriangleSoup{}, {{-12, -12, -4}, {12, 12, 4}})),
            "world");
    auto table =
        std::make_shared<NavigationReservations>(NavigationReservationSettings{}.points(250000));
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observed;
    for (std::size_t i = 0; i < observed.size(); ++i) {
        auto agent = engine.agent([](auto& a) { a.flight().radius(.2F).height(.4F).speed(2); });
        require(agent.has_value(), "agent");
        observed[i].agent = *agent;
        observed[i].observed.position = {reverse ? 4.F : -4.F, i ? 1.2F : -1.2F, 0};
        const Vec3 goal{reverse ? -4.F : 4.F, i ? 1.2F : -1.2F, 0};
        require(engine.navigate(*agent, observed[i].observed.position, goal).pathStatus
                    == PathStatus::success,
                "route");
        require(engine.setReservationExecution(
                    *agent,
                    NavigationReservationExecution{}.source(table).owner(1, i + 1).body(
                        .25F, {0, 0, .2F})),
                "binding");
    }
    std::array<NavigationTransform, 3> guide;
    guide[0].translation = {reverse ? 4.F : -4.F, 0, 0};
    guide[1].translation = {0, 2, 0};
    guide[2].translation = {reverse ? -4.F : 4.F, 0, 0};
    auto config =
        NavigationMovingFormationSettings{}
            .behavior(NavigationMovingFormationMode::rigid)
            .layout(NavigationFormationSettings{}
                        .layout(NavigationFormationShape::line)
                        .separation(2.4F))
            .timing(NavigationMotionScheduleSettings{}.step(1.F / 30.F).steps(40000).hold(2))
            .probe(3, .01F);
    auto formation = engine.prepareMovingFormation(*table, observed, guide, config);
    require(formation.timeline().status == PathStatus::success,
            "Engine shared formation admission");
    const auto& timeline = formation.timeline();
    require(timeline.tracks[0].reservationOffset == Vec3{0, 0, .2F}, "body offset retained");
    bool complete = false, checkedRefusal = false;
    for (std::size_t tick = 0; tick < timeline.steps + 4 && !complete; ++tick) {
        const auto point = formation.point();
        require(table->advance(1, timeline.tracks[0].points[point].seconds)
                    == ReservationStatus::success,
                "advance");
        require(!engine.update(observed[0].agent, observed[0].observed, config.schedule.timeStep)
                     .movement.valid,
                "individual update gated");
        if (point > 5 && !checkedRefusal) {
            auto displaced = observed;
            displaced[1].observed.position.y += .05F;
            auto refused = engine.updateMovingFormation(formation, displaced);
            require(refused.status != PathStatus::success && refused.next.empty()
                        && formation.point() == point,
                    "whole group refusal preserves cursor");
            checkedRefusal = true;
        }
        QueryControl stepControl;
        stepControl.memoryBudget = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
        const auto step = engine.updateMovingFormation(formation, observed, stepControl);
        require(stepControl.memoryBudget->used() > 0,
                "explicit step ledger owns returned states instead of Engine ledger");
        require(step.status == PathStatus::success && step.next.size() == observed.size(),
                "Engine group step");
        for (std::size_t member = 0; member < observed.size(); ++member) {
            const auto& track = timeline.tracks[member];
            require(step.next[member].position == track.points[step.nextPoint].position,
                    "forecast/live exact position");
            const auto reserved =
                table->sample(1, member + 1, track.points[step.nextPoint].seconds);
            require(reserved.status == ReservationStatus::success
                        && reserved.position
                               == step.next[member].position + track.reservationOffset,
                    "offset occupancy exact");
            observed[member].observed = step.next[member];
        }
        complete = step.completed;
    }
    require(complete && checkedRefusal, "common arrival");
    for (const auto& actor : observed)
        require(engine.status(actor.agent).state == NavigationEngineAgentState::succeeded,
                "Engine common lifecycle arrival");
    require(engine.cancel(observed[0].agent), "cancel member");
    require(engine.updateMovingFormation(formation, observed).status != PathStatus::success,
            "cancel invalidates complete group");
}
} // namespace
int main() {
    try {
        replay(false);
        replay(true);
        std::cout << "Engine moving formation replay passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
