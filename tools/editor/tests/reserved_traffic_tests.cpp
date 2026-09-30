#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/run_execution.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>
#include <bts_editor/geometry/scene_object.h>

#include "assertions.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "bts_editor/reporting/run_report.h"

using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;
namespace {
void scenario(const std::filesystem::path& input,
              const std::filesystem::path& output,
              bool flight,
              bool reverse,
              bool edited) {
    auto document = loadDocument(input);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.voxelSize = .5F;
    document.actors.assign(2, ActorDefinition{});
    const float sign = reverse ? -1.F : 1.F;
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        auto& actor = document.actors[i];
        actor.start = {-7 * sign, i ? 3.F : -3.F, flight ? 3.F : 0.F};
        actor.goal = {7 * sign, actor.start.y, actor.start.z};
        actor.profile.radius = .2F;
        actor.profile.height = .4F;
        actor.profile.maximumSpeed = 3;
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = NavigationDomainSet{navigation_domains::volume};
        }
    }
    if (edited) {
        auto obstacle = makeObject(ObjectKind::box, {0, 0, 0});
        obstacle.transform[0] = 2;
        obstacle.transform[5] = 2;
        obstacle.transform[10] = 6;
        document.addObject(obstacle);
    }
    document.reservationsEnabled = true;
    document.reservationRecovery.steps(3000).points(15000).delay().orders(2);
    document.trafficEnabled = true;
    document.trafficSettings.blend(1).hysteresis(0);
    document.groupTraffic.interval(.5).gain(100000, 1).prediction(Runner::timeStep, 3000);
    const auto key = std::string(flight ? "flight" : "ground") + (reverse ? "-reverse" : "-forward")
                     + (edited ? "-edited" : "-initial");
    const auto path = output / (key + ".json");
    saveDocument(document, path);
    document = loadDocument(path);
    require(document.snapshot().groupTraffic.minimumGainSeconds == 100000,
            "collective settings persist and survive worker snapshots");
    Runner probe;
    require(probe.rebuild(document), "bounded GUI run builds");
    probe.asynchronousTraffic(true);
    document.groupTraffic.automatic();
    RunExecution oneStep(1);
    while (oneStep.advance(probe, document)) {
        if (probe.trafficBusy())
            require(probe.finishReservedTraffic(document, true),
                    "bounded run waits for its worker");
    }
    require(probe.report().steps == 1 && probe.seconds == static_cast<double>(Runner::timeStep),
            "waiting for a forecast must not consume a requested simulation step");
    document.groupTraffic.automatic(false);
    Runner synchronous, asynchronous;
    require(synchronous.rebuild(document) && asynchronous.rebuild(document), "both runners build");
    const auto initial = synchronous.actors()[0].position;
    require(synchronous.reconsiderReservedTraffic(document), "synchronous group comparison");
    require(asynchronous.reconsiderReservedTraffic(document, true) && asynchronous.trafficBusy(),
            "worker group comparison launched");
    require(asynchronous.seconds == 0 && asynchronous.actors()[0].position == initial,
            "worker does not advance observations or simulation time");
    require(asynchronous.finishReservedTraffic(document, true), "worker completes");
    const auto& first = synchronous.actors()[0].trafficResult;
    const auto& second = asynchronous.actors()[0].trafficResult;
    require(first.decision == NavigationTrafficDecision::retained
                && first.status == PathStatus::success,
            "native group schedules certified and hysteresis retained");
    require(first.decision == second.decision && first.status == second.status
                && first.currentSeconds == second.currentSeconds
                && first.candidateSeconds == second.candidateSeconds
                && first.forecastSteps == second.forecastSteps,
            "GUI worker and headless execute the exact same comparison");
    require(!asynchronous.reconsiderReservedTraffic(document), "manual calls respect interval");
    document.groupTraffic.automatic();
    asynchronous.asynchronousTraffic(true);
    for (int step = 0; step < 1800 && synchronous.report().navigation() != RunVerdict::succeeded;
         ++step) {
        require(synchronous.step(document) && asynchronous.step(document), "both runners execute");
        if (asynchronous.trafficBusy()) {
            require(asynchronous.finishReservedTraffic(document, true),
                    "automatic worker completes");
            require(asynchronous.step(document), "automatic worker resumes the same fixed step");
        }
        for (std::size_t i = 0; i < document.actors.size(); ++i)
            require(synchronous.actors()[i].position == asynchronous.actors()[i].position,
                    "physical movement parity after collective comparison");
    }
    saveRunReport(document, synchronous, output / (key + "-report.json"), true);
    require(synchronous.report().navigation() == RunVerdict::succeeded
                && !synchronous.report().failed(),
            "reserved group physically arrives without collisions");
    // The last automatic comparison may still impose its interval; finish stationary ticks
    // with automation disabled before requesting the revision-rejection probe.
    document.groupTraffic.automatic(false);
    for (int i = 0; i < 40; ++i)
        require(asynchronous.step(document), "stationary clock advances");
    require(asynchronous.reconsiderReservedTraffic(document, true), "stationary group worker");
    ++document.revision;
    const auto checks = asynchronous.actors()[0].trafficChecks;
    require(asynchronous.finishReservedTraffic(document, true)
                && asynchronous.actors()[0].trafficChecks == checks,
            "edited document discards worker results without touching live diagnostics or routes");
    std::cout << key << " passed\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "scene and output directory required");
        std::filesystem::create_directories(argv[2]);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                for (bool edited : {false, true})
                    scenario(argv[1], argv[2], flight, reverse, edited);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
