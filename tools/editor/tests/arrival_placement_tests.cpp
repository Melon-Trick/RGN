#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"
using namespace rgn_editor;
using editor_tests::require;
namespace {
Document fixture(const std::filesystem::path& path) {
    auto document = loadDocument(path);
    document.ground.maximumInspectionCells = 0;
    document.inspection.capacity(2048);
    document.actors.assign(4, ActorDefinition{});
    for (std::size_t i = 0; i < document.actors.size(); ++i) {
        auto& actor = document.actors[i];
        actor.start = {-8, -6 + 4 * static_cast<float>(i), 0};
        actor.goal = {6, 0, 0};
        actor.profile.radius = .25F;
        actor.profile.height = .5F;
        actor.controller.arrivalRadius(3);
        actor.controller.waypointTolerance = .2F;
    }
    return document;
}
void persistence(Document& document, const std::filesystem::path& output) {
    const auto defaults = document.arrivalPlacement;
    require(!defaults.enabled && !defaults.allowRestedRetarget && !defaults.allowStationaryGuidance
                && defaults.guidancePairChecks
                    == rgn::configuration::defaults::runtime::arrivalPlacement::guidancePairChecks
                && defaults.valid()
                && defaults.maximumOptions
                       == rgn::configuration::defaults::runtime::arrivalPlacement::maximumOptions,
            "omission preserves schema-owned disabled placement");
    auto& policy = document.arrivalPlacement;
    policy.enabled = true;
    policy.allowRestedRetarget = true;
    policy.allowStationaryGuidance = true;
    policy.guidancePairChecks = 12345;
    policy.algorithm = rgn::NavigationArrivalPlacementAlgorithm::minimumCostPerimeter;
    policy.option = 2;
    policy.maximumOptions = 7;
    policy.margin = .08F;
    policy.maximumAgents = 12;
    policy.maximumPreparationBytes = 131072;
    const auto json = documentJson(document).at("arrival_placement");
    require(documentJson(document.snapshot()).at("arrival_placement") == json,
            "worker snapshot preserves all selected placement controls");
    saveDocument(document, output / "selected.json");
    require(documentJson(loadDocument(output / "selected.json")).at("arrival_placement") == json,
            "JSON round trip preserves explicit user placement controls");
    auto omitted = documentJson(document);
    omitted.erase("arrival_placement");
    std::ofstream(output / "omitted.json") << omitted.dump();
    require(!loadDocument(output / "omitted.json").arrivalPlacement.enabled,
            "legacy omission never enables placement");
    auto legacy = documentJson(document);
    legacy["arrival_placement"].erase("allow_rested_retarget");
    legacy["arrival_placement"].erase("allow_stationary_guidance");
    legacy["arrival_placement"].erase("guidance_pair_checks");
    std::ofstream(output / "legacy-placement.json") << legacy.dump();
    require(!loadDocument(output / "legacy-placement.json").arrivalPlacement.allowRestedRetarget,
            "legacy enabled placement never grants runtime endpoint replacement");
    require(!loadDocument(output / "legacy-placement.json").arrivalPlacement.allowStationaryGuidance,
            "legacy enabled placement never grants runtime stationary recovery");
    auto orphaned = documentJson(document);
    orphaned["arrival_placement"]["enabled"] = false;
    std::ofstream(output / "orphaned-permission.json") << orphaned.dump();
    bool denied{};
    try {
        static_cast<void>(loadDocument(output / "orphaned-permission.json"));
    } catch (const std::exception&) {
        denied = true;
    }
    require(denied, "runtime grant requires generated startup subsets");
    for (const auto* field :
         {"option", "maximum_options", "maximum_agents", "maximum_preparation_bytes", "guidance_pair_checks"}) {
        auto invalid = documentJson(document);
        invalid["arrival_placement"][field] = -1;
        std::ofstream(output / "invalid.json") << invalid.dump();
        bool refused{};
        try {
            static_cast<void>(loadDocument(output / "invalid.json"));
        } catch (const std::exception&) {
            refused = true;
        }
        require(refused, "negative persisted placement controls are refused");
    }
    policy = defaults;
}
std::size_t preparation(Document& document) {
    std::size_t footprint{};
    Runner original;
    require(original.rebuild(document) && !original.arrivalPlacement.applied,
            "disabled placement preserves the ordinary planner");
    document.arrivalPlacement.enabled = true;
    for (bool reverse : {false, true}) {
        if (reverse)
            std::reverse(document.actors.begin(), document.actors.end());
        const auto requested = documentJson(document).at("actors");
        Runner runner;
        require(runner.rebuild(document) && runner.arrivalPlacement.applied
                    && runner.arrivalPlacement.preparedRoutes == document.actors.size(),
                "explicit placement prepares and publishes the whole cohort");
        require(documentJson(document).at("actors") == requested,
                "placement leaves requested goals and public controller settings unchanged");
        for (std::size_t i = 0; i < runner.actors().size(); ++i) {
            const auto& state = runner.actors()[i];
            const auto& definition = document.actors[i];
            require(
                state.arrivalSubset && state.targets.front() == definition.goal
                    && state.executionGoal() == state.arrivalSubset->position
                    && state.controller.motionPlan()->path().points.back().position
                           == state.arrivalSubset->position
                    && rgn::distance(state.arrivalSubset->position, definition.goal)
                               + state.arrivalSubset->tolerance
                           <= definition.controller.effectiveArrivalTolerance(),
                "new route and execution precision remain inside the original requested region");
        }
        footprint = runner.arrivalPlacement.preparationBytes;
        require(runner.arrivalPlacement.preparationBytes
                    <= document.arrivalPlacement.maximumPreparationBytes,
                "staging records and retained paths stay inside the selected allowance");
    }
    return footprint;
}
void refusals(Document& document, std::size_t footprint) {
    auto unavailable = document.snapshot();
    unavailable.actors.back().controller.arrivalRadius(.1F);
    Runner partial;
    require(!partial.rebuild(unavailable) && !partial.arrivalPlacement.applied
                && partial.arrivalPlacement.preparedRoutes == 0
                && partial.arrivalPlacement.status == rgn::PathStatus::noPath,
            "the complete geometric group is admitted before any fine route query");
    require(std::ranges::none_of(partial.actors(),
                                 [](const auto& actor) { return actor.arrivalSubset.has_value(); }),
            "all original controllers remain on rejected placement");
    for (bool bytes : {false, true}) {
        auto limited = document.snapshot();
        if (bytes)
            limited.arrivalPlacement.maximumPreparationBytes = 1;
        else
            limited.arrivalPlacement.maximumAgents = 1;
        Runner runner;
        require(!runner.rebuild(limited)
                    && runner.arrivalPlacement.status == rgn::PathStatus::budgetExceeded
                    && !runner.arrivalPlacement.applied,
                "explicit actor/memory limits refuse without movement or fallback");
    }
    auto limitedPaths = document.snapshot();
    limitedPaths.arrivalPlacement.maximumPreparationBytes = footprint - 1;
    Runner exhausted;
    require(!exhausted.rebuild(limitedPaths) && exhausted.arrivalPlacement.preparedRoutes > 0
                && exhausted.arrivalPlacement.status == rgn::PathStatus::budgetExceeded
                && !exhausted.arrivalPlacement.applied,
            "one byte below the measured staging footprint refuses before any publication");
    require(std::ranges::none_of(exhausted.actors(),
                                 [](const auto& actor) { return actor.arrivalSubset.has_value(); }),
            "a route prefix prepared before quota refusal is never partially published");
    for (const auto* mode : {"reservations", "formation", "traffic"}) {
        auto combined = document.snapshot();
        const std::string selected(mode);
        combined.reservationsEnabled = selected == "reservations";
        combined.formation.enabled = selected == "formation";
        combined.trafficEnabled = selected == "traffic";
        Runner incompatible;
        require(!incompatible.rebuild(combined)
                    && incompatible.arrivalPlacement.status == rgn::PathStatus::invalidRequest
                    && !incompatible.arrivalPlacement.applied,
                "incompatible orchestration modes are refused before group publication");
    }
    auto repeated = document.snapshot();
    repeated.actors.front().behavior.kind = BehaviorKind::pingPong;
    Runner unsupported;
    require(!unsupported.rebuild(repeated)
                && unsupported.arrivalPlacement.status == rgn::PathStatus::invalidRequest,
            "repeated programs have an explicit unsupported result");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "plane fixture and output directory required");
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        auto document = fixture(argv[1]);
        persistence(document, output);
        for (const auto algorithm :
             {rgn::NavigationArrivalPlacementAlgorithm::tangentGrid,
              rgn::NavigationArrivalPlacementAlgorithm::minimumCostPerimeter}) {
            auto selected = document.snapshot();
            selected.arrivalPlacement.algorithm = algorithm;
            const auto footprint = preparation(selected);
            refusals(selected, footprint);
        }
        std::cout << "Reactive arrival placement: persistence, ownership, projections and atomic "
                     "refusals passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
