#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

#include <bts_editor/scene/document.h>
#include <bts_editor/flow_view.h>
#include <bts_editor/inspection_view.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "assertions.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/incremental/navigation_compute_backend.h"

using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;
namespace {
Document fixture(bool reverse, bool edited, NavDomain domain = navigation_domains::volume) {
    Document document(InitialScene::empty);
    document.name =
        std::string(reverse ? "Retour" : "Aller") + (edited ? " / terrain modifie" : "");
    document.importedBounds = Aabb{{-12, -9, -1}, {12, 9, 13}};
    document.voxelSize = 1;
    document.addBox({0, 0, 3}, {1, 14, 6});
    document.addBox({5, 0, 10}, {1, 14, 6});
    if (edited)
        document.addBox({-4, -4, 5}, {2, 3, 6});
    ActorDefinition actor;
    actor.navigationDomain = domain;
    actor.profile.domains = {domain};
    actor.start = {-9, -5, 2};
    actor.goal = {9, 5, 8};
    if (domain == navigation_domains::ground) {
        actor.start.z = 0;
        actor.goal.z = 0;
        document.name = "Ground / " + document.name;
    }
    actor.query.search.algorithm = SearchAlgorithm::aStar;
    actor.query.search.connectivity = domain == navigation_domains::volume ? 6 : 26;
    if (reverse)
        std::swap(actor.start, actor.goal);
    document.actors = {actor};
    return document;
}
void replay(Document document, const std::filesystem::path& output) {
    Runner runner;
    require(runner.rebuild(document), "incremental Studio rebuild");
    for (int step = 0; step < 9000 && runner.report().navigation() == RunVerdict::running; ++step)
        if (!runner.step(document))
            break;
    runner.finishReport();
    saveRunReport(document, runner, output, true);
    require(!runner.report().failed() && runner.report().navigation() == RunVerdict::succeeded,
            "Studio retained route must physically arrive without collision");
    if (document.actors.front().incremental.useFineGraph) {
        require(runner.actors().front().retainedInfo.nodeCount
                    > (document.actors.front().navigationDomain == navigation_domains::volume ? 100U
                                                                                              : 1U),
                "Studio must consume the fine native graph");
        std::ifstream input(output);
        const auto json = nlohmann::json::parse(input);
        require(json.at("agents").at(0).at("incremental").at("nodes")
                    == runner.actors().front().retainedInfo.nodeCount,
                "report must retain real fine counters");
    }
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2 || (argc == 3 && std::string(argv[2]) == "--gpu"),
                "expected report directory and optional --gpu");
        const bool gpu = argc == 3;
        const std::filesystem::path output(argv[1]);
        std::filesystem::create_directories(output);
        for (const auto domain : {navigation_domains::volume, navigation_domains::ground})
            for (const bool reverse : {false, true})
                for (const bool edited : {false, true}) {
                    const auto suffix =
                        std::string(domain == navigation_domains::ground ? "ground-" : "")
                        + std::to_string(reverse) + '-' + std::to_string(edited);
                    replay(fixture(reverse, edited, domain),
                           output / ("baseline-" + suffix + ".json"));
                    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                                 IncrementalAlgorithm::dStarLite,
                                                 IncrementalAlgorithm::batchBellmanFord})
                        for (const bool flow : {false, true}) {
                            if (gpu && algorithm != IncrementalAlgorithm::batchBellmanFord)
                                continue;
                            auto document = fixture(reverse, edited, domain);
                            document.actors.front().incremental.fineGraph().strategy(algorithm);
                            if (gpu)
                                document.actors.front().incremental.compute(
                                    NavigationComputeBackend::vulkan);
                            if (algorithm == IncrementalAlgorithm::batchBellmanFord) {
                                // Full relaxation visits every node on every round. Historical
                                // LPA/D* budgets remain unchanged; this new workload explicitly
                                // budgets the complete field. Small-quota refusal is tested below.
                                document.actors.front().incremental.expansions(2'000'000);
                                document.actors.front().query.search.maximumExpandedNodes =
                                    2'000'000;
                            }
                            document.actors.front().incrementalFlow = flow;
                            document.name =
                                std::string(algorithm == IncrementalAlgorithm::reverseLpa
                                                ? "LPA* / "
                                            : algorithm == IncrementalAlgorithm::dStarLite
                                                ? "D* Lite / "
                                                : "Bellman-Ford / ")
                                + (flow ? "champ / " : "") + document.name;
                            const auto name = std::to_string(static_cast<unsigned>(algorithm)) + '-'
                                              + std::to_string(flow) + '-' + suffix;
                            const auto saved = output / ("scene-" + name + ".json");
                            saveDocument(document, saved);
                            const auto restored = loadDocument(saved);
                            require(restored.actors.front().incremental
                                            == document.actors.front().incremental
                                        && restored.actors.front().incrementalFlow == flow,
                                    "all retained settings survive save/import");
                            replay(restored, output / ("retained-" + name + ".json"));
                        }
                }
        for (const auto domain : {navigation_domains::volume, navigation_domains::ground}) {
            auto shared = fixture(false, false, domain);
            shared.retainedRoutingBudgetBytes = std::size_t{64} * 1024 * 1024;
            shared.actors.front().incremental.fineGraph();
            shared.actors.front().incrementalFlow = true;
            auto second = shared.actors.front();
            second.start.y += 4;
            shared.actors.push_back(second);
            Runner runner;
            require(runner.rebuild(shared), "shared field rebuild");
            require(runner.actors()[0].retainedRouting
                        && runner.actors()[0].retainedRouting == runner.actors()[1].retainedRouting
                        && runner.actors()[0].retainedInfo.expandedNodes > 0
                        && runner.actors()[1].retainedInfo.expandedNodes == 0,
                    "matching actors must consume one shared destination field");
            const auto old = runner.actors()[0].retainedRouting;
            require(runner.routingBudget() && runner.routingBudget()->used() > 0,
                    "Studio fields use the shared scene ledger");
            const auto oldInfo = old->routes->info();
            require(old->field && !old->field->entries.empty(),
                    "Studio retains native field for display");
            std::size_t arrows{};
            for (const auto& entry : old->field->entries)
                if (const auto arrow = flowArrow(entry, .5F)) {
                    require((*arrow)[0] == entry.position
                                && ((*arrow)[1] - entry.position).length() > .49F,
                            "field drawing uses actual native origins and directions");
                    ++arrows;
                }
            require(arrows > 0, "field contains drawable directions");
            shared.view.visible[static_cast<std::size_t>(Layer::flowField)] = true;
            shared.view.maximumFlowArrows = 192;
            const auto sceneFile =
                output / ("field-scene-" + std::to_string(domain.value()) + ".json");
            saveDocument(shared, sceneFile);
            require(loadDocument(sceneFile).view.show(Layer::flowField), "field layer persistence");
            require(loadDocument(sceneFile).view.maximumFlowArrows == 192
                        && layerAvailable(runner, shared, Layer::flowField),
                    "field density persists and availability follows captured data");
            require(loadDocument(sceneFile).retainedRoutingBudgetBytes
                        == shared.retainedRoutingBudgetBytes,
                    "shared field memory ceiling survives save/import");
            const auto fieldReport = output / ("field-" + std::to_string(domain.value()) + ".json");
            saveRunReport(shared, runner, fieldReport, true);
            std::ifstream fieldInput(fieldReport);
            const auto fieldJson = nlohmann::json::parse(fieldInput);
            require(fieldJson.at("flow_fields").size() == 1
                        && fieldJson.at("agents").at(0).at("incremental").at("field_index")
                               == fieldJson.at("agents").at(1).at("incremental").at("field_index"),
                    "headless exports one field per shared destination");
            require(fieldJson.at("retained_routing_memory").at("used_bytes")
                        == runner.routingBudget()->used(),
                    "headless report exports actual admitted field storage");
            auto edited = shared.snapshot();
            edited.addBox({-4, -4, 5}, {2, 3, 6});
            Runner rebuilt;
            const auto cache = runner.routingCache();
            require(cache.size() == 1 && rebuilt.rebuild(edited, nullptr, &cache),
                    "worker cache rebuild");
            require(!rebuilt.report().failed() && rebuilt.actors()[0].retainedInfo.reusedNodes > 0
                        && rebuilt.actors()[0].retainedRouting != old
                        && rebuilt.actors()[0].retainedRouting
                               == rebuilt.actors()[1].retainedRouting,
                    "edited world repairs independent retained costs, shared by compatible agents");
            require(old->routes->info().generation == oldInfo.generation
                        && old->routes->info().nodeCount == oldInfo.nodeCount,
                    "worker repair never mutates the displayed scene context");
            require(rebuilt.routingBudget() == runner.routingBudget(),
                    "worker replacement shares the ledger and admits overlapping states");
            require(runner.rebuild(shared) && runner.actors()[0].retainedInfo.reusedNodes > 0,
                    "direct rebuild also preserves retained costs");
            edited.actors.front().incremental.nodes(4);
            require(rebuilt.rebuild(edited) && rebuilt.report().failed()
                        && rebuilt.actors()[0].route.status == PathStatus::budgetExceeded,
                    "changed quotas are not bypassed by retained state");
            require(old->routes->info().generation == oldInfo.generation,
                    "refused copy leaves original context intact");
            auto tight = shared.snapshot();
            tight.retainedRoutingBudgetBytes = 1;
            Runner outOfMemory;
            require(outOfMemory.rebuild(tight, nullptr, &cache) && outOfMemory.report().failed()
                        && outOfMemory.actors()[0].route.status == PathStatus::budgetExceeded,
                    "a lower scene ceiling cannot reuse a field charged to the old ledger");
        }
        NavigationFlowEntry vertical;
        vertical.reachable = true;
        vertical.direction = {0, 0, 1};
        require(flowArrow(vertical, .5F).has_value(), "vertical flight arrow is not degenerate");
        vertical.reachable = false;
        require(!flowArrow(vertical, .5F), "unreachable cells have no direction arrow");
        auto refused = fixture(false, false);
        refused.actors.front().incremental.fineGraph().strategy(
            IncrementalAlgorithm::batchBellmanFord);
        if (gpu)
            refused.actors.front().incremental.compute(NavigationComputeBackend::vulkan);
        Runner insufficientWork;
        require(insufficientWork.rebuild(refused) && insufficientWork.report().failed()
                    && insufficientWork.actors().front().route.status == PathStatus::budgetExceeded,
                "default work quota cannot certify this complete batch field");
        refused.actors.front().incremental.strategy(IncrementalAlgorithm::reverseLpa);
        refused.actors.front().incremental.fineGraph().compute(NavigationComputeBackend::vulkan);
        Runner unsupported;
        require(unsupported.rebuild(refused) && unsupported.report().failed()
                    && unsupported.actors().front().route.status == PathStatus::invalidRequest,
                "unsupported algorithm/backend must be reported without CPU fallback or throwing "
                "out of Studio");
        refused.actors.front().incremental.compute(NavigationComputeBackend::cpu);
        refused.actors.front().incremental.fineGraph().nodes(4);
        Runner bounded;
        require(bounded.rebuild(refused) && bounded.report().failed()
                    && bounded.actors().front().route.status == PathStatus::budgetExceeded,
                "Studio exposes quota refusal instead of silently using ordinary search");
        std::cout << (gpu ? 24 : 56)
                  << " physical replays, persistence, shared field and quota refusal passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
