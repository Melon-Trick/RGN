#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>

#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene_json.h>

#include "assertions.h"

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    using namespace bts_editor;
    using editor_tests::require;
    try {
        require(argc == 3, "campaign and output directories required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        for (const bool formation : {false, true}) {
            for (const std::string name : {"ladder-loading-dock", "parkour-islands"}) {
                for (const bool reverse : {false, true}) {
                    for (const bool group : {false, true}) {
                        if (group && name != "parkour-islands")
                            continue;
                        auto scene =
                            loadDocument(std::filesystem::path(argv[1]) / (name + ".json"));
                        scene.reservationsEnabled = true;
                        scene.reservationRecovery.steps(7200).hold(2).delay().orders(2);
                        scene.ground.maximumInspectionCells = 0;
                        if (reverse)
                            for (auto& actor : scene.actors)
                                std::swap(actor.start, actor.goal);
                        scene.reservationDelaySteps = 600;
                        if (group) {
                            scene.actors.push_back(scene.actors.front());
                            scene.actors[0].start.y = -1.5F;
                            scene.actors[1].start.y = 1.5F;
                            scene.actors[0].goal.y = 1.5F;
                            scene.actors[1].goal.y = -1.5F;
                        }
                        if (formation) {
                            scene.name += " / formation";
                            scene.formation.enabled = true;
                            scene.formation.settings.layout(NavigationFormationShape::custom);
                            for (std::size_t i = 0; i < scene.actors.size(); ++i)
                                scene.formation.slots.push_back({i + 1, scene.actors[i].goal, 1});
                        }
                        if (group)
                            scene.name += " / 2 agents";
                        scene.name += reverse ? " / retour" : " / aller";
                        std::cout << "formation=" << formation << ' ' << name
                                  << " reverse=" << reverse << " group=" << group << '\n';
                        Runner runner;
                        const bool built = runner.rebuild(scene);
                        if (!built)
                            std::cerr << runner.message << '\n';
                        require(built, "complete action schedule admitted");
                        if (formation)
                            require(runner.formationResult.status == PathStatus::success
                                        && runner.formationResult.assignments.size()
                                               == scene.actors.size(),
                                    "fine formation assignment includes action routes");
                        if (group && !formation) {
                            require(std::ranges::any_of(runner.actors(),
                                                        [](const auto& actor) {
                                                            return actor.actionReservationStart > 0;
                                                        }),
                                    "shared crossing needs a real reserved departure wait");
                            saveRunReport(scene,
                                          runner,
                                          output
                                              / (name + (reverse ? "-reverse" : "-forward")
                                                 + "-initial.json"),
                                          true);
                        }
                        bool capturedAction = false;
                        for (std::size_t tick = 0;
                             tick < 7200 && runner.report().navigation() != RunVerdict::succeeded;
                             ++tick) {
                            const auto& actor = runner.actors().front();
                            const auto observed = actor.observedMovement();
                            std::optional<MovementState> prediction;
                            if (actor.actionPosition && !capturedAction) {
                                auto copy = actor.actions->snapshot();
                                require(!!copy, "capture active action without replay/replanning");
                                const auto count = actor.actions->completedActions();
                                const auto frame = copy->step(observed.position,
                                                              observed.velocity,
                                                              observed.acceleration,
                                                              Runner::timeStep);
                                prediction = frame.apply(observed, Runner::timeStep);
                                require(prediction.has_value()
                                            && count == actor.actions->completedActions(),
                                        "forecast cannot consume live acknowledgement");
                                const auto remaining =
                                    actor.actions->schedule(observed,
                                                            NavigationMotionScheduleSettings{}
                                                                .start(runner.seconds)
                                                                .step(Runner::timeStep)
                                                                .steps(7200)
                                                                .hold(2));
                                require(remaining.status == PathStatus::success,
                                        "resume schedule during active action");
                                runner.requestReservationRecovery();
                                capturedAction = true;
                            }
                            const bool advanced = runner.step(scene);
                            if (!advanced) {
                                saveRunReport(scene, runner, output / "failure.json", true);
                                std::cerr << runner.message << '\n';
                            }
                            require(advanced, "reserved walk/action/contact execution");
                            if (prediction)
                                require(prediction->position == runner.actors().front().position
                                            && prediction->velocity
                                                   == runner.actors().front().velocity,
                                        "isolated and actual execution match exactly");
                        }
                        require(runner.reservationRecoverySuccesses == 2,
                                "initial publication and mid-action recovery");
                        require(capturedAction
                                    && runner.report().navigation() == RunVerdict::succeeded
                                    && !runner.report().failed(),
                                "all reserved actions reach their goal");
                        require(runner.actors().front().velocity == Vec3{}
                                    && runner.actors().front().acceleration == Vec3{},
                                "goal dwell starts at rest");
                        saveRunReport(scene,
                                      runner,
                                      output
                                          / (name + (reverse ? "-reverse" : "-forward")
                                             + (group ? "-group" : "")
                                             + (formation ? "-formation" : "") + ".json"),
                                      true);
                    }
                }
            }
            std::cout << "Reserved action playback contracts passed\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
