#include <rgn/motion/control/navigation_motion_schedule.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_formation.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn_editor/actors/behavior/behavior.h"
#include "rgn_editor/geometry/scene_object.h"
#include "rgn_editor/reporting/run_report.h"

using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;

namespace {
Document scene(const std::filesystem::path& input,
               bool flight,
               bool reverse,
               NavigationFormationShape shape,
               bool edited) {
    auto document = loadDocument(input);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.voxelSize = .5F;
    document.actors.assign(4, ActorDefinition{});
    const float sign = reverse ? -1.F : 1.F;
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        auto& actor = document.actors[i];
        actor.start = {-7 * sign, -6 + 4 * static_cast<float>(i), flight ? 3.F : 0.F};
        actor.goal = {7 * sign, actor.start.y, actor.start.z};
        actor.profile.radius = .2F;
        actor.profile.height = .4F;
        actor.profile.maximumSpeed = 3;
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = NavigationDomainSet{navigation_domains::volume};
        }
    }
    document.formation.enabled = true;
    document.formation.frame.translation = {8 * sign, 0, flight ? 3.F : 0.F};
    document.formation.frame.forward = {sign, 0, 0};
    document.formation.settings.layout(shape).separation(2).gridColumns(2);
    document.reservationsEnabled = true;
    document.reservationDelaySteps = 600;
    document.reservationRecovery.steps(3000).points(30000).hold(2).delay().orders(8);
    if (edited) {
        auto obstacle = makeObject(ObjectKind::box, {0, 0, 0});
        obstacle.transform[0] = 2;
        obstacle.transform[5] = 3;
        obstacle.transform[10] = 6;
        document.addObject(obstacle);
    }
    return document;
}
void occupiedTarget(const std::filesystem::path& input,
                    const std::filesystem::path& output,
                    bool flight,
                    bool reverse,
                    bool catalog = false) {
    auto document = scene(input, flight, reverse, NavigationFormationShape::custom, false);
    document.actors.resize(2);
    const float sign = reverse ? -1.F : 1.F;
    const float height = flight ? 3.F : 0.F;
    document.actors[0].start = {-4 * sign, 0, height};
    document.actors[0].goal = {0, 0, height};
    document.actors[1].start = document.actors[0].goal;
    document.actors[1].behavior.kind = BehaviorKind::idle;
    document.formation.slots = {{11, {0, 0, height}, .5F}, {22, {-4 * sign, 6, height}, .5F}};
    document.formation.settings.assignments(1);
    document.reservationDelaySteps = 0;
    document.reservationRecovery.delay(false);
    document.reservationRouteCatalogEnabled = catalog;
    Runner refused;
    require(refused.rebuild(document) && refused.report().failed()
                && refused.formationResult.assignments.front().slot == 11,
            "one matching reproduces the occupied target failure");
    const auto name = std::string(flight ? "volume" : "ground") + (reverse ? "-return" : "-out")
                      + (catalog ? "-catalog" : "");
    saveRunReport(document, refused, output / (name + "-occupied-before.json"), true);
    document.formation.settings.assignments(8);
    const auto path = output / (name + "-occupied-scene.json");
    saveDocument(document, path);
    document = loadDocument(path);
    require(document.snapshot().formation.settings.maximumAssignments == 8,
            "ranked matching quota survives persistence and worker snapshot");
    Runner runner;
    const bool built = runner.rebuild(document);
    saveRunReport(document, runner, output / (name + "-occupied-admission.json"), true);
    require(built && !runner.report().failed()
                && runner.formationResult.assignments.front().slot == 22,
            "Studio chooses an available alternative without moving the idle actor");
    for (std::size_t step = 0; step < 3000 && runner.report().navigation() != RunVerdict::succeeded;
         ++step)
        if (!runner.step(document))
            break;
    saveRunReport(document, runner, output / (name + "-occupied-after.json"), true);
    require(!runner.report().failed() && runner.report().navigation() == RunVerdict::succeeded
                && runner.actors()[1].position == document.actors[1].start,
            "ranked Studio formation physically arrives with the stationary body intact");
}
void execute(Document& document, Runner& runner, const std::filesystem::path& report) {
    if (!runner.rebuild(document)) {
        saveRunReport(document, runner, report, true);
        throw std::runtime_error("formation build: " + runner.message);
    }
    if (runner.report().failed()) {
        saveRunReport(document, runner, report, true);
        throw std::runtime_error("formation admission: " + runner.message);
    }
    require(runner.formationResult.status == PathStatus::success
                && runner.formationResult.assignments.size() == document.actors.size(),
            "native fine assignment consumed by Studio");
    require(runner.timeline().frames().front().actors.front().route->reservations.size() > 2,
            "formation timeline retains physical schedules");
    for (int step = 0; step < 3000 && runner.report().navigation() != RunVerdict::succeeded; ++step)
        if (!runner.step(document)) {
            saveRunReport(document, runner, report, true);
            throw std::runtime_error("formation execution: " + runner.message);
        }
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "all formation members physically arrive");
    for (const auto& assignment : runner.formationResult.assignments) {
        const auto index = static_cast<std::size_t>(assignment.agent - 1);
        require(distance(runner.actors()[index].position, assignment.position)
                        <= document.actors[index].controller.waypointTolerance
                    && runner.actors()[index].formationSlot == assignment.slot,
                "arrival is at the assigned slot, not the original actor goal");
    }
    require(runner.minimumSeparation >= 0, "formation bodies remain separated");
    saveRunReport(document, runner, report, true);
}
void forecastStopping(const std::filesystem::path& input, const std::filesystem::path& output) {
    auto document = scene(input, false, false, NavigationFormationShape::line, true);
    document.formation.enabled = document.reservationsEnabled = false;
    document.actors.resize(1);
    document.actors[0].goal = {4, 3, 0};
    Runner runner;
    require(runner.rebuild(document) && runner.actors()[0].runnable, "stopping route built");
    MovementController controller(runner.actors()[0].controller.agent(),
                                  document.actors[0].controller);
    require(controller.setMotionPlan(*runner.actors()[0].controller.motionPlan()),
            "retained stopping plan");
    auto state = runner.actors()[0].observedMovement();
    const auto forecast = buildMotionSchedule(
        controller, state, NavigationMotionScheduleSettings{}.step(Runner::timeStep).steps(3000));
    if (forecast.status != PathStatus::success) {
        std::ofstream csv(output / "stopping-refusal.csv");
        csv << "step,x,y,z,vx,vy,vz,ax,ay,az,reached,remaining\n";
        for (int i = 0; i < 3000; ++i) {
            const auto command = controller.update(state, Runner::timeStep);
            require(command.valid, "diagnostic stopping command");
            state.position += command.desiredVelocity * Runner::timeStep;
            state.velocity = command.desiredVelocity;
            state.acceleration = command.desiredAcceleration;
            state.forward = command.desiredForward;
            state.up = command.desiredUp;
            csv << i << ',' << state.position.x << ',' << state.position.y << ','
                << state.position.z << ',' << state.velocity.x << ',' << state.velocity.y << ','
                << state.velocity.z << ',' << state.acceleration.x << ',' << state.acceleration.y
                << ',' << state.acceleration.z << ',' << command.reachedPathEnd << ','
                << command.remainingDistance << '\n';
        }
    }
    require(forecast.status == PathStatus::success && forecast.terminal.velocity == Vec3{}
                && forecast.terminal.acceleration == Vec3{},
            "formation candidate must finish physical braking");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "scene and output directory required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        forecastStopping(argv[1], output);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                occupiedTarget(argv[1], output, flight, reverse);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                occupiedTarget(argv[1], output, flight, reverse, true);
        {
            auto blocked = scene(argv[1], false, false, NavigationFormationShape::column, true);
            blocked.formation.frame.translation.x = 4;
            Runner refused;
            require(!refused.rebuild(blocked)
                        && refused.formationResult.status == PathStatus::noPath,
                    "a target inside the obstacle must not be projected away and accepted");
            saveRunReport(blocked, refused, output / "blocked-slot.json", true);
        }
        std::size_t cases{};
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                for (bool edited : {false, true})
                    for (unsigned shape = 0;
                         shape <= static_cast<unsigned>(NavigationFormationShape::custom);
                         ++shape) {
                        auto document = scene(argv[1],
                                              flight,
                                              reverse,
                                              static_cast<NavigationFormationShape>(shape),
                                              edited);
                        if (document.formation.settings.shape == NavigationFormationShape::custom) {
                            for (std::size_t i = 0; i < document.actors.size(); ++i) {
                                document.formation.slots.push_back(
                                    {100 + i,
                                     {reverse ? -8.F : 8.F,
                                      -4.5F + 3 * static_cast<float>(i),
                                      flight ? 3.F : 0.F},
                                     .5F});
                                document.actors[i].profile.radius =
                                    .15F + .025F * static_cast<float>(i);
                                document.actors[i].profile.maximumSpeed =
                                    2 + .5F * static_cast<float>(i);
                            }
                        }
                        const auto name = std::to_string(cases++);
                        const auto path = output / (name + "-scene.json");
                        saveDocument(document, path);
                        document = loadDocument(path);
                        auto snapshot = document.snapshot();
                        require(snapshot.formation.enabled
                                    && snapshot.formation.settings.shape
                                           == static_cast<NavigationFormationShape>(shape),
                                "scene and worker retain formation configuration");
                        Runner runner;
                        execute(document, runner, output / (name + "-report.json"));
                        std::cout << "formation flight=" << flight << " reverse=" << reverse
                                  << " edited=" << edited << " shape=" << shape
                                  << " ms=" << runner.formationMs << " arrived=4\n";
                    }
        {
            auto document = scene(argv[1], true, false, NavigationFormationShape::grid, false);
            document.actors[1].enabled = false;
            document.actors[2].behavior.kind = BehaviorKind::idle;
            Runner subset;
            require(subset.rebuild(document)
                        && subset.formationAgents == std::vector<std::uint64_t>{1, 4}
                        && subset.formationResult.assignments.size() == 2,
                    "formation matrix retains identity when inactive actors are omitted");
            saveRunReport(document, subset, output / "subset.json", true);
            document.reservationsEnabled = false;
            Runner refused;
            require(!refused.rebuild(document)
                        && refused.formationResult.status == PathStatus::invalidRequest,
                    "formation cannot bypass physical reservation admission");
        }
        auto document = scene(argv[1], true, false, NavigationFormationShape::grid, false);
        Runner runner;
        require(runner.rebuild(document) && !runner.report().failed(), "continuation baseline");
        for (int i = 0; i < 30; ++i)
            require(runner.step(document), "moving formation baseline");
        const auto continuation = runner.continuation();
        require(continuation.has_value(), "moving formation continuation");
        const auto oldPosition = runner.actors()[0].position;
        const auto oldSlot = runner.actors()[0].formationSlot;
        document.formation.settings.evaluations(1);
        ++document.revision;
        require(!runner.rebuild(document, &*continuation)
                    && runner.actors()[0].position == oldPosition
                    && runner.actors()[0].formationSlot == oldSlot,
                "failed formation continuation preserves the live group");
        document.formation.settings.evaluations(1000000);
        document.formation.frame.translation.y = 1;
        require(runner.rebuild(document, &*continuation) && !runner.report().failed(),
                "moving formation accepts a new frame atomically");
        for (int i = 0; i < 3000 && runner.report().navigation() != RunVerdict::succeeded; ++i)
            require(runner.step(document), "moving formation follows new allocation");
        require(runner.report().navigation() == RunVerdict::succeeded,
                "retargeted formation arrives");
        saveRunReport(document, runner, output / "retargeted.json", true);
        std::cout << "formation cases=" << cases << " continuation=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
