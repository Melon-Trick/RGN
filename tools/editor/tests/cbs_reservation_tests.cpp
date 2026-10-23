#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"

using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
namespace {
void verifyInitialHold(const ActorState& actor, Vec3 initialPosition) {
    require(actor.position == initialPosition && actor.reservation
                && actor.reservedPoints.size() == 2,
            "refused catalog keeps the initial stationary authority");
    const auto& execution = *actor.reservation;
    const auto center = actor.position + execution.centerOffset;
    const auto& points = actor.reservedPoints;
    require(points.front().position == center && points.back().position == center,
            "refused catalog keeps the original wait geometry");
    for (const auto seconds : {points.front().seconds,
                               (points.front().seconds + points.back().seconds) / 2,
                               points.back().seconds}) {
        const auto sample =
            execution.table->sample(execution.revision, execution.identity, seconds);
        require(sample.status == ReservationStatus::success && sample.position == center
                    && sample.velocity == Vec3{},
                "refused catalog leaves the published stationary reservation intact");
    }
}
void catalogWorkspaceRefusals(const Document& source, const Runner& accepted) {
    const auto peak = accepted.reservationCatalog.peakRetainedPreparationBytes;
    require(peak > 4, "successful catalog exposes a nontrivial preparation peak");
    std::size_t partial{};
    for (const bool shared : {false, true}) {
        const auto ledger = shared ? std::make_shared<RetainedMemoryBudget>(
                                         source.reservationRouteCatalog.maximumBytes)
                                   : nullptr;
        auto document = source;
        document.reservationRecovery.cbsSettings.memory(ledger);
        for (const auto bytes : {std::size_t{1}, peak / 4, peak / 2, peak / 4 * 3}) {
            document.reservationRouteCatalog.bytes(bytes);
            ++document.revision;
            Runner refused;
            const bool built = refused.rebuild(document);
            require((!built || refused.report().failed())
                        && refused.reservationCatalog.catalog.recovery.status
                               == PathStatus::budgetExceeded
                        && refused.reservationRecoverySuccesses == 0
                        && refused.reservationCatalog.catalog.recovery.schedules.empty()
                        && refused.reservationCatalog.catalog.selectedRoutes.empty(),
                    "catalog workspace refusal never publishes a subset");
            partial += static_cast<std::size_t>(refused.reservationCatalog.preparedRoutes > 0);
            for (std::size_t index = 0; index < refused.actors().size(); ++index)
                verifyInitialHold(refused.actors()[index], accepted.actors()[index].position);
            require(!ledger || ledger->used() == 0,
                    "catalog releases shared leases before returning a refusal");
        }
    }
    require(partial > 0, "workspace refusals include privately prepared alternatives");
}
void completeBaseCohort(const std::filesystem::path& input,
                        const std::filesystem::path& output,
                        bool flight,
                        bool reverse,
                        float scale) {
    auto document = loadDocument(input);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(3, ActorDefinition{});
    document.reservationsEnabled = document.reservationRouteCatalogEnabled = true;
    document.reservationBrakeOnConflict = false;
    document.reservationRouteCatalog.routes(1).radius(1).bytes(64ULL * 1024 * 1024);
    document.reservationRecovery.steps(3000).points(65536).hold(2).delay().orders(1).cbs();
    for (std::size_t index = 0; index < document.actors.size(); ++index) {
        auto& actor = document.actors[index];
        const auto identity = reverse ? document.actors.size() - index - 1 : index;
        const float y = (static_cast<float>(identity) - 1) * 6;
        const float sign = reverse ? -1.F : 1.F;
        actor.start = {-3 * scale * sign, y, flight ? 3.F : 0.F};
        actor.goal = {3 * scale * sign, y, flight ? 3.F : 0.F};
        actor.profile.maximumSpeed = 2 * scale;
        if (flight) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = NavigationDomainSet{navigation_domains::volume};
        }
    }
    Runner baseline;
    require(baseline.rebuild(document) && !baseline.report().failed(),
            "complete base-only Studio cohort");
    const auto mandatoryPoints = baseline.reservationCatalog.preparation.suppliedPoints;
    require(mandatoryPoints > 3 && baseline.reservationCatalog.preparation.preparedAgents == 3
                && !baseline.reservationCatalog.preparation.pointLimited,
            "mandatory-only receipt describes the complete supplied cohort");
    document.reservationRouteCatalog.routes(4);
    document.reservationRecovery.points(mandatoryPoints);
    ++document.revision;
    const auto name = std::string(flight ? "cohort-volume-" : "cohort-ground-")
                      + (reverse ? "reverse-" : "forward-") + std::to_string(scale);
    saveDocument(document, output / (name + "-scene.json"));
    Runner limited;
    require(limited.rebuild(document) && !limited.report().failed(),
            "optional routes cannot starve Studio bases");
    const auto& receipt = limited.reservationCatalog;
    require(receipt.preparedRoutes == 3 && receipt.preparation.preparedAgents == 3
                && receipt.preparation.suppliedPoints == mandatoryPoints
                && receipt.preparation.pointLimited,
            "Studio reports a point-limited complete base cohort");
    for (std::size_t index = 0; index < document.actors.size(); ++index) {
        const auto& expected = baseline.actors()[index].reservedPoints;
        const auto& actual = limited.actors()[index].reservedPoints;
        require(expected.size() == actual.size(),
                "grouped selected owner retains the forecast length");
        for (std::size_t point = 0; point < expected.size(); ++point)
            require(expected[point].position == actual[point].position
                        && expected[point].seconds == actual[point].seconds,
                    "base-first acquisition preserves mandatory physical samples");
    }
    auto shortDocument = document;
    shortDocument.reservationRecovery.points(mandatoryPoints - 1);
    ++shortDocument.revision;
    Runner refused;
    require((!refused.rebuild(shortDocument) || refused.report().failed())
                && refused.reservationCatalog.catalog.recovery.status == PathStatus::budgetExceeded
                && refused.reservationRecoverySuccesses == 0,
            "missing mandatory point refuses the whole Studio cohort");
    for (std::size_t index = 0; index < document.actors.size(); ++index)
        verifyInitialHold(refused.actors()[index], baseline.actors()[index].position);
    std::size_t steps{};
    for (; steps < 3000 && limited.report().navigation() != RunVerdict::succeeded; ++steps)
        require(limited.step(document),
                "limited base cohort executes its admitted native schedules");
    require(steps < 3000 && !limited.report().failed(), "limited complete Studio cohort arrives");
    const auto report = output / (name + "-report.json");
    saveRunReport(document, limited, report, true);
    nlohmann::json data;
    std::ifstream(report) >> data;
    const auto& exported = data.at("reservations").at("catalog_result");
    require(exported.at("prepared_agents") == 3 && exported.at("supplied_points") == mandatoryPoints
                && exported.at("point_limited") == true,
            "report transports the native finite-catalog receipt");
}
void scenario(const std::filesystem::path& input,
              const std::filesystem::path& output,
              bool flight,
              bool reverse,
              bool catalog) {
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
    // The open Ground polygon has only one provider route. A real obstacle creates
    // distinct left/right corridors instead of counting equivalent forecasts as alternatives.
    if (catalog && !flight)
        document.addObject(makeObject(ObjectKind::box, {0, 0, 1}));
    document.reservationRouteCatalogEnabled = catalog;
    document.reservationRouteCatalog.routes(4).radius(1).bytes(64ULL * 1024 * 1024);
    document.reservationsEnabled = true;
    document.reservationBrakeOnConflict = false;
    document.reservationDelaySteps = 128;
    document.reservationRecovery.steps(3000).hold(2).delay().orders(1).cbs(
        NavigationReservationCbsSettings{}.nodes(2048).expansions(4000000).bytes(8ULL * 1024
                                                                                 * 1024));
    const auto name = std::string(flight ? "volume" : "ground") + (reverse ? "-return" : "-out")
                      + (catalog ? "-catalog" : "");
    const auto scene = output / (name + "-scene.json");
    saveDocument(document, scene);
    document = loadDocument(scene);
    const auto snapshot = document.snapshot();
    require(snapshot.reservationRecovery.algorithm == NavigationReservationAlgorithm::cbs
                && snapshot.reservationRecovery.cbsSettings.maximumNodes == 2048
                && snapshot.reservationRecovery.cbsSettings.maximumExpansions == 4000000
                && snapshot.reservationRecovery.cbsSettings.maximumBytes == 8ULL * 1024 * 1024,
            "CBS mode and all quotas persist through scene and worker snapshot");
    require(snapshot.reservationRouteCatalogEnabled == catalog
                && snapshot.reservationRouteCatalog.maximumRoutes == 4
                && snapshot.reservationRouteCatalog.exclusionRadius == 1,
            "catalog mode and generation settings persist");
    Runner runner;
    const bool built = runner.rebuild(document);
    if (!built || runner.report().failed())
        std::cerr << name << " message=" << runner.message << " status="
                  << static_cast<int>(runner.reservationCatalog.catalog.recovery.status)
                  << " failed=" << runner.reservationCatalog.catalog.recovery.failedAgent
                  << " queries=" << runner.reservationCatalog.fineQueries
                  << " prepared=" << runner.reservationCatalog.preparedRoutes
                  << " admissions=" << runner.reservationCatalog.catalog.metrics.highLevelAdmissions
                  << " expansions=" << runner.reservationCatalog.catalog.metrics.expansions
                  << " bytes=" << runner.reservationCatalog.catalog.metrics.peakAdmittedBytes
                  << '\n';
    require(built && !runner.report().failed(), "CBS Studio group build");
    if (catalog)
        require(runner.reservationCatalog.fineQueries == 8
                    && runner.reservationCatalog.preparedRoutes > 2
                    && runner.reservationCatalog.catalog.selectedRoutes.size() == 2,
                "Studio selects native profile-aware alternatives");
    require(runner.reservationRecoveryAttempts == 1 && runner.reservationRecoverySuccesses == 1,
            "CBS initializes a complete group even with one priority order");
    if (catalog)
        catalogWorkspaceRefusals(document, runner);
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
        auto subsetDocument = loadDocument(argv[1]);
        subsetDocument.reservationRouteCatalogEnabled = true;
        subsetDocument.reservationRouteCatalog.strategy(
            NavigationReservationRouteAlgorithm::arrivalSubregions);
        const auto subsetScene = output / "arrival-subregions-roundtrip.json";
        saveDocument(subsetDocument, subsetScene);
        const auto subsetSnapshot = loadDocument(subsetScene).snapshot();
        require(subsetSnapshot.reservationRouteCatalog.algorithm
                    == NavigationReservationRouteAlgorithm::arrivalSubregions,
                "arrival subset identity persists through save/load and worker snapshot");
        for (const float scale : {.5F, 1.F, 2.F})
            for (const bool flight : {false, true})
                for (const bool reverse : {false, true})
                    completeBaseCohort(argv[1], output, flight, reverse, scale);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                for (bool catalog : {false, true})
                    scenario(argv[1], output, flight, reverse, catalog);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
