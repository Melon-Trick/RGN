#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene_json.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "assertions.h"

using namespace beyond_the_stars;
using namespace bts_editor;
using editor_tests::require;
namespace {
void scenario(const std::filesystem::path& input,
              const std::filesystem::path& output,
              bool flight,
              bool reverse) {
    auto document = loadDocument(input);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(2, ActorDefinition{});
    const float sign = reverse ? -1.F : 1.F;
    const float height = flight ? 3.F : 0.F;
    document.actors[0].start = {-6 * sign, 0, height};
    document.actors[0].goal = {6 * sign, 0, height};
    document.actors[1].start = {0, -6 * sign, height};
    document.actors[1].goal = {0, 6 * sign, height};
    for (auto& actor : document.actors) {
        actor.profile.radius = .2F;
        actor.profile.height = .4F;
        actor.profile.maximumSpeed = 3;
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = NavigationDomainSet{navigation_domains::volume};
        }
    }
    document.reservationsEnabled = true;
    document.reservationBrakeOnConflict = false;
    document.reservationDelaySteps = 128;
    document.reservationRecovery.steps(3000).hold(2).delay().orders(1).cbs(
        NavigationReservationCbsSettings{}.nodes(2048).expansions(4000000).bytes(8ULL * 1024
                                                                                 * 1024));
    const auto name = std::string(flight ? "volume" : "ground") + (reverse ? "-return" : "-out");
    const auto scene = output / (name + "-scene.json");
    saveDocument(document, scene);
    document = loadDocument(scene);
    const auto snapshot = document.snapshot();
    require(snapshot.reservationRecovery.algorithm == NavigationReservationAlgorithm::cbs
                && snapshot.reservationRecovery.cbsSettings.maximumNodes == 2048
                && snapshot.reservationRecovery.cbsSettings.maximumExpansions == 4000000
                && snapshot.reservationRecovery.cbsSettings.maximumBytes == 8ULL * 1024 * 1024,
            "CBS mode and all quotas persist through scene and worker snapshot");
    Runner runner;
    require(runner.rebuild(document) && !runner.report().failed(), "CBS Studio group build");
    require(runner.reservationRecoveryAttempts == 1 && runner.reservationRecoverySuccesses == 1,
            "CBS initializes a complete group even with one priority order");
    std::size_t steps{};
    for (; steps < 3000 && runner.report().navigation() != RunVerdict::succeeded; ++steps)
        require(runner.step(document), "CBS Studio physically executes prepared schedules");
    require(steps < 3000 && !runner.report().failed(), "CBS Studio reaches both goals");
    const auto report = output / (name + "-report.json");
    saveRunReport(document, runner, report, true);
    nlohmann::json data;
    std::ifstream(report) >> data;
    require(data.at("reservations").at("algorithm") == "cbs"
                && data.at("reservations").at("cbs").at("maximum_nodes") == 2048,
            "report states the actual CBS configuration");
    document.reservationRecovery.cbsSettings.bytes(1);
    ++document.revision;
    Runner refused;
    require(!refused.rebuild(document) || refused.report().failed(),
            "CBS memory quota refuses initialization");
    std::cout << name << ": " << steps << " physical CBS frames\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "scene and output directory required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                scenario(argv[1], output, flight, reverse);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
