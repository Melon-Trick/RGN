#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene_json.h>
#include <nlohmann/json.hpp>

#include "assertions.h"
#include "bts_editor/run_report.h"

int main(int argc, char** argv) {
    using editor_tests::require;
    try {
        require(argc == 3, "scene and output directory required");
        auto document = bts_editor::loadDocument(argv[1]);
        // Keep the imported geometry; the legacy serialization fixture contains unsupported
        // query settings and airborne endpoints, so execute a current walking actor instead.
        document.actors.front() = bts_editor::ActorDefinition{};
        document.actors.front().start = {-8, -8, 0};
        document.actors.front().goal = {8, 8, 0};
        bts_editor::Runner baseline;
        require(baseline.rebuild(document), "baseline build");
        std::cout << "baseline_status=" << baseline.actors().front().status << '\n';
        require(baseline.actors().front().runnable, "baseline has an executable route");
        const auto baselineCost = baseline.actors().front().route.path.cost;
        document.trafficEnabled = true;
        document.trafficSettings.blendFactor = 1;
        document.trafficPadding = 2;
        document.trafficPressure = 3;
        document.trafficInterval = .1;
        const auto snapshot = document.snapshot();
        require(snapshot.trafficEnabled && snapshot.trafficPadding == 2,
                "worker snapshot retains traffic");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        const auto scene = output / "traffic-scene.json";
        bts_editor::saveDocument(document, scene);
        document = bts_editor::loadDocument(scene);
        require(document.trafficEnabled && document.trafficPressure == 3
                    && document.trafficInterval == .1,
                "traffic persistence round trip");
        bts_editor::Runner runner;
        require(runner.rebuild(document), "traffic build");
        std::cout << "baseline_cost=" << baselineCost
                  << " collected_cost=" << runner.actors().front().route.path.cost
                  << " samples=" << runner.trafficObservations().size() << '\n';
        require(runner.actors().front().route.path.cost > baselineCost,
                "native planner consumes collected pressure");
        const auto initial = runner.trafficObservations();
        require(initial.size() == document.actors.size(), "initial collection before planning");
        for (int i = 0; i < 1800 && !runner.actors().front().arrived; ++i)
            require(runner.step(document), "traffic execution uses same headless runner");
        require(runner.actors().front().arrived && !runner.report().failed(),
                "physical arrival under congestion");
        require(runner.trafficCollections > 10
                    && runner.trafficObservations().front().bounds.min
                           != initial.front().bounds.min,
                "collection follows actual movement");
        bts_editor::saveRunReport(document, runner, output / "traffic-report.json", true);
        auto invalid = bts_editor::documentJson(document);
        invalid["traffic"]["interval_seconds"] = 0;
        std::ofstream(output / "invalid.json") << invalid.dump();
        bool rejected = false;
        try {
            static_cast<void>(bts_editor::loadDocument(output / "invalid.json"));
        } catch (const std::exception&) {
            rejected = true;
        }
        require(rejected, "invalid persisted collection interval rejected");
        std::cout << "Traffic collection: physical arrival, persistence and native costs passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
