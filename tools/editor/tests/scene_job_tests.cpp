#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <utility>

#include <bts_editor/document.h>
#include <bts_editor/run_execution.h>
#include <bts_editor/run_report.h>
#include <bts_editor/scene_job.h>

#include "assertions.h"
using namespace bts_editor;
using editor_tests::require;
namespace {
PreparedScene wait(SceneJob& job) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
    while (std::chrono::steady_clock::now() < deadline) {
        if (auto result = job.poll())
            return std::move(*result);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    throw std::runtime_error("scene job timeout");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "scene job output directory");
        const std::filesystem::path output = argv[1];
        std::filesystem::create_directories(output);
        Document scene(InitialScene::empty);
        SceneJob job;
        require(job.build(scene), "submit real async Ground build");
        require(!job.build(scene), "one job at a time");
        ++scene.revision;
        auto result = wait(job);
        require(result.runner && result.error.empty() && !result.imported,
                "successful worker build");
        require(result.revision != scene.revision && !result.runner->current(scene),
                "edited scene must reject stale result");
        const auto path = output / "scene.json";
        saveDocument(scene, path);
        require(job.import(path, scene.revision), "submit import");
        result = wait(job);
        require(result.imported && result.runner && result.runner->current(*result.imported),
                "import prepares matching scene and runner");
        require(result.imported->revision == scene.revision + 1, "import uses new revision");
        require(job.import(output / "missing.json", scene.revision), "missing file submitted");
        result = wait(job);
        require(!result.error.empty() && !result.runner && !result.imported,
                "failed import cannot replace live data");
        auto refused = scene.snapshot();
        refused.ground.maximumCellCount = 1;
        saveDocument(refused, output / "refused.json");
        require(job.import(output / "refused.json", scene.revision),
                "submit valid scene with refused navigation");
        result = wait(job);
        require(result.imported && result.runner && !result.error.empty()
                    && result.runner->report().failed()
                    && result.runner->reportCurrent(*result.imported),
                "a valid terrain remains editable with its failed navigation report");
        require(job.build(scene), "retry after failure");
        require(wait(job).runner != nullptr, "retry succeeds");
        RunReport report;
        report.agents.resize(1);
        report.agents.front().navigation = RunVerdict::running;
        report.agents.front().failure = RunFailure{"terrain_collision", "collision", 1, 0, {}, 0};
        require(report.navigation() == RunVerdict::failed,
                "body failures must not be reported as incomplete navigation");
        Runner runner;
        scene.actors.push_back({});
        scene.actors.front().start = {-8, 0, 0};
        scene.actors.front().goal = {8, 0, 0};
        ++scene.revision;
        require(runner.rebuild(scene), "fixed-step run rebuild");
        RunExecution execution(2);
        while (execution.advance(runner, scene)) {}
        const auto steps = runner.report().steps;
        require(steps == 2 && !execution.advance(runner, scene) && runner.report().steps == steps,
                "completed batch cannot advance beyond its budget");
        std::cout << "async import/build, isolation, stale revision, failure and retry passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
