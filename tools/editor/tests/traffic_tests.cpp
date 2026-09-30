#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>
#include <nlohmann/json.hpp>

#include "assertions.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "bts_editor/reporting/run_report.h"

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
        document.actors.front().traffic.automatic().interval(.5).gain(100000, 1);
        const auto snapshot = document.snapshot();
        require(snapshot.trafficEnabled && snapshot.trafficPadding == 2,
                "worker snapshot retains traffic");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        const auto scene = output / "traffic-scene.json";
        bts_editor::saveDocument(document, scene);
        document = bts_editor::loadDocument(scene);
        require(document.trafficEnabled && document.trafficPressure == 3
                    && document.trafficInterval == .1 && document.actors.front().traffic.enabled
                    && document.actors.front().traffic.minimumGainSeconds == 100000,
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
        require(runner.actors().front().trafficChecks > 0
                    && runner.actors().front().trafficSwitches == 0,
                "native hysteresis exercised through the headless Studio runner");
        require(runner.timeline().frames().back().actors.front().traffic.decision
                    != beyond_the_stars::NavigationTrafficDecision::deferred,
                "timeline retains the arbitration result");
        const auto& history = runner.timeline().frames();
        require(history.front().actors.front().trafficChecks == 0
                    && history.back().actors.front().trafficChecks
                           == runner.actors().front().trafficChecks
                    && history.back().actors.front().trafficMs == runner.actors().front().trafficMs,
                "historical traffic metrics remain separate from the live result");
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
        invalid = bts_editor::documentJson(document);
        invalid["actors"][0]["traffic_routing"]["intervalSeconds"] = 0;
        std::ofstream(output / "invalid-routing.json") << invalid.dump();
        rejected = false;
        try {
            static_cast<void>(bts_editor::loadDocument(output / "invalid-routing.json"));
        } catch (const std::exception&) {
            rejected = true;
        }
        require(rejected, "invalid route arbitration refused on import");
        std::cout << "Traffic collection: physical arrival, persistence and native costs passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
