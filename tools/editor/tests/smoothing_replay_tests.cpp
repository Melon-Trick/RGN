#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>

#include "assertions.h"

int main(int argc, char** argv) {
    using namespace bts_editor;
    using namespace beyond_the_stars;
    using editor_tests::require;
    if (argc != 3)
        return 2;
    try {
        const std::filesystem::path scenes(argv[1]), output(argv[2]);
        std::filesystem::create_directories(output);
        for (const auto* name : {"warehouse-chicanes", "city-blocks", "slalom-gates"}) {
            for (const auto mode : {SmoothingMode::centripetalCatmullRom,
                                    SmoothingMode::gradientDescentCatmullRom,
                                    SmoothingMode::naturalCubicSpline,
                                    SmoothingMode::gradientDescentNaturalSpline}) {
                for (bool edited : {false, true}) {
                    for (bool reverse : {false, true}) {
                        auto document = loadDocument(scenes / (std::string(name) + ".json"));
                        auto& actor = document.actors.front();
                        actor.controller.motionPlan.smoothing.mode = mode;
                        if (reverse)
                            std::swap(actor.start, actor.goal);
                        if (edited)
                            document.addBox({-18, 18, 2}, {1, 1, 4});
                        Runner runner;
                        require(runner.rebuild(document), "smoothing scene rebuild");
                        const auto& preview = runner.actors().front().preview;
                        require(preview && !preview->spans.empty(),
                                "narrow corners must retain a certified curve");
                        if (std::string(name) == "slalom-gates"
                            && mode == SmoothingMode::gradientDescentNaturalSpline && !reverse
                            && !edited) {
                            require(preview->maximumCurvature < 20,
                                    "curve selection must reject the aliased 89/m curvature spike");
                        }
                        for (int step = 0;
                             step < 3600 && runner.report().navigation() == RunVerdict::running;
                             ++step)
                            if (!runner.step(document))
                                break;
                        runner.finishReport();
                        const auto label = std::string(name) + "-"
                                           + std::to_string(static_cast<unsigned>(mode)) + "-"
                                           + std::to_string(edited) + "-" + std::to_string(reverse);
                        saveRunReport(document, runner, output / (label + ".json"), true);
                        require(runner.report().navigation() == RunVerdict::succeeded
                                    && !runner.report().failed(),
                                "smoothing replay must arrive with body sweeps");
                        require(runner.report().agents.front().longestSlowSeconds <= .5,
                                "smoothing replay must not creep through ordinary corners");
                        std::cout << label << " passed\n";
                    }
                }
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
