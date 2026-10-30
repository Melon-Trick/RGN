#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include <rgn_editor/actors/definition.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>

#include "assertions.h"

using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
namespace {
void refusal(const std::filesystem::path& input,
             const std::filesystem::path& output,
             bool flight,
             bool reverse,
             float scale) {
    auto document = loadDocument(input);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(2, ActorDefinition{});
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        auto& actor = document.actors[i];
        const float start = (i ? 6.F : -6.F) * scale;
        const float height = flight ? 3.F : 0.F;
        actor.start = {start, 0, height};
        actor.goal = {-start, 0, height};
        actor.profile.radius = .3F * scale;
        actor.profile.height = .6F * scale;
        actor.profile.maximumSpeed = 3 * scale;
        actor.controller.arrivalRadius(.25F * scale);
        actor.controller.waypointTolerance = .25F * scale;
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = NavigationDomainSet{navigation_domains::volume};
        }
    }
    if (reverse)
        std::reverse(document.actors.begin(), document.actors.end());
    document.reservationsEnabled = true;
    document.reservationRouteCatalogEnabled = false;
    document.reservationBrakeOnConflict = true;
    document.reservationDelayStepSeconds = .05;
    document.reservationDelaySteps = 1;
    document.reservationRecovery.delayDeparture = true;
    document.reservationRecovery.cbs(
        NavigationReservationCbsSettings{}.nodes(2048).expansions(4000000).bytes(8ULL * 1024
                                                                                 * 1024));
    const auto name = std::string(flight ? "volume" : "ground")
                      + (reverse ? "-reverse-" : "-forward-") + std::to_string(scale);
    saveDocument(document, output / (name + "-scene.json"));
    Runner runner;
    require(runner.rebuild(document) && !runner.report().failed()
                && runner.reservationRecoveryBraking,
            "a refused moving schedule may first publish the configured safe braking hold");
    require(runner.reservationRecoveryAttempts == 1 && runner.reservationRecoverySuccesses == 1,
            "only the initial safe hold has been prepared");
    const auto first = runner.actors()[0].position;
    const auto second = runner.actors()[1].position;
    const bool advanced = runner.step(document);
    saveRunReport(document, runner, output / (name + "-report.json"), true);
    require(!advanced && runner.report().failed() && runner.report().stopped,
            "an unavailable automatic resume must refuse instead of silently parking forever");
    require(runner.reservationRecoveryAttempts == 2 && runner.reservationRecoverySuccesses == 1,
            "failed resume is not counted as another successful braking recovery");
    require(runner.report().agents.front().failure
                && runner.report().agents.front().failure->code.name()
                       == "reservation_recovery_failed",
            "the original native recovery refusal is visible to the caller");
    require(runner.actors()[0].position == first && runner.actors()[1].position == second
                && runner.report().steps == 0,
            "the refused transition publishes no movement");
    for (const auto& actor : runner.actors())
        require(actor.reservation
                    && actor.reservation->table
                               ->sample(actor.reservation->revision,
                                        actor.reservation->identity,
                                        runner.seconds)
                               .status
                           == ReservationStatus::success
                    && actor.reservedPoints.size() >= 2
                    && actor.reservedPoints.front().position == actor.reservedPoints.back().position
                    && actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                "previously certified stationary occupancy survives the refused resume");
    std::cout << name << ": safe hold retained, unavailable resume refused\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "plane fixture and output directory required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                for (float scale : {.5F, 1.F})
                    refusal(argv[1], output, flight, reverse, scale);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
