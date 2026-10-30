#include <rgn/motion/control/navigation_driven_step_receipt.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/framework/io/json_file.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_traffic_arbitration.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn_editor/actors/dynamics.h"

namespace {
// Receipt transport has its own test owner; route simulation and physical
// assertions keep the existing journey's control flow and thresholds.
struct ReceiptCounts {
    std::size_t models{}, actions{}, parking{}, acknowledgements{}, holds{}, absent{};
    void observe(const rgn_editor::ActorState& actor) {
        using rgn::NavigationDrivenStepOrigin;
        if (!actor.dynamics.receipt) {
            ++absent;
            return;
        }
        const auto& receipt = *actor.dynamics.receipt;
        editor_tests::require(receipt.constraint.has_value(),
                              "action-session native step retains its prepared source");
        switch (receipt.origin) {
            case NavigationDrivenStepOrigin::model:
                ++models;
                break;
            case NavigationDrivenStepOrigin::actionPrediction:
                ++actions;
                break;
            case NavigationDrivenStepOrigin::hostParking:
                ++parking;
                break;
            case NavigationDrivenStepOrigin::observedActionAcknowledgement:
                ++acknowledgements;
                break;
            case NavigationDrivenStepOrigin::reservedHold:
                ++holds;
                break;
        }
    }
    void verify(const std::string& label, std::size_t observations) const {
        editor_tests::require(models > 0 && actions > 0,
                              "real Studio route publishes model and action producer receipts");
        editor_tests::require(
            models + actions + parking + acknowledgements + holds + absent == observations,
            "every observed frame is accounted without inferring its native producer");
        std::cout << "Studio_receipt_composed " << label << " model=" << models
                  << " action=" << actions << " parking=" << parking
                  << " acknowledgement=" << acknowledgements << " hold=" << holds
                  << " absent=" << absent << '\n';
    }
};
} // namespace

