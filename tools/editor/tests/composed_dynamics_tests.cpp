#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene_json.h>
#include <nlohmann/json.hpp>

#include "assertions.h"
#include "bts_editor/actor_dynamics.h"

int main(int argc, char** argv) {
    using namespace bts_editor;
    using namespace beyond_the_stars;
    using editor_tests::require;
    try {
        require(argc == 3, "campaign and output directories");
        const std::filesystem::path output{argv[2]};
        std::filesystem::create_directories(output);
        for (const std::string name : {"ladder-loading-dock", "parkour-islands"})
            for (const bool reverse : {false, true}) {
                auto scene = loadDocument(std::filesystem::path{argv[1]} / (name + ".json"));
                scene.reservationsEnabled = true;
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
                const auto label = name + (reverse ? "-reverse" : "-forward");
                writeJson(documentJson(scene), output / (label + "-scene.json"));
                require(
                    loadDocument(output / (label + "-scene.json")).actors[0].dynamics.actionMotion,
                    "physical action executor persists");
                Runner runner;
                const bool built = runner.rebuild(scene);
                if (name == "parkour-islands") {
                    // The existing wheeled fitter cannot track the oblique provider-link
                    // approaches. A braking forecast is not an admission of that route.
                    require(built && runner.report().failed(),
                            "untrackable physical route rejected");
                    require(runner.report().agents[0].failure
                                && runner.report().agents[0].failure->code
                                       == "reservation_preview_failed",
                            "route forecast failure remains explicit");
                    require(runner.reservationRecoverySuccesses == 0
                                && !runner.reservationRecoveryBraking
                                && runner.actors()[0].actions->completedActions() == 0,
                            "failed route must not become successful indefinite braking");
                    std::cout << label << " rejected=reservation_preview_failed" << '\n';
                    continue;
                }
                if (!built || runner.report().failed()) {
                    std::cerr << label << " build=" << built << " " << runner.message << '\n';
                    for (const auto& agent : runner.report().agents)
                        if (agent.failure)
                            std::cerr << agent.failure->code << " " << agent.failure->explanation
                                      << '\n';
                }
                require(built && !runner.report().failed(), "composed physical scene admitted");
                const auto complete = [&] {
                    return std::ranges::all_of(runner.actors(),
                                               [](const auto& actor) { return actor.arrived; });
                };
                bool recovered{};
                for (std::size_t tick = 0; tick < 7200 && !complete(); ++tick) {
                    if (!recovered && runner.actors()[0].actions
                        && !runner.actors()[0].actions->canWait()) {
                        runner.requestReservationRecovery();
                        recovered = true;
                    }
                    if (!runner.step(scene)) {
                        std::cerr << label << " tick=" << tick << " " << runner.message << '\n';
                        for (const auto& agent : runner.report().agents)
                            if (agent.failure)
                                std::cerr << agent.failure->code << " "
                                          << agent.failure->explanation << '\n';
                        require(false, "composed physical live step");
                    }
                }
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
                std::cout << label << " seconds=" << runner.seconds
                          << " actions=" << runner.actors()[0].actions->completedActions() << '\n';
            }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
