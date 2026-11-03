#include <rgn/motion/avoidance/physical_avoidance_intents.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <ratio>
#include <string>
#include <utility>
#include <vector>

#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"

using namespace rgn_editor;
using editor_tests::require;
namespace {
using Clock = std::chrono::steady_clock;
struct PublishedActor {
    Vec3 position, velocity, acceleration;
    std::size_t target, legs, cycles, actions, trail;
    float wait;
    bool runnable, arrived, parked;
    std::string status;
    bool operator==(const PublishedActor&) const = default;
};
std::vector<PublishedActor> published(const Runner& runner) {
    std::vector<PublishedActor> result;
    for (const auto& a : runner.actors())
        result.push_back({a.position,
                          a.velocity,
                          a.acceleration,
                          a.targetIndex,
                          a.completedLegs,
                          a.completedCycles,
                          a.previousActions,
                          a.trail.size(),
                          a.waitRemaining,
                          a.runnable,
                          a.arrived,
                          a.parked,
                          a.status});
    return result;
}
struct Measurements {
    std::size_t pending{}, later{}, polls{};
    double submitMs{}, pollMs{}, finishMs{}, backgroundMs{};
};
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
void advance(Runner& ui, const Document& document, Measurements& metrics) {
    const auto before = published(ui);
    const auto seconds = ui.seconds;
    const auto steps = ui.report().steps;
    const auto frames = ui.timeline().frames().size();
    const auto start = Clock::now();
    require(ui.step(document), "async begin");
    metrics.submitMs = std::max(metrics.submitMs, elapsed(start));
    if (ui.intentBusy()) {
        ++metrics.pending;
        metrics.later += seconds > 0;
        const auto pending = Clock::now();
        while (ui.intentBusy()) {
            require(published(ui) == before && ui.seconds == seconds && ui.report().steps == steps
                        && ui.timeline().frames().size() == frames,
                    "pending frame must expose no body, arrival, event or timeline advance");
            require(Clock::now() - pending < std::chrono::seconds(30), "forecast deadline");
            require(ui.waitForIntentStepUntil(pending + std::chrono::seconds(30)),
                    "forecast deadline");
            require(published(ui) == before && ui.seconds == seconds && ui.report().steps == steps
                        && ui.timeline().frames().size() == frames,
                    "completion wait publishes no body, arrival, event or timeline frame");
            const auto poll = Clock::now();
            require(ui.step(document), "async completion");
            ++metrics.polls;
            auto& maximum = ui.intentBusy() ? metrics.pollMs : metrics.finishMs;
            maximum = std::max(maximum, elapsed(poll));
        }
        metrics.backgroundMs += elapsed(pending);
    }
    require(ui.seconds == seconds + Runner::timeStep && ui.report().steps == steps + 1
                && ui.timeline().frames().size() == frames + 1,
            "one request commits exactly one fixed frame");
}
void replay(const Document& document, const std::filesystem::path& output) {
    Runner synchronous, ui;
    require(synchronous.rebuild(document) && ui.rebuild(document), "replay rebuild");
    ui.asynchronousIntents(true);
    Measurements metrics;
    for (int tick = 0; tick < 18000 && synchronous.report().navigation() == RunVerdict::running;
         ++tick) {
        const bool advanced = synchronous.step(document);
        if (!advanced) {
            saveRunReport(document, synchronous, output.string() + "-sync-refused.json", false);
            std::cerr << output.filename().string() << " synchronous_refused tick=" << tick
                      << " seconds=" << synchronous.seconds << " message=" << synchronous.message
                      << '\n';
        }
        require(advanced, "synchronous reference frame");
        advance(ui, document, metrics);
        require(published(synchronous) == published(ui) && synchronous.seconds == ui.seconds,
                "worker and headless body/events must match exactly every frame");
    }
    synchronous.finishReport();
    ui.finishReport();
    saveRunReport(document, synchronous, output.string() + "-sync.json", false);
    saveRunReport(document, ui, output.string() + "-async.json", false);
    require(!ui.report().failed() && ui.report().navigation() == RunVerdict::succeeded,
            "all legs arrive and pass physical certification");
    require(metrics.pending > 0 && metrics.later > 0,
            "replay covers cold forecasts during simulation, not only initial preparation");
    std::cout << output.filename().string() << " pending=" << metrics.pending
              << " later=" << metrics.later << " polls=" << metrics.polls
              << " max_submit_ms=" << metrics.submitMs << " max_poll_ms=" << metrics.pollMs
              << " max_finish_ms=" << metrics.finishMs << " background_ms=" << metrics.backgroundMs
              << " exact_frame_equivalence=1\n";
}
void beginPending(Runner& runner, const Document& document) {
    for (int i = 0; i < 18000 && !runner.intentBusy(); ++i)
        require(runner.step(document), "reach pending frame");
    require(runner.intentBusy(), "cancellation fixture must reach pending work");
    const auto before = published(runner);
    const auto seconds = runner.seconds;
    const auto steps = runner.report().steps;
    const auto frames = runner.timeline().frames().size();
    // Readiness may already win at a past deadline. Either outcome is observational;
    // the still-owned ticket must survive until its normal finish/cancel path.
    static_cast<void>(runner.waitForIntentStepUntil(Clock::now()));
    require(runner.intentBusy() && published(runner) == before && runner.seconds == seconds
                && runner.report().steps == steps && runner.timeline().frames().size() == frames,
            "expired wait neither consumes nor publishes a pending frame");
}
void interruptions(const Document& original) {
    auto document = original;
    Runner runner;
    require(!runner.waitForIntentStepUntil(Clock::now()), "missing intent step has no completion");
    runner.asynchronousIntents(true);
    require(runner.rebuild(document), "interruption rebuild");
    beginPending(runner, document);
    Document foreign(InitialScene::empty);
    foreign.actors = document.actors;
    foreign.revision = document.revision;
    const auto publishedBeforeForeign = published(runner);
    require(!runner.step(foreign) && !runner.reset(foreign) && runner.intentBusy()
                && published(runner) == publishedBeforeForeign,
            "foreign document cannot cancel or publish the actual source's pending frame");
    require(runner.reset(document) && !runner.intentBusy() && runner.seconds == 0,
            "reset joins work before releasing source owners");
    require(!runner.waitForIntentStepUntil(Clock::now()), "reset removes the completion ticket");
    beginPending(runner, document);
    const auto before = published(runner);
    ++document.revision;
    require(!runner.step(document) && !runner.intentBusy() && published(runner) == before,
            "edited world cancels without applying stale step");
    require(runner.rebuild(document), "rebuild after stale cancellation");
    beginPending(runner, document);
    runner.cancelIntentStep();
    require(!runner.intentBusy() && !runner.step(document), "explicit cancel requires reset");
    require(runner.reset(document), "reset after cancel");
    Measurements metrics;
    advance(runner, document, metrics);
    beginPending(runner, document);
    // Destruction cancels/joins on the owner thread with a live native preparation.
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 3 && (argc != 4 || std::string(argv[3]) != "stopping"))
        return 2;
    const auto algorithm = argc == 4 ? rgn::AvoidanceForecastAlgorithm::stopping
                                     : rgn::AvoidanceForecastAlgorithm::destination;
    try {
        const std::filesystem::path scenes(argv[1]), output(argv[2]);
        std::filesystem::create_directories(output);
        auto interruptionScene = loadDocument(scenes / "avoidance-patrols.json");
        interruptionScene.avoidanceIntents.settings.forecast(algorithm);
        interruptions(interruptionScene);
        for (const auto* name : {"avoidance-patrols", "flight-swarm"})
            for (int edited = 0; edited < 2; ++edited)
                for (int reverse = 0; reverse < 2; ++reverse) {
                    auto document = loadDocument(scenes / (std::string(name) + ".json"));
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
                    document.avoidanceIntents.settings.forecast(algorithm);
                    replay(document,
                           output
                               / (std::string(name) + "-" + std::to_string(edited) + "-"
                                  + std::to_string(reverse) + "-"
                                  + std::to_string(static_cast<unsigned>(algorithm))));
                }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
