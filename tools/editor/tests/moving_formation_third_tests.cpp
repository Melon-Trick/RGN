#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include <bts_editor/reporting/run_report.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>

#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "bts_editor/scene/document.h"
#include "bts_editor/runner.h"
#include "moving_formation_corpus_fixture.h"
using namespace beyond_the_stars;
using namespace bts_editor;
using namespace bts_editor::moving_formation_test;
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/body_audit.h>
namespace {
NavigationMovingFormationAgent capture(const ActorState& actor,
                                       const ActorDefinition& definition,
                                       std::uint64_t id,
                                       float margin) {
    auto plan = std::make_shared<MotionPlan>(*actor.controller.motionPlan());
    const auto* oracle = plan->constraint();
    const auto clearance = plan->clearanceRadius();
    return {id,
            actor.controller.agent(),
            actor.observedMovement(),
            std::shared_ptr<const TrajectoryConstraint>(std::move(plan), oracle),
            clearance,
            reservationBodyRadius(definition.body,
                                  definition.profile.radius,
                                  definition.profile.height,
                                  actor.controller.agent().radius)
                + margin,
            {0, 0, definition.profile.height * .5F}};
}
void third(const std::filesystem::path& input, const std::filesystem::path& output, bool volume) {
    auto world = loadDocument(input);
    world.ground.maximumInspectionCells = 0;
    auto document = twoMemberDocument(world, roomCenter, volume, false, false);
    Runner host;
    require(prepareTwoMembers(document, host, false, false), "host group prepared");
    std::vector<NavigationMovingFormationAgent> group;
    group.reserve(2);
    for (std::size_t i = 0; i < 2; ++i)
        group.push_back(capture(host.actors()[i],
                                document.actors[i],
                                i + 1,
                                document.reservationRecovery.trackingMargin));
    auto crossDoc = twoMemberDocument(world, roomCenter, volume, false, false);
    crossDoc.actors.resize(1);
    auto& definition = crossDoc.actors[0];
    const auto center = host.movingFormationResult.frames[4].frame.translation;
    definition.start = center + Vec3{0, -3, 0};
    definition.goal = center + Vec3{0, 3, 0};
    definition.profile.maximumSpeed = 1.5F;
    Runner crossHost;
    require(crossHost.rebuild(crossDoc) && !crossHost.report().failed(),
            "third real terrain route");
    std::vector<NavigationMovingFormationAgent> crossing{capture(
        crossHost.actors()[0], definition, 99, crossDoc.reservationRecovery.trackingMargin)};
    auto settings = document.formation.motion;
    settings.layout(NavigationFormationSettings{}.layout(NavigationFormationShape::line))
        .timing(NavigationMotionScheduleSettings{}.step(Runner::timeStep).steps(60000).hold(60));
    std::vector<NavigationTransform> guide(3);
    for (std::size_t i = 0; i < 3; ++i) {
        guide[i].translation =
            crossing[0].observed.position + Vec3{0, static_cast<float>(i) * 3, 0};
        guide[i].forward = {0, 1, 0};
    }
    QueryControl execution;
    execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(memoryLimit);
    const auto independent = buildMovingFormation(crossing, guide, settings, execution);
    require(independent.status == PathStatus::success, "third full physical forecast");
    auto timeline = host.movingFormationResult;
    NavigationReservations table(NavigationReservationSettings{}.agents(16).points(250000));
    require(table.advance(1, 0) == ReservationStatus::success
                && reserveMovingFormation(table, 1, independent, execution).status
                       == ReservationStatus::success,
            "third reservation admitted");
    const auto before = table.info();
    const auto conflict = reserveMovingFormation(table, 1, timeline, execution);
    std::cout << (volume ? "volume" : "ground")
              << " initial admission=" << static_cast<int>(conflict.status)
              << " other=" << conflict.otherAgent << '\n';
    require(conflict.status == ReservationStatus::conflict && conflict.otherAgent == 99
                && table.info().agents == before.agents && table.info().points == before.points,
            "crossing third refuses group atomically");
    constexpr std::size_t delayTicks = 240;
    const double delay = delayTicks * static_cast<double>(Runner::timeStep);
    for (auto& track : timeline.tracks) {
        for (auto& point : track.points)
            point.seconds += delay;
        track.points.back().seconds += 60;
    }
    std::vector<std::vector<NavigationTimedPoint>> occupied(2);
    std::vector<NavigationReservationRequest> requests;
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& track = timeline.tracks[i];
        occupied[i].push_back({track.points.front().position + track.reservationOffset, 0});
        for (const auto& point : track.points)
            occupied[i].push_back({point.position + track.reservationOffset, point.seconds});
        requests.push_back({track.agent, track.radius, occupied[i]});
    }
    const auto admitted = table.reserveAll(1, requests);
    std::cout << " delayed admission=" << static_cast<int>(admitted.status) << '\n';
    require(admitted.status == ReservationStatus::success,
            "explicit group departure after crossing admitted");
    saveDocument(document,
                 output / (std::string(volume ? "volume" : "ground") + "-group-scene.json"));
    saveDocument(crossDoc,
                 output / (std::string(volume ? "volume" : "ground") + "-third-scene.json"));
    BodyAudit audit(document.triangles);
    const auto name = std::string(volume ? "volume" : "ground") + "-third";
    std::ofstream csv(output / (name + ".csv"));
    csv << "member,time,x,y,z,speed,acceleration,jerk\n" << std::setprecision(12);
    std::size_t gp{}, tp{}, tick{};
    bool groupDone = false, thirdDone = false;
    while (!groupDone || !thirdDone) {
        require(tick++ < 60000, "global execution bounded");
        const double seconds = static_cast<double>(tick) * static_cast<double>(Runner::timeStep);
        require(table.advance(1, seconds - Runner::timeStep) == ReservationStatus::success,
                "shared reservation clock");
        const auto old = std::array{group[0].observed, group[1].observed, crossing[0].observed};
        if (!thirdDone) {
            auto next = stepMovingFormation(independent, crossing, tp, &table, 1, execution);
            require(next.status == PathStatus::success, "third live physical step");
            if (!next.next.empty())
                crossing[0].observed = next.next[0];
            tp = next.nextPoint;
            thirdDone = next.completed;
        }
        if (tick > delayTicks && !groupDone) {
            auto next = stepMovingFormation(timeline, group, gp, &table, 1, execution);
            require(next.status == PathStatus::success, "group live physical step with third");
            for (std::size_t i = 0; i < next.next.size(); ++i)
                group[i].observed = next.next[i];
            gp = next.nextPoint;
            groupDone = next.completed;
        }
        const auto now = std::array{group[0].observed, group[1].observed, crossing[0].observed};
        const auto defs = std::array{document.actors[0], document.actors[1], definition};
        for (std::size_t i = 0; i < 3; ++i) {
            require(!audit.terrain(defs[i], old[i].position, now[i].position),
                    "real third/group body terrain sweep");
            const auto velocity = (now[i].position - old[i].position) / Runner::timeStep;
            const auto acceleration = (velocity - old[i].velocity) / Runner::timeStep;
            const auto jerk = (acceleration - old[i].acceleration) / Runner::timeStep;
            require(velocity == now[i].velocity && acceleration == now[i].acceleration,
                    "third/group actual state exact");
            require(norm(velocity) <= defs[i].profile.maximumSpeed
                        && norm(acceleration) <= std::min(defs[i].profile.maximumAcceleration,
                                                          defs[i].profile.maximumDeceleration)
                        && norm(jerk) <= defs[i].profile.maximumJerk,
                    "third/group limits");
            const auto& member = i < 2 ? group[i] : crossing[0];
            require(table.checkStep(1,
                                    member.id,
                                    member.reservationRadius,
                                    {old[i].position + member.reservationOffset,
                                     seconds - Runner::timeStep},
                                    {now[i].position + member.reservationOffset, seconds})
                            .status
                        == ReservationStatus::success,
                    "every live movement and wait covered by reservation");
            for (std::size_t j = 0; j < i; ++j)
                require(!BodyAudit::actors(defs[i],
                                           old[i].position,
                                           now[i].position,
                                           defs[j],
                                           old[j].position,
                                           now[j].position),
                        "independent live third/group pair sweep");
            csv << i << ',' << seconds << ',' << now[i].position.x << ',' << now[i].position.y
                << ',' << now[i].position.z << ',' << norm(velocity) << ',' << norm(acceleration)
                << ',' << norm(jerk) << '\n';
        }
        require(group[0].observed.position == timeline.tracks[0].points[gp].position
                    && group[1].observed.position == timeline.tracks[1].points[gp].position
                    && crossing[0].observed.position == independent.tracks[0].points[tp].position,
                "all actual positions match common forecasts");
    }
    std::cout << name << " arrived ticks=" << tick << " group=" << gp << " third=" << tp << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "third input output");
        std::filesystem::create_directories(argv[2]);
        for (bool volume : {false, true})
            third(argv[1], argv[2], volume);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
