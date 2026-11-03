#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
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
    require(
        !defaults.enabled && !defaults.allowRestedRetarget && !defaults.allowStationaryGuidance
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
    auto independent = documentJson(document);
    auto explicitModes = independent;
    explicitModes["arrival_placement"]["guidance_prediction_modes"] = {1, 0};
    std::ofstream(output / "ordered-guidance.json") << explicitModes.dump();
    require(documentJson(loadDocument(output / "ordered-guidance.json"))
                    .at("arrival_placement")
                    .value("guidance_prediction_modes", nlohmann::json())
                == explicitModes.at("arrival_placement").at("guidance_prediction_modes"),
            "explicit ordered guidance modes survive the owning scene codec");
    require(documentJson(loadDocument(output / "ordered-guidance.json")).at("editor_schema")
                == editorSceneSchemaVersion,
            "canonical scene schema prevents older readers from ignoring the mode grant");
    for (const auto& invalid : {nlohmann::json::array(),
                                nlohmann::json::array({99}),
                                nlohmann::json::array({true}),
                                nlohmann::json::array({.5}),
                                nlohmann::json::array({4294967296ULL}),
                                nlohmann::json("tracking")}) {
        auto malformed = explicitModes;
        malformed["arrival_placement"]["guidance_prediction_modes"] = invalid;
        std::ofstream(output / "invalid-modes.json") << malformed.dump();
        bool rejected{};
        try {
            static_cast<void>(loadDocument(output / "invalid-modes.json"));
        } catch (const std::exception&) {
            rejected = true;
        }
        require(rejected, "unknown, empty or malformed explicit prediction grants are refused");
    }
    explicitModes["arrival_placement"]["allow_stationary_guidance"] = false;
    std::ofstream(output / "orphaned-modes.json") << explicitModes.dump();
    bool modesDenied{};
    try {
        static_cast<void>(loadDocument(output / "orphaned-modes.json"));
    } catch (const std::exception&) {
        modesDenied = true;
    }
    require(modesDenied, "prediction modes never silently grant stationary guidance");
    explicitModes["arrival_placement"]["allow_stationary_guidance"] = true;
    explicitModes["arrival_placement"]["guidance_prediction_modes"] = nullptr;
    std::ofstream(output / "omitted-modes.json") << explicitModes.dump();
    require(!documentJson(loadDocument(output / "omitted-modes.json"))
                 .at("arrival_placement")
                 .contains("guidance_prediction_modes"),
            "null removes the grant without authorizing an implicit list");
    independent["actors"][0]["incremental"]["useFineGraph"] = true;
    auto routing = independent["actors"][0]["incremental"];
    routing["useFineGraph"] = false;
    routing["maximumNodes"] = 31;
    routing["maximumPortals"] = 97;
    routing["maximumExpansions"] = 101;
    routing["algorithm"] = 2;
    routing["computeBackend"] = 1;
    independent["arrival_placement"]["guidance_routing"] = routing;
    independent["arrival_placement"]["guidance_visibility"] = "deferred";
    std::ofstream(output / "independent-guidance.json") << independent.dump();
    auto decoded = loadDocument(output / "independent-guidance.json");
    auto encoded = documentJson(decoded);
    require(encoded.at("arrival_placement").contains("guidance_routing"),
            "independent guidance routing must survive persistence");
    require(decoded.arrivalPlacement.guidanceVisibilityPolicy
                    == rgn::StationaryVisibilityPolicy::deferred
                && encoded.at("arrival_placement").at("guidance_visibility") == "deferred",
            "explicit visibility choice survives scene persistence and worker snapshots");
    require(encoded.at("arrival_placement").at("guidance_routing") == routing
                && decoded.actors.front().incremental.useFineGraph
                && encoded.at("actors").at(0).at("incremental")
                       == independent.at("actors").at(0).at("incremental")
                && documentJson(decoded.snapshot()).at("arrival_placement")
                       == encoded.at("arrival_placement"),
            "guidance owns its routing while provider choices and worker snapshots persist");
    for (const auto* field : {"maximumNodes", "maximumPortals", "maximumExpansions"}) {
        for (const auto& invalid : {nlohmann::json(-1), nlohmann::json(.5), nlohmann::json(true)}) {
            auto malformed = independent;
            malformed["arrival_placement"]["guidance_routing"][field] = invalid;
            std::ofstream(output / "invalid-guidance.json") << malformed.dump();
            bool rejected{};
            try {
                static_cast<void>(loadDocument(output / "invalid-guidance.json"));
            } catch (const std::exception&) {
                rejected = true;
            }
            require(rejected, "guide budgets reject negative, fractional and boolean counts");
        }
    }
    independent["arrival_placement"]["guidance_routing"] = nullptr;
    std::ofstream(output / "inherited-guidance.json") << independent.dump();
    require(!documentJson(loadDocument(output / "inherited-guidance.json"))
                 .at("arrival_placement")
                 .contains("guidance_routing"),
            "explicit null restores actor-routing inheritance");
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
    require(
        !loadDocument(output / "legacy-placement.json").arrivalPlacement.allowStationaryGuidance,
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
    for (const auto* field : {"option",
                              "maximum_options",
                              "maximum_agents",
                              "maximum_preparation_bytes",
                              "guidance_pair_checks"}) {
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
            require(state.route.path.corridor.empty() && state.route.path.corridor.capacity() == 0
                        && !state.controller.motionPlan()->path().corridor.empty(),
                    "observation releases redundant samples; execution retains the complete path");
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
struct ReservationCase {
    rgn::NavigationReservationAlgorithm algorithm;
    rgn::NavigationReservationCbsSearchAlgorithm search;
    double factor;
    const char* name;
    bool catalog{};
};
constexpr std::array reservationCases{
    ReservationCase{rgn::NavigationReservationAlgorithm::priority,
                    rgn::NavigationReservationCbsSearchAlgorithm::exact,
                    1,
                    "priority"},
    ReservationCase{rgn::NavigationReservationAlgorithm::cbs,
                    rgn::NavigationReservationCbsSearchAlgorithm::exact,
                    1,
                    "exact"},
    ReservationCase{rgn::NavigationReservationAlgorithm::cbs,
                    rgn::NavigationReservationCbsSearchAlgorithm::boundedArrival,
                    1.25,
                    "bounded"},
    ReservationCase{rgn::NavigationReservationAlgorithm::cbs,
                    rgn::NavigationReservationCbsSearchAlgorithm::boundedArrival,
                    1.25,
                    "catalog",
                    true}};
Document reservedDocument(const Document& source, const ReservationCase& selected) {
    auto document = source.snapshot();
    document.reservationsEnabled = true;
    document.reservationRouteCatalogEnabled = selected.catalog;
    document.reservationRecovery.strategy(selected.algorithm).delay(true);
    document.reservationRecovery.cbsSettings.search(selected.search).factor(selected.factor);
    return document;
}
Document reservationVariant(const Document& document, const ReservationCase& mode, bool varied) {
    auto combined = reservedDocument(document, mode);
    if (varied) {
        std::reverse(combined.actors.begin(), combined.actors.end());
        const auto transform = [](rgn::Vec3 point) {
            return rgn::Vec3{2 - point.y, point.x - 3, point.z};
        };
        for (auto& actor : combined.actors) {
            actor.start = transform(actor.start);
            actor.goal = transform(actor.goal);
            actor.profile.maximumSpeed *= .75F;
            actor.profile.radius *= .8F;
            actor.profile.height *= .8F;
        }
    }
    return combined;
}
bool reservedArrivalComplete(const ActorState& actor) {
    return actor.arrived && actor.velocity == rgn::Vec3{} && actor.acceleration == rgn::Vec3{}
           && actor.arrivalSubset
           && rgn::distance(actor.position, actor.arrivalSubset->position)
                  <= actor.arrivalSubset->tolerance;
}
void executeReservedCohort(const Document& document,
                           const std::filesystem::path& output,
                           const std::string& stem) {
    const auto configured = documentJson(document);
    Runner runner;
    require(runner.rebuild(document) && runner.arrivalPlacement.applied
                && !runner.report().failed(),
            "explicit startup placement composes with reserved departures before motion");
    require(documentJson(document) == configured,
            "reservation composition never rewrites the caller settings");
    for (std::size_t i = 0; i < runner.actors().size(); ++i) {
        const auto& actor = runner.actors()[i];
        require(actor.arrivalSubset && actor.reservation && !actor.reservedPoints.empty()
                    && actor.targets.front() == document.actors[i].goal,
                "each placed controller retains its original goal and a physical reservation");
    }
    saveRunReport(document, runner, output / (stem + "-initial.json"));
    for (std::size_t step = 0; step < 1800; ++step) {
        if (std::ranges::all_of(runner.actors(), [](const auto& actor) { return actor.arrived; }))
            break;
        require(runner.step(document) && !runner.report().failed(),
                "placed controllers follow the reserved tubes without recovery failure");
    }
    require(std::ranges::all_of(runner.actors(), reservedArrivalComplete),
            "the complete cohort reaches actual rest inside every assigned subregion");
    runner.finishReport();
    require(runner.report().navigation() == RunVerdict::succeeded,
            "all reserved arrivals retain a successful native navigation verdict");
    saveRunReport(document, runner, output / (stem + "-final.json"));
}
void reservationComposition(const Document& document, const std::filesystem::path& output) {
    for (const auto& mode : reservationCases) {
        for (bool varied : {false, true}) {
            auto combined = reservationVariant(document, mode, varied);
            const auto stem =
                "reserved-"
                + std::to_string(static_cast<unsigned>(combined.arrivalPlacement.algorithm)) + "-"
                + mode.name + (varied ? "-varied" : "-original");
            executeReservedCohort(combined, output, stem);
        }
    }
}
std::vector<std::pair<std::size_t, rgn::Vec3>> arrivedPositions(const Runner& runner) {
    std::vector<std::pair<std::size_t, rgn::Vec3>> result;
    for (std::size_t i = 0; i < runner.actors().size(); ++i)
        if (runner.actors()[i].arrived)
            result.emplace_back(i, runner.actors()[i].position);
    return result;
}
std::vector<rgn::NavigationTimedPoint> observedOrigins(const Runner& runner) {
    std::vector<rgn::NavigationTimedPoint> result;
    for (const auto& actor : runner.actors())
        result.push_back({actor.position + actor.reservation->centerOffset, runner.seconds});
    return result;
}
void requireObservedReservationStep(const Runner& runner,
                                    const std::vector<rgn::NavigationTimedPoint>& previous) {
    require(previous.size() == runner.actors().size(), "complete prior observations required");
    for (std::size_t i = 0; i < runner.actors().size(); ++i) {
        const auto& actor = runner.actors()[i];
        const auto& binding = *actor.reservation;
        const auto status =
            binding.table->checkStep(binding.revision,
                                     binding.identity,
                                     binding.radius,
                                     previous[i],
                                     {actor.position + binding.centerOffset, runner.seconds});
        require(status.status == rgn::ReservationStatus::success,
                "each observed recovery step remains inside its current native reservation");
    }
}
void executeCatalogRecovery(const Document& document,
                            const std::filesystem::path& output,
                            const std::string& stem) {
    Runner runner;
    require(runner.rebuild(document) && !runner.report().failed(),
            "catalog recovery fixture starts with its placed reservations");
    const auto initialAdmissions = runner.reservationRecoverySuccesses;
    bool requested{};
    std::vector<std::pair<std::size_t, rgn::Vec3>> held;
    for (std::size_t step = 0; step < 1800; ++step) {
        const auto arrived = static_cast<std::size_t>(std::ranges::count_if(
            runner.actors(), [](const auto& actor) { return actor.arrived; }));
        if (arrived == runner.actors().size())
            break;
        if (arrived > 0 && !requested) {
            held = arrivedPositions(runner);
            runner.requestReservationRecovery();
            requested = true;
        }
        const auto previous = observedOrigins(runner);
        const bool advanced = runner.step(document);
        if (!advanced || runner.report().failed())
            saveRunReport(document, runner, output / "recovery-refused.json");
        require(advanced && !runner.report().failed(),
                "catalog recovery preserves held members and moving placed controllers");
        requireObservedReservationStep(runner, previous);
    }
    runner.finishReport();
    saveRunReport(document, runner, output / (stem + ".json"));
    require(requested && runner.reservationRecoverySuccesses == initialAdmissions + 1,
            "one explicit catalogue recovery is admitted after a participant arrives");
    for (const auto& [index, position] : held)
        require(runner.actors()[index].position == position,
                "catalog recovery never displaces already arrived bodies");
    require(std::ranges::all_of(runner.actors(), reservedArrivalComplete),
            "the recovered cohort finishes at rest inside its original assigned regions");
}
void reservationRecovery(const Document& document, const std::filesystem::path& output) {
    for (bool varied : {false, true}) {
        auto combined = reservationVariant(document, reservationCases.at(3), varied);
        const auto stem =
            "recovered-"
            + std::to_string(static_cast<unsigned>(combined.arrivalPlacement.algorithm))
            + (varied ? "-varied" : "-original");
        executeCatalogRecovery(combined, output, stem);
    }
}
void reservationRefusals(const Document& document, const std::filesystem::path& output) {
    constexpr std::array expectedCodes{
        "actor_collision", "reservation_initial_overlap", "reservation_recovery_failed"};
    for (unsigned permissions = 1; permissions <= 3; ++permissions) {
        auto combined = reservedDocument(document, reservationCases.at(2));
        combined.arrivalPlacement.allowRestedRetarget = (permissions & 1U) != 0;
        combined.arrivalPlacement.allowStationaryGuidance = (permissions & 2U) != 0;
        Runner refused;
        require(!refused.rebuild(combined) && !refused.arrivalPlacement.applied
                    && refused.arrivalPlacement.status == rgn::PathStatus::invalidRequest
                    && std::ranges::none_of(
                        refused.actors(),
                        [](const auto& actor) { return actor.arrivalSubset.has_value(); }),
                "runtime replacement permissions still refuse before placement publication");
    }
    for (unsigned condition = 0; condition < 3; ++condition) {
        auto combined = reservedDocument(document, reservationCases.at(2));
        combined.reservationRecovery.margin(.05F);
        if (condition < 2) {
            combined.actors[1].start = combined.actors[0].start;
            if (condition == 1)
                combined.actors[1].start.x += combined.actors[0].profile.radius
                                              + combined.actors[1].profile.radius
                                              + combined.reservationRecovery.trackingMargin;
        } else
            combined.reservationRecovery.cbsSettings.bytes(1);
        const auto configured = documentJson(combined);
        Runner refused;
        require(refused.rebuild(combined) && refused.arrivalPlacement.applied
                    && refused.report().failed() && refused.report().steps == 0,
                "reservation refusal after startup placement remains an inspectable failure");
        require(!refused.step(combined) && refused.seconds == 0
                    && documentJson(combined) == configured,
                "refused initial tubes or memory never publish movement or rewrite configuration");
        require(std::ranges::all_of(refused.actors(),
                                    [](const auto& actor) {
                                        return !actor.arrived && actor.velocity == rgn::Vec3{}
                                               && actor.acceleration == rgn::Vec3{};
                                    }),
                "reservation refusal never fabricates arrivals or momentum");
        const auto failed = std::ranges::find_if(
            refused.report().agents, [](const auto& actor) { return actor.failure.has_value(); });
        const auto stem =
            "refused-" + std::to_string(static_cast<unsigned>(combined.arrivalPlacement.algorithm))
            + "-" + std::to_string(condition);
        saveRunReport(combined, refused, output / (stem + ".json"));
        require(
            failed != refused.report().agents.end()
                && failed->failure->code.name() == expectedCodes.at(condition),
            "native diagnostics distinguish physical overlap, tube overlap and scheduling refusal");
    }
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
        // Runtime endpoint replacement still has no reservation transaction.
        combined.arrivalPlacement.allowRestedRetarget = selected == "reservations";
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
            reservationComposition(selected, output);
            reservationRecovery(selected, output);
            reservationRefusals(selected, output);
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