int main(int argc, char** argv) {
    using namespace rgn_editor;
    using namespace rgn;
    using editor_tests::require;
    try {
        require(argc == 3, "campaign and output directories");
        const std::filesystem::path output{argv[2]};
        std::filesystem::create_directories(output);
        for (const bool reserved : {true, false})
            for (const std::string name : {"ladder-loading-dock", "parkour-islands"})
                for (const bool reverse : {false, true}) {
                    auto scene = loadDocument(std::filesystem::path{argv[1]} / (name + ".json"));
                    scene.reservationsEnabled = reserved;
                    scene.trafficEnabled = !reserved;
                    scene.trafficSettings.blend(1).hysteresis(0);
                    scene.trafficInterval = .5;
                    scene.trafficPadding = .1F;
                    scene.trafficPressure = 1;
                    for (auto& actor : scene.actors)
                        actor.traffic.automatic(!reserved).interval(2).gain(100000, 1).prediction(
                            Runner::timeStep, 7200);
                    scene.reservationRecovery.steps(7200).points(20000).hold(2).delay().orders(2);
                    scene.ground.maximumInspectionCells = 0;
                    for (auto& actor : scene.actors) {
                        if (reverse)
                            std::swap(actor.start, actor.goal);
                        actor.dynamics.kind = DynamicsKind::vehicle;
                        actor.dynamics.actionMotion = true;
                        const auto delta = actor.goal - actor.start;
                        actor.dynamics.forward = Vec3{delta.x, delta.y, 0}.normalized();
                    }
                    const auto label = name + (reverse ? "-reverse" : "-forward")
                                       + (reserved ? "-reserved" : "-traffic");
                    writeJson(documentJson(scene), output / (label + "-scene.json"));
                    require(loadDocument(output / (label + "-scene.json"))
                                .actors[0]
                                .dynamics.actionMotion,
                            "physical action executor persists");
                    Runner runner;
                    const bool built = runner.rebuild(scene);
                    if (!built || runner.report().failed()) {
                        std::cerr << label << " build=" << built << " " << runner.message << '\n';
                        for (const auto& agent : runner.report().agents)
                            if (agent.failure)
                                std::cerr << agent.failure->code.name() << " "
                                          << agent.failure->explanation << '\n';
                    }
                    require(built && !runner.report().failed(), "composed physical scene admitted");
                    const auto complete = [&] {
                        return std::ranges::all_of(runner.actors(),
                                                   [](const auto& actor) { return actor.arrived; });
                    };
                    bool recovered{!reserved};
                    std::size_t compared{};
                    double peakSpeed{}, peakAcceleration{}, peakJerk{};
                    std::size_t measuredSteps{};
                    std::size_t observationChecks{};
                    ReceiptCounts receipts;
                    auto trace = nlohmann::json::array();
                    const auto magnitude = [](Vec3 v) {
                        return std::hypot(double(v.x), double(v.y), double(v.z));
                    };
                    for (std::size_t tick = 0; tick < 7200 && !complete(); ++tick) {
                        if (!recovered && runner.actors()[0].actions
                            && !runner.actors()[0].actions->canWait()) {
                            runner.requestReservationRecovery();
                            recovered = true;
                        }
                        if (runner.actors()[0].trafficResult.decision
                            == NavigationTrafficDecision::retained)
                            ++compared;
                        std::vector<MovementState> previous;
                        std::vector<bool> continuous;
                        for (const auto& actor : runner.actors()) {
                            previous.push_back(actor.observedMovement());
                            continuous.push_back(!actor.actions || actor.actions->canWait());
                        }
                        if (!runner.step(scene)) {
                            std::cerr << label << " tick=" << tick << " " << runner.message << '\n';
                            for (const auto& agent : runner.report().agents)
                                if (agent.failure)
                                    std::cerr << agent.failure->code.name() << " "
                                              << agent.failure->explanation << '\n';
                            require(false, "composed physical live step");
                        }
                        for (std::size_t i = 0; i < runner.actors().size(); ++i) {
                            const auto& actor = runner.actors()[i];
                            require(
                                actor.physicalMovementObservation().valid()
                                    && actor.dynamics.motion.valid()
                                    && actor.dynamics.control.valid(),
                                "all model/action steps publish valid native state and control");
                            ++observationChecks;
                            receipts.observe(actor);
                            trace.push_back(
                                {{"seconds", runner.seconds},
                                 {"actor", i},
                                 {"position",
                                  {actor.position.x, actor.position.y, actor.position.z}},
                                 {"velocity",
                                  {actor.velocity.x, actor.velocity.y, actor.velocity.z}},
                                 {"action", actor.actions && !actor.actions->canWait()},
                                 {"measured",
                                  continuous[i] && (!actor.actions || actor.actions->canWait())}});
                            if (!continuous[i] || (actor.actions && !actor.actions->canWait()))
                                continue;
                            const auto& limits = scene.actors[i].profile;
                            const auto velocity = actor.velocity;
                            const auto acceleration =
                                (velocity - previous[i].velocity) / Runner::timeStep;
                            const auto jerk =
                                (acceleration - previous[i].acceleration) / Runner::timeStep;
                            const auto accelerationLimit =
                                dot(velocity - previous[i].velocity, previous[i].velocity) < 0
                                    ? limits.maximumDeceleration
                                    : limits.maximumAcceleration;
                            require(magnitude(velocity) <= double(limits.maximumSpeed),
                                    "actual model speed bound");
                            require(magnitude(acceleration) <= double(accelerationLimit),
                                    "actual model acceleration bound");
                            require(magnitude(jerk) <= double(limits.maximumJerk),
                                    "actual model jerk bound");
                            peakSpeed = std::max(peakSpeed, magnitude(velocity));
                            peakAcceleration = std::max(peakAcceleration, magnitude(acceleration));
                            peakJerk = std::max(peakJerk, magnitude(jerk));
                            ++measuredSteps;
                        }
                    }
                    receipts.verify(label, observationChecks);
                    require(measuredSteps > 0, "continuous model steps measured");
                    if (!reserved)
                        require(compared > 0, "composite individual forecasts compared in Studio");
                    if (!complete() || runner.report().failed() || !recovered) {
                        std::cerr << label << " seconds=" << runner.seconds
                                  << " complete=" << complete() << " recovered=" << recovered
                                  << " failed=" << runner.report().failed()
                                  << " recovery=" << runner.reservationRecoverySuccesses << "/"
                                  << runner.reservationRecoveryAttempts << " " << runner.message
                                  << '\n';
                        for (const auto& actor : runner.actors())
                            std::cerr << "actor position=" << actor.position.x << ","
                                      << actor.position.y << "," << actor.position.z
                                      << " velocity=" << actor.velocity.length() << " actions="
                                      << (actor.actions ? actor.actions->completedActions() : 0)
                                      << " status=" << actor.status << '\n';
                    }
                    require(complete() && !runner.report().failed() && recovered,
                            "composed physics arrival and mid-action recovery");
                    require(runner.actors()[0].actions->completedActions() > 0,
                            "full-body action completion counters");
                    saveRunReport(scene, runner, output / (label + "-run.json"), true);
                    writeJson(
                        nlohmann::json{{"label", label},
                                       {"seconds", runner.seconds},
                                       {"actions", runner.actors()[0].actions->completedActions()},
                                       {"measured_steps", measuredSteps},
                                       {"observation_checks", observationChecks},
                                       {"peak_speed", peakSpeed},
                                       {"peak_acceleration", peakAcceleration},
                                       {"peak_jerk", peakJerk},
                                       {"trace", trace}},
                        output / (label + "-trace.json"));
                    std::cout << label << " seconds=" << runner.seconds
                              << " actions=" << runner.actors()[0].actions->completedActions()
                              << " observations_checked=" << observationChecks
                              << " model_steps=" << measuredSteps << " peak_v=" << peakSpeed
                              << " peak_a=" << peakAcceleration << " peak_j=" << peakJerk << '\n';
                }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
