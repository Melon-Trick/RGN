#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/definition.h>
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
Document scene(const std::filesystem::path& input,
               bool flight,
               bool reverse,
               NavigationReservationCbsSearchAlgorithm algorithm) {
    auto document = loadDocument(input);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(2, ActorDefinition{});
    const float sign = reverse ? -1.F : 1.F, height = flight ? 3.F : 0.F;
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
        NavigationReservationCbsSettings{}
            .nodes(2048)
            .expansions(4000000)
            .bytes(8ULL * 1024 * 1024)
            .search(algorithm)
            .factor(1.25));
    return document;
}
void execute(Document document, const std::filesystem::path& folder) {
    const auto algorithm = document.reservationRecovery.cbsSettings.searchAlgorithm;
    const auto budgetMode = document.reservationRecovery.cbsSettings.budgetMode;
    const auto maximumSeconds = document.reservationRecovery.cbsSettings.maximumSeconds;
    std::filesystem::create_directories(folder);
    const auto input = folder / "scene.json";
    saveDocument(document, input);
    document = loadDocument(input);
    const auto snapshot = document.snapshot();
    require(snapshot.reservationRecovery.cbsSettings.searchAlgorithm == algorithm
                && snapshot.reservationRecovery.cbsSettings.maximumObjectiveFactor == 1.25,
            "bounded family/factor persist and reach worker snapshot");
    require(snapshot.reservationRecovery.cbsSettings.budgetMode == budgetMode
                && snapshot.reservationRecovery.cbsSettings.maximumSeconds == maximumSeconds,
            "CBS budget mode/duration persist and reach worker snapshot");
    Runner runner;
    require(runner.rebuild(document) && !runner.report().failed(), "bounded Studio build");
    std::size_t frames{};
    for (; frames < 3000 && runner.report().navigation() != RunVerdict::succeeded; ++frames)
        require(runner.step(document), "bounded Studio physical step");
    require(frames < 3000 && !runner.report().failed(), "bounded Studio goals reached");
    const auto report = folder / "report.json";
    saveRunReport(document, runner, report, true);
    nlohmann::json data;
    std::ifstream(report) >> data;
    require(data.at("reservations").at("cbs").at("search_algorithm")
                    == reservationCbsSearchCapabilities(algorithm)->key
                && data.at("reservations").at("cbs").at("maximum_objective_factor") == 1.25,
            "report states actual bounded search configuration");
    require(data.at("reservations").at("cbs").at("budget_mode")
                    == reservationCbsBudgetCapabilities(budgetMode)->key
                && data.at("reservations").at("cbs").at("maximum_seconds") == maximumSeconds,
            "report states actual CBS budget policy and duration");
    document.reservationRecovery.cbsSettings.bytes(1);
    ++document.revision;
    Runner refused;
    require(!refused.rebuild(document) || refused.report().failed(),
            "bounded Studio refuses byte quota");
    std::cout << folder.filename().string() << " bounded physical frames=" << frames << '\n';
}
void compatibility(const std::filesystem::path& input, const std::filesystem::path& output) {
    auto original = loadDocument(input);
    auto json = documentJson(original);
    auto& cbs = json["reservations"]["cbs"];
    cbs.erase("search_algorithm");
    cbs.erase("maximum_objective_factor");
    cbs.erase("budget_mode");
    cbs.erase("maximum_seconds");
    const auto legacy = output / "legacy.json";
    {
        std::ofstream file(legacy);
        file << json;
    }
    const auto loaded = loadDocument(legacy);
    require(loaded.reservationRecovery.cbsSettings.searchAlgorithm
                    == NavigationReservationCbsSearchAlgorithm::exact
                && loaded.reservationRecovery.cbsSettings.maximumObjectiveFactor == 1.,
            "legacy scene preserves exact defaults");
    require(loaded.reservationRecovery.cbsSettings.budgetMode
                == NavigationReservationCbsBudgetMode::fixed,
            "legacy scene preserves fixed resource policy");
    cbs["search_algorithm"] = "estimated_arrival"; // Retired persisted identity.
    cbs["maximum_objective_factor"] = 1.25;
    const auto retired = output / "retired.json";
    {
        std::ofstream file(retired);
        file << json;
    }
    bool rejected = false;
    try {
        static_cast<void>(loadDocument(retired));
    } catch (const std::exception&) {
        rejected = true;
    }
    require(rejected, "retired search JSON must be rejected without fallback");
    for (const auto& invalid : nlohmann::json::array({0., .99, "1.25", nullptr})) {
        cbs["search_algorithm"] = "bounded_arrival";
        cbs["maximum_objective_factor"] = invalid;
        const auto path = output / "invalid.json";
        {
            std::ofstream file(path);
            file << json;
        }
        bool invalidRejected{};
        try {
            static_cast<void>(loadDocument(path));
        } catch (const std::exception&) {
            invalidRejected = true;
        }
        require(invalidRejected, "invalid factor JSON rejected");
    }
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "scene/output required");
        const auto algorithm = NavigationReservationCbsSearchAlgorithm::boundedArrival;
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        compatibility(argv[1], output);
        for (bool flight : {false, true})
            for (bool reverse : {false, true})
                execute(scene(argv[1], flight, reverse, algorithm),
                        output
                            / (std::string(flight ? "volume" : "ground")
                               + (reverse ? "-return" : "-out")));
        for (bool flight : {false, true})
            for (bool reverse : {false, true}) {
                auto automatic = scene(argv[1], flight, reverse, algorithm);
                automatic.reservationRecovery.cbsSettings
                    .budget(NavigationReservationCbsBudgetMode::timeAndMemory)
                    .nodes(0)
                    .expansions(0)
                    .seconds(5);
                execute(std::move(automatic),
                        output
                            / (std::string(flight ? "volume" : "ground")
                               + (reverse ? "-return-automatic" : "-out-automatic")));
            }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
