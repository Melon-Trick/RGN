#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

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
using editor_tests::require;
using namespace bts_editor;
using namespace beyond_the_stars;

namespace {
void nativeReplay(const Document& document, const Runner& prepared) {
    require(document.actors.size() == 1 && prepared.actors().size() == 1
                && prepared.actors()[0].controller.motionPlan(),
            "wall fixture must retain one executable native plan");
    const auto& definition = document.actors[0];
    MovementController controller(definition.profile, definition.controller);
    const auto plan = *prepared.actors()[0].controller.motionPlan();
    require(controller.setMotionPlan(plan), "native wall plan");
    MovementState state;
    state.position = prepared.actors()[0].position;
    BodyAudit audit(document.triangles);
    for (int step = 0; step < 7200; ++step) {
        const auto command = controller.update(state, Runner::timeStep);
        if (!command.valid) {
            std::cerr << "native failure step=" << step << " position=" << state.position.x << ','
                      << state.position.y << ',' << state.position.z << '\n';
            for (const auto& point : plan.path().points)
                if (distance(point.position, state.position) < 2)
                    std::cerr << "point " << point.position.x << ',' << point.position.y << ','
                              << point.position.z << '\n';
        }
        require(command.valid, "native wall command");
        if (command.reachedPathEnd) {
            std::cout << "native arrival steps=" << step << '\n';
            return;
        }
        const auto next = state.position + command.desiredVelocity * Runner::timeStep;
        require(plan.constraint()->permitsSegment(state.position, next, plan.clearanceRadius()),
                "native command must not leave support before any editor/ORCA intervention");
        require(!audit.terrain(definition, state.position, next), "native wall body collision");
        const float accelerationLimit =
            dot(command.desiredVelocity - state.velocity, state.velocity) < 0
                ? definition.profile.maximumDeceleration
                : definition.profile.maximumAcceleration;
        require(command.desiredAcceleration.length() <= accelerationLimit + .001F
                    && command.desiredVelocity.length() <= definition.profile.maximumSpeed + .0001F
                    && command.desiredJerk.length() <= definition.profile.maximumJerk + .001F,
                "native wall speed, acceleration, braking and jerk limits");
        state.acceleration = (command.desiredVelocity - state.velocity) / Runner::timeStep;
        state.velocity = command.desiredVelocity;
        state.position = next;
    }
    std::cerr << "native budget position=" << state.position.x << ',' << state.position.y << ','
              << state.position.z << " velocity=" << state.velocity.length() << '\n';
    for (const auto& point : plan.path().points)
        if ((point.position - state.position).length() < .6F)
            std::cerr << "route " << point.position.x << ',' << point.position.y << ','
                      << point.position.z << '\n';
    require(false, "native wall arrival budget");
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 3, "wall fixture and output directory required");
        const std::filesystem::path output = argv[2];
        std::filesystem::create_directories(output);
        auto document = loadDocument(argv[1]);
        for (int edited = 0; edited < 2; ++edited) {
            // Add then undo a real source obstacle outside the selected route.
            if (edited)
                document.addBox({-12, 12, 1}, {2, 2, 2});
            for (int reverse = 0; reverse < 2; ++reverse) {
                Runner runner;
                require(runner.rebuild(document), "wall scene build");
                nativeReplay(document, runner);
                for (int step = 0; step < 7200 && !runner.report().failed()
                                   && runner.report().navigation() == RunVerdict::running;
                     ++step)
                    if (!runner.step(document))
                        break;
                runner.finishReport();
                const auto name = "wall-" + std::to_string(edited) + "-" + std::to_string(reverse);
                saveRunReport(document, runner, output / (name + ".json"));
                require(!runner.report().failed()
                            && runner.report().navigation() == RunVerdict::succeeded,
                        "editor wall route must arrive without collision or support exit");
                std::cout << name << " arrival steps=" << runner.report().steps << '\n';
                std::swap(document.actors[0].start, document.actors[0].goal);
                ++document.revision;
            }
            if (edited)
                require(document.undo(), "wall edit undo");
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
