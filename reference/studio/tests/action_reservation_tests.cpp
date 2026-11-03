#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>

#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"

namespace {
void requirePublishedObservations(const rgn_editor::Runner& runner, std::size_t& samples) {
    for (const auto& actor : runner.actors()) {
        editor_tests::require(actor.physicalMovementObservation().valid()
                                  && actor.dynamics.motion.state.transform.valid(),
                              "reserved playback publishes a valid complete observation and frame");
        ++samples;
    }
}
} // namespace
int main(int argc, char** argv) {
    using namespace rgn;
    using namespace rgn_editor;
    using editor_tests::require;
    try {
        require(argc == 3, "campaign and output directories required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        std::size_t compositeSwitches{};
        std::size_t observationChecks{};
        for (const bool braking : {false, true}) {
            for (const bool formation : {false, true}) {
                for (const std::string name : {"ladder-loading-dock", "parkour-islands"}) {
                    for (const bool reverse : {false, true}) {
                        for (const bool group : {false, true}) {
                            if (group && name != "parkour-islands")
                                continue;
                            auto scene =
                                loadDocument(std::filesystem::path(argv[1]) / (name + ".json"));
                            scene.reservationsEnabled = true;
                            scene.trafficEnabled = true;
                            scene.groupTraffic.interval(.01).cooldown(0).gain(100000, 1).prediction(
                                Runner::timeStep, 7200);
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
                                    scene.formation.slots.push_back(
                                        {i + 1, scene.actors[i].goal, 1});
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
                                                                return actor.actionReservationStart
                                                                       > 0;
                                                            }),
                                        "shared crossing needs a real reserved departure wait");
                                saveRunReport(scene,
                                              runner,
                                              output
                                                  / (name + (reverse ? "-reverse" : "-forward")
                                                     + "-initial.json"),
                                              true);
                            }
                            const auto beforeTraffic = runner.actors().front().position;
                            require(runner.reconsiderReservedTraffic(scene, true)
                                        && runner.finishReservedTraffic(scene, true),
                                    "action traffic worker completes");
                            require(runner.actors().front().trafficResult.status
                                            == PathStatus::success
                                        && runner.actors().front().trafficResult.decision
                                               == NavigationTrafficDecision::retained
                                        && runner.actors().front().position == beforeTraffic,
                                    "action schedules compared without advancing bodies");
                            bool capturedAction = false;
                            bool resumed = false;
                            unsigned heldTicks = 0;
                            for (std::size_t tick = 0;
                                 tick < 7200
                                 && runner.report().navigation() != RunVerdict::succeeded;
                                 ++tick) {
                                const auto& actor = runner.actors().front();
                                const auto observed = actor.observedMovement();
                                if (!braking && !group && tick > 0 && tick % 45 == 0
                                    && actor.actions && actor.actions->canWait()) {
                                    const auto actionsBefore =
                                        actor.previousActions
                                        + (actor.actions ? actor.actions->completedActions() : 0);
                                    scene.groupTraffic.gain(0, 0);
                                    require(runner.reconsiderReservedTraffic(scene),
                                            "moving composite comparison requested");
                                    scene.groupTraffic.gain(100000, 1);
                                    const auto& comparison = actor.trafficResult;
                                    require(comparison.status == PathStatus::success,
                                            "moving composite alternatives remain executable");
                                    if (comparison.decision
                                        == NavigationTrafficDecision::replaced) {
                                        ++compositeSwitches;
                                        require(comparison.candidateSeconds
                                                        < comparison.currentSeconds
                                                    && actor.position == observed.position
                                                    && actor.velocity == observed.velocity
                                                    && actor.previousActions
                                                               + (actor.actions
                                                                      ? actor.actions
                                                                            ->completedActions()
                                                                      : 0)
                                                           == actionsBefore,
                                                "composite publication preserves observation and "
                                                "completed actions");
                                    }
                                }
                                std::optional<MovementState> prediction;
                                if (actor.actionPosition && !capturedAction) {
                                    require(runner.reconsiderReservedTraffic(scene)
                                                && runner.actors().front().trafficResult.decision
                                                       == NavigationTrafficDecision::unsupported,
                                            "engaged actions cannot be replaced geometrically by "
                                            "traffic");
                                    auto copy = actor.actions->snapshot();
                                    require(!!copy,
                                            "capture active action without replay/replanning");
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
                                    runner.requestReservationRecovery(braking);
                                    capturedAction = true;
                                }
                                if (braking && capturedAction && !resumed
                                    && runner.reservationRecoveryBraking
                                    && std::ranges::all_of(
                                        runner.actors(),
                                        [](const auto& member) {
                                            return member.velocity == Vec3{}
                                                   && member.acceleration == Vec3{}
                                                   && (!member.actions
                                                       || member.actions->canWait());
                                        })
                                    && ++heldTicks == 8) {
                                    require(runner.reconsiderReservedTraffic(scene)
                                                && runner.actors().front().trafficResult.decision
                                                       == NavigationTrafficDecision::unsupported,
                                            "traffic cannot silently resume a braked route");
                                    runner.requestReservationRecovery();
                                    resumed = true;
                                }
                                const bool advanced = runner.step(scene);
                                if (!advanced) {
                                    saveRunReport(scene, runner, output / "failure.json", true);
                                    std::cerr << runner.message << '\n';
                                }
                                require(advanced, "reserved walk/action/contact execution");
                                requirePublishedObservations(runner, observationChecks);
                                if (prediction)
                                    require(prediction->position == runner.actors().front().position
                                                && prediction->velocity
                                                       == runner.actors().front().velocity,
                                            "isolated and actual execution match exactly");
                            }
                            require(runner.reservationRecoverySuccesses == (braking ? 3U : 2U),
                                    "initial publication and mid-action recovery");
                            require((!braking || resumed) && capturedAction
                                        && runner.report().navigation() == RunVerdict::succeeded
                                        && !runner.report().failed(),
                                    "all reserved actions reach their goal");
                            require(runner.actors().front().velocity == Vec3{}
                                        && runner.actors().front().acceleration == Vec3{},
                                    "goal dwell starts at rest");
                            if (const auto& actor = runner.actors().front(); actor.actions)
                                require(actor.actions
                                                ->schedule(actor.observedMovement(),
                                                           NavigationMotionScheduleSettings{}
                                                               .step(Runner::timeStep)
                                                               .hold(1))
                                                .status
                                            == PathStatus::success,
                                        "completed playback still forecasts its resting occupancy");
                            saveRunReport(scene,
                                          runner,
                                          output
                                              / (name + (reverse ? "-reverse" : "-forward")
                                                 + (group ? "-group" : "")
                                                 + (formation ? "-formation" : "")
                                                 + (braking ? "-braking" : "") + ".json"),
                                          true);
                        }
                    }
                }
                std::cout << "Reserved action playback contracts passed\n";
            }
        }
        require(compositeSwitches > 0, "campaign exercises real composite route replacements");
        std::cout << "Composite traffic switches: " << compositeSwitches << '\n';
        std::cout << "reserved_observations_checked=" << observationChecks << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
#include <rgn/planning/coordination/navigation_formation.h>
