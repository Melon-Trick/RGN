#include <beyond_the_stars/motion/trajectory/smoothing_settings.h>

#include <algorithm>
#include <array>
#include <cstddef>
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
using editor_tests::require;
namespace {
void grazingContact() {
    ActorDefinition actor;
    actor.profile.radius = .3F;
    actor.profile.height = 1.8F;
    const Vec3 firstFrom{-9.93321895599F, -9.97686672211F, .10000004619F};
    const Vec3 firstTo{-9.98321342468F, -9.97741794586F, .10000004619F};
    const Vec3 secondFrom{-10.11380100250F, -10.55035972595F, .10000004619F};
    const Vec3 secondTo{-10.09558868408F, -10.56763839722F, .10000004619F};
    // Native ORCA output: the analytic minimum separation is 0.5999998 m for
    // two 0.3 m capsules, within the pre-existing 1 mm contact tolerance.
    require(!BodyAudit::actors(actor, firstFrom, firstTo, actor, secondFrom, secondTo),
            "a tangent cast must not invent an inward collision normal");
    require(
        BodyAudit::actors(actor, {-1, 0, 0}, {1, 0, 0}, actor, {0, 0, 0}, {0, 0, 0}).has_value(),
        "precision must retain crossings between collision-free endpoints");
}
void replay(Document& document, const std::filesystem::path& output) {
    Runner runner;
    require(runner.rebuild(document), "fluidity scene rebuild");
    for (int step = 0; step < 18000 && runner.report().navigation() == RunVerdict::running; ++step)
        if (!runner.step(document))
            break;
    runner.finishReport();
    saveRunReport(document, runner, output, true);
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "all program legs must arrive with support and source-body sweeps");
    for (std::size_t i = 0; i < runner.actors().size(); ++i) {
        const auto& actor = runner.actors()[i];
        const auto& report = runner.report().agents[i];
        // These six scenes use continuous locomotion, without action rails. Allow
        // short acceleration/turn/avoidance transients, never multi-second creeping.
        require(report.longestSlowSeconds <= .5
                    && report.slowSeconds <= .5 * static_cast<double>(actor.completedLegs),
                "continuous routes must not creep between program targets");
        require(report.maximumSpeed <= document.actors[i].profile.maximumSpeed + .001F,
                "fluidity must not exceed the configured agent speed");
    }
}
} // namespace
int main(int argc, char** argv) {
    if (argc < 3 || argc > 5 || (argc >= 4 && std::string(argv[3]) != "comfort"))
        return 2;
    const std::filesystem::path scenes(argv[1]), output(argv[2]);
    std::filesystem::create_directories(output);
    bool passed = true;
    try {
        grazingContact();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    constexpr std::array names{"stair-terrace",
                               "ramp-catwalk",
                               "avoidance-patrols",
                               "flight-swarm",
                               "flight-reactor-spiral",
                               "city-blocks"};
    if (argc == 5 && std::none_of(names.begin(), names.end(), [&](const auto* name) {
            return std::string(argv[4]) == name;
        }))
        return 2;
    for (const auto* name : names) {
        if (argc == 5 && std::string(argv[4]) != name)
            continue;
        for (int edited = 0; edited < 2; ++edited) {
            for (int reverse = 0; reverse < 2; ++reverse) {
                const auto label = std::string(name) + "-" + std::to_string(edited) + "-"
                                   + std::to_string(reverse);
                try {
                    auto document = loadDocument(scenes / (std::string(name) + ".json"));
                    if (argc >= 4)
                        for (auto& actor : document.actors)
                            actor.controller.motionPlan.smoothing.mode =
                                beyond_the_stars::SmoothingMode::comfort;
                    if (edited)
                        document.addBox({-18, 18, 2}, {1, 1, 4});
                    if (reverse) {
                        for (auto& actor : document.actors) {
                            std::swap(actor.start, actor.goal);
                            std::reverse(actor.behavior.points.begin(),
                                         actor.behavior.points.end());
                        }
                        ++document.revision;
                    }
                    replay(document, output / (label + ".json"));
                    std::cout << label << " passed\n";
                } catch (const std::exception& error) {
                    passed = false;
                    std::cerr << label << ": " << error.what() << '\n';
                }
            }
        }
    }
    return passed ? 0 : 1;
}
