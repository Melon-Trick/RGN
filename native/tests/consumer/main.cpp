#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/navigation.h>

#include <array>
#include <chrono>
#include <memory>
#include <utility>
#include <vector>

int main() {
    using namespace beyond_the_stars;
    constexpr NavDomain customDomain =
        NavDomain::fromName("consumer.custom-domain");
    constexpr NavAction customAction =
        NavAction::fromName("consumer.custom-action");
    NavigationAgentProfile agent;
    agent.domains = {navigation_domains::ground, customDomain};
    agent.actions = {customAction};
    if (!agent.valid() || !agent.supports(customDomain) ||
        !agent.supports(customAction))
        return 9;
    const BuildResult result = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!result) return 1;
    const PathResult path = NavigationPlanner::findPath(
        *result.volume, {0.5F, 0.5F, 0.5F}, {3.5F, 3.5F, 3.5F});
    if (path.status != PathStatus::success) return 2;
    if (!NavigationPathPostProcessor::validate(
            path.path, *result.volume, QueryOptions{}))
        return 10;
    NavigationPlannerRegistry planners;
    NavigationCostRegistry costs;
    NavigationConstraintRegistry constraints;
    NavigationHeuristicRegistry heuristics;
    NavigationProviderRegistry providers;
    const auto planner = planners.registerPlanner(
        makeVolumePlannerDescriptor(SearchAlgorithm::aStar));
    if (!planner) return 7;
    NavigationPipelineRequest pipelineRequest;
    pipelineRequest.planner = *planner;
    const NavigationQueryCompiler compiler{
        planners, costs, constraints, heuristics};
    const auto pipeline = compiler.compile(pipelineRequest);
    if (!pipeline ||
        pipeline.pipeline->execute(
            *result.volume, {0.5F, 0.5F, 0.5F},
            {3.5F, 3.5F, 3.5F}).status != PathStatus::success)
        return 8;

    NavigationPluginHost pluginHost{{
        &planners, &costs, &constraints, &heuristics, &providers, nullptr}};
    auto plugin = pluginHost.load(BTS_CONSUMER_PLUGIN_PATH);
    if (!plugin || plugin.plugin->extensions.planners.size() != 1)
        return 18;
    NavigationPipelineRequest pluginRequest;
    pluginRequest.planner = plugin.plugin->extensions.planners.front();
    const auto pluginPipeline = compiler.compile(pluginRequest);
    if (!pluginPipeline ||
        !pluginPipeline.pipeline->execute(
            *result.volume, {0.5F, 0.5F, 0.5F},
            {3.5F, 3.5F, 3.5F}))
        return 19;
    MovementController movement;
    if (!movement.setPath(path.path)) return 3;
    MovementState state;
    state.position = path.path.points.front().position;
    if (!movement.update(state, 0.1F).valid) return 4;

    VolumeRegistry registry;
    const std::array published{result.volume};
    const std::array<NavigationPortal, 0> publishedPortals{};
    if (!registry.publishWorld(published, publishedPortals) ||
        registry.generation() != 2)
        return 5;
    const auto snapshot = registry.captureSnapshot();
    NavigationQueryScheduler scheduler({1, 4});
    AsyncNavigationQuery query;
    query.snapshot = snapshot;
    query.start = {0.5F, 0.5F, 0.5F};
    query.goal = {3.5F, 3.5F, 3.5F};
    query.maximumRuntime = std::chrono::seconds(1);
    const auto handle = scheduler.submit(std::move(query));
    if (!handle.waitFor(std::chrono::seconds(2)) || !handle.result() ||
        !static_cast<bool>(*handle.result())) return 6;

    NavigationConnectivityGraph topology;
    const std::array topologyNodes{
        NavigationConnectivityNode{1, {{0.0F, 0.0F, 0.0F},
                                       {2.0F, 2.0F, 2.0F}}},
        NavigationConnectivityNode{2, {{2.0F, 0.0F, 0.0F},
                                       {4.0F, 2.0F, 2.0F}}}};
    if (!topology.rebuild(topologyNodes)) return 11;
    const NavigationRoute coarseRoute = topology.route(1, 2);
    if (!coarseRoute || coarseRoute.nodes.size() != 2 ||
        coarseRoute.portals.size() != 1 ||
        coarseRoute.portals.front().from != 1 ||
        coarseRoute.portals.front().to != 2)
        return 12;

    const BuildResult adjacent = Volume::empty(
        {{4.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 4.0F}});
    if (!adjacent) return 13;
    auto firstChunk = std::make_shared<NavigationChunk>();
    auto secondChunk = std::make_shared<NavigationChunk>();
    if (!firstChunk->addVolume(result.volume) ||
        !secondChunk->addVolume(adjacent.volume))
        return 14;
    NavigationWorldArchive generatedArchive;
    const auto generated = generatedArchive.addGeneratedChunks(
        {{1, 256, std::move(firstChunk)},
         {2, 256, std::move(secondChunk)}});
    if (!generated || generated->chunks != 2 || generated->connections == 0)
        return 15;
    const BuildResult replacement = Volume::empty(
        {{4.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 4.0F}});
    auto replacementChunk = std::make_shared<NavigationChunk>();
    if (!replacement || !replacementChunk->addVolume(replacement.volume))
        return 16;
    const auto updated = generatedArchive.rebuildGeneratedChunks(
        {{2, 320, replacementChunk}});
    if (!updated || updated->chunksEvaluated != 2 ||
        updated->chunksRebuilt != 2 || updated->chunksReused != 0)
        return 17;
    return 0;
}
