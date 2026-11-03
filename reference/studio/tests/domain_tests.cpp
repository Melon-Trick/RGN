#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_inspection.h>
#include <rgn/planning/core/navigation_corridor.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/inspection_view.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>
#include <rgn_editor/view/view_options.h>

#include "assertions.h"

namespace {
using namespace rgn_editor;
using namespace rgn;
using editor_tests::require;

void inspectionBudget(const std::filesystem::path& output) {
    Document document;
    document.ground.maximumInspectionCells = 1;
    Runner runner;
    require(runner.rebuild(document) && layerTruncated(runner, document.view, Layer::voxels),
            "limited Ground retention must be visible as a partial capture");
    document.ground.maximumInspectionCells = 0;
    ++document.revision;
    require(runner.rebuild(document) && !layerAvailable(runner, document, Layer::voxels),
            "disabled retention must not advertise Ground raster data");
    const auto saved = output / "inspection-disabled.json";
    saveDocument(document, saved);
    require(loadDocument(saved).ground.maximumInspectionCells == 0,
            "scene migration must preserve an explicit disabled capture");
    document.inspection.work(0).scratch(64).capacity(17);
    require(document.snapshot().inspection.maximumWorkItems == 0
                && document.snapshot().inspection.maximumScratchBytes == 64,
            "GUI background build must retain the same inspection limits as headless");
    ++document.revision;
    require(runner.rebuild(document)
                && runner.inspection().status == InspectionStatus::budgetExceeded
                && runner.inspection().primitives.empty(),
            "editor must pass native inspection work limits");
    saveDocument(document, saved);
    const auto restored = loadDocument(saved);
    require(restored.inspection.maximumWorkItems == 0
                && restored.inspection.maximumScratchBytes == 64
                && restored.inspection.maximumPrimitives == 17,
            "all inspection limits must survive scene persistence");
}

void replay(Document& document, const std::filesystem::path& output) {
    Runner runner;
    require(runner.rebuild(document), "mixed world rebuild");
    document.view.selectedActorOnly = true;
    document.view.selectedActor = 0;
    require(layerAvailable(runner, document, Layer::voxels)
                && layerAvailable(runner, document, Layer::regions),
            "Ground inspection must expose retained raster and native regions");
    document.view.selectedActor = 1;
    require(layerAvailable(runner, document, Layer::voxels)
                && layerAvailable(runner, document, Layer::regions),
            "Flight must expose its own native free regions");
    require(runner.inspection(1).domain == navigation_domains::volume
                && std::ranges::any_of(runner.inspection(1).primitives,
                                       [](const auto& primitive) {
                                           return primitive.layer == InspectionLayer::regions
                                                  && primitive.kind == InspectionPrimitiveKind::box
                                                  && primitive.region != 0;
                                       }),
            "Flight region geometry must come from its own volume");
    document.view.selectedActorOnly = false;
    require(layerAvailable(runner, document, Layer::regions),
            "mixed selection lost Ground evidence");
    require(runner.volume() && runner.actors()[0].groundProvider
                && !runner.actors()[1].groundProvider,
            "agents must retain different navigation providers in the same world");
    for (int frame = 0; frame < 2400 && runner.report().navigation() == RunVerdict::running;
         ++frame)
        if (!runner.step(document))
            break;
    runner.finishReport();
    for (std::size_t actor = 0; actor < runner.actors().size(); ++actor) {
        const auto& topology = runner.actors()[actor].route.path.topology;
        require(!topology.empty(), "Ground and Flight must both expose their selected corridor");
        for (const auto& span : topology)
            require(
                span.geometry.valid()
                    && span.geometry.snapshot->geometry
                           == (document.actors[actor].navigationDomain == navigation_domains::volume
                                   ? NavigationCorridorGeometry::volume
                                   : NavigationCorridorGeometry::surface),
                "corridor geometry does not match the actor domain");
    }
    saveRunReport(document, runner, output, true);
    {
        std::ifstream input(output);
        const auto exported = nlohmann::json::parse(input);
        const auto captures = runner.inspections();
        require(exported.at("inspections").size() == captures.size(),
                "report omitted native sources");
        for (std::size_t i = 0; i < captures.size(); ++i) {
            const auto& capture = exported.at("inspections").at(i);
            require(capture.at("available_layers") == captures[i]->available
                        && capture.at("primitives").size() == captures[i]->primitives.size(),
                    "report and viewport must consume identical inspection snapshots");
        }
        for (std::size_t i = 0; i < runner.actors().size(); ++i) {
            const auto capabilities = runner.queryCapabilities(i);
            const auto& declared = exported.at("agents").at(i).at("query_capabilities");
            require(declared.at("supported_features") == capabilities.supported
                        && declared.at("adapted_algorithms") == capabilities.adaptedAlgorithms
                        && declared.at("unavailable_features") == capabilities.unavailable,
                    "reports must retain the actual actor provider's capability declaration");
            const auto& spans = exported.at("agents").at(i).at("corridor_spans");
            const auto& topology = runner.actors()[i].route.path.topology;
            require(spans.size() == topology.size(), "report omitted corridor provenance");
            for (std::size_t span = 0; span < topology.size(); ++span)
                require(spans[span].at("cell_count") == topology[span].geometry.cells().size()
                            && spans[span].at("revision")
                                   == topology[span].geometry.snapshot->revision,
                        "report and renderer diverged from the captured corridor");
        }
    }
    require(!runner.report().failed() && runner.report().navigation() == RunVerdict::succeeded,
            "both ground and flight programs must arrive without body/support failures");
    for (const auto& pose : runner.actors()[0].trail)
        require(std::abs(pose.z) < .3F, "grounded agent acquired flight from its neighbour");
    for (const auto& pose : runner.actors()[1].trail)
        require(pose.z > 2, "flying agent was projected onto the navmesh");
}

void permissions(const std::filesystem::path& scenes, const std::filesystem::path& output) {
    auto legacy = loadDocument(scenes / "flight-shaft.json");
    require(legacy.actors.front().navigationDomain == navigation_domains::volume
                && legacy.actors.front().profile.supports(navigation_domains::volume),
            "legacy global flight must migrate into each agent");
    auto json = documentJson(legacy);
    require(json.at("editor_schema") == editorSceneSchemaVersion && !json.contains("ground_mode"),
            "new scenes must not save a global locomotion switch");
    const auto path = output / "permission-roundtrip.json";
    const auto custom = NavDomain::fromName("test.custom");
    static_cast<void>(legacy.actors.front().profile.domains.allow(custom));
    saveDocument(legacy, path);
    auto restored = loadDocument(path);
    require(restored.actors.front().query.postProcessing.maximumCorridorCells == 4096,
            "legacy scenes must enable editor corridor capture");
    restored.actors.front().query.postProcessing.corridor(0);
    saveDocument(restored, path);
    require(loadDocument(path).actors.front().query.postProcessing.maximumCorridorCells == 0,
            "explicit disabled capture must survive persistence");
    require(restored.actors.front().profile.supports(custom)
                && restored.actors.front().profile.supports(navigation_domains::volume)
                && restored.actors.front().navigationDomain == navigation_domains::volume,
            "scene roundtrip discarded per-agent domain permissions");
    restored.actors.front().profile.domains = {navigation_domains::ground};
    Runner denied;
    require(denied.rebuild(restored), "denied actor should produce a report, not a broken build");
    require(denied.report().agents.front().failure
                && denied.report().agents.front().failure->code.name() == "domain_denied"
                && !denied.actors().front().runnable,
            "flight without permission must be refused even when a volume exists");
    saveRunReport(restored, denied, output / "flight-denied.json", true);
    // An explicit refusal wins even if a legacy global flag remains in imported JSON.
    json["editor_schema"] = 2;
    json["ground_mode"] = false;
    json["actors"][0]["profile"]["domains"] = nlohmann::json::array();
    {
        std::ofstream file(path);
        file << json;
    }
    bool refused = false;
    try {
        static_cast<void>(loadDocument(path));
    } catch (const std::runtime_error&) {
        refused = true;
    }
    require(refused, "legacy import must not override an invalid empty permission list");
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3)
        return 2;
    try {
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        inspectionBudget(output);
        permissions(argv[1], output);
        for (int edited = 0; edited < 2; ++edited) {
            for (int reverse = 0; reverse < 2; ++reverse) {
                Document document;
                document.procedural.terrain.amplitude = 0;
                document.generate();
                document.voxelSize = .5F;
                auto& walker = document.actors.front();
                walker.start = {-8, 0, 0};
                walker.goal = {8, 0, 0};
                ActorDefinition flyer;
                flyer.name = "Volant";
                flyer.start = {8, 0, 2.5F};
                flyer.goal = {-8, 0, 2.5F};
                flyer.navigationDomain = navigation_domains::volume;
                static_cast<void>(flyer.profile.domains.allow(navigation_domains::volume));
                document.actors.push_back(flyer);
                if (edited)
                    document.addBox({0, 5, 1}, {2, 2, 2});
                if (reverse)
                    for (auto& actor : document.actors)
                        std::swap(actor.start, actor.goal);
                const auto label =
                    "mixed-" + std::to_string(edited) + "-" + std::to_string(reverse);
                saveDocument(document, output / (label + "-scene.json"));
                replay(document, output / (label + ".json"));
            }
        }
        std::cout << "mixed domains, permission refusal and legacy migration passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
