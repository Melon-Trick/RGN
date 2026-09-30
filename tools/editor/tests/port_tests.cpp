#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

#include <bts_editor/body_audit.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>

#include "assertions.h"

using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;
namespace {
void replay(Document& document, const std::filesystem::path& output) {
    Runner runner;
    require(runner.rebuild(document), "port rebuild");
    const auto& first = runner.actors().front();
    require(first.runnable && first.controller.motionPlan(), "port executable route");
    const auto plan = *first.controller.motionPlan();
    for (const auto& point : first.route.path.points)
        require(plan.constraint()->permitsSegment(
                    point.position, point.position, plan.clearanceRadius()),
                "every port point must lie on its exact detailed corridor");
    MovementController controller(document.actors.front().profile,
                                  document.actors.front().controller);
    require(controller.setMotionPlan(plan), "independent native port plan");
    MovementState state;
    state.position = first.position;
    BodyAudit audit(document.triangles);
    bool arrived = false;
    for (int step = 0; step < 5400; ++step) {
        const auto command = controller.update(state, Runner::timeStep);
        if (!command.valid)
            std::cerr << "port invalid step=" << step << " position=" << state.position.x << ','
                      << state.position.y << ',' << state.position.z
                      << " velocity=" << state.velocity.x << ',' << state.velocity.y << ','
                      << state.velocity.z << " acceleration=" << state.acceleration.x << ','
                      << state.acceleration.y << ',' << state.acceleration.z << '\n';
        require(command.valid, "native port command");
        if (command.reachedPathEnd) {
            arrived = true;
            break;
        }
        const auto next = state.position + command.desiredVelocity * Runner::timeStep;
        require(plan.constraint()->permitsSegment(state.position, next, plan.clearanceRadius()),
                "native port support");
        require(!audit.terrain(document.actors.front(), state.position, next),
                "native port body sweep");
        state.acceleration = (command.desiredVelocity - state.velocity) / Runner::timeStep;
        state.velocity = command.desiredVelocity;
        state.position = next;
    }
    require(arrived, "native port must arrive within 90 simulation seconds");
    for (int step = 0; step < 5400 && !runner.report().failed()
                       && runner.report().navigation() == RunVerdict::running;
         ++step)
        if (!runner.step(document))
            break;
    runner.finishReport();
    saveRunReport(document, runner, output);
    require(!runner.report().failed() && runner.report().navigation() == RunVerdict::succeeded,
            "editor port arrival without support/body failure");
    require(runner.report().agents.front().maximumSpeed > 3.F,
            "configured port speed must not be capped at the default query speed");
    std::cout << output.filename().string() << " seconds=" << runner.seconds << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 4, "two scenes and output directory required");
        const std::filesystem::path output = argv[3];
        std::filesystem::create_directories(output);
        for (int scene = 0; scene < 2; ++scene) {
            auto document = loadDocument(argv[scene + 1]);
            if (scene == 1) {
                Runner limited;
                require(limited.rebuild(document), "limited port build");
                require(limited.actors().front().route.status == PathStatus::budgetExceeded,
                        "retain the real 512-point refusal");
                require(limited.report().agents.front().failure->code == "route_budget_exceeded",
                        "point budget is not a disconnected route");
                saveRunReport(document, limited, output / "budget-refusal.json");
                document.ground.maximumStraightPathPoints = 2048;
            }
            for (int edited = 0; edited < 2; ++edited) {
                if (edited)
                    document.addBox({35, 0, 2.5F}, {2, 2, 2});
                for (int reverse = 0; reverse < 2; ++reverse) {
                    replay(document,
                           output
                               / ("port-" + std::to_string(scene) + "-" + std::to_string(edited)
                                  + "-" + std::to_string(reverse) + ".json"));
                    for (auto& actor : document.actors)
                        std::swap(actor.start, actor.goal);
                    ++document.revision;
                }
                if (edited)
                    require(document.undo(), "port edit undo");
            }
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
