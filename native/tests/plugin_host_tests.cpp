#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/plugin_api.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class ReentrantEventSink final : public beyond_the_stars::NavigationEventSink {
public:
    beyond_the_stars::NavigationPluginHost* host{};
    std::atomic_size_t emitted;

    void emit(beyond_the_stars::NavigationEventPayload) noexcept override {
        if (host)
            static_cast<void>(host->plugins());
        emitted.fetch_add(1, std::memory_order_relaxed);
    }
};

} // namespace

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    if (argc != 5)
        return EXIT_FAILURE;

    bool ok = true;
    auto events = std::make_shared<ReentrantEventSink>();
    NavigationPlannerRegistry planners{events};
    NavigationCostRegistry costs{events};
    NavigationConstraintRegistry constraints{events};
    NavigationHeuristicRegistry heuristics{events};
    NavigationProviderRegistry providers{events};
    NavigationActionSystem actions;
    NavigationMotionModelRegistry motionModels;
    NavigationPluginHost host{
        {&planners, &costs, &constraints, &heuristics, &providers, &actions, &motionModels}};
    events->host = &host;
    ok &= require(host.valid(), "complete plugin services must form a valid host");

    NavigationPluginHost invalidHost{{}};
    const auto invalidHostLoad = invalidHost.load(argv[1]);
    ok &=
        require(!invalidHostLoad && invalidHostLoad.error == NavigationPluginLoadError::invalidHost,
                "incomplete host services must reject plugin loading");

    const auto missing = host.load(std::filesystem::path{argv[1]}.parent_path() / "missing-plugin");
    ok &= require(!missing && missing.error == NavigationPluginLoadError::openFailed,
                  "missing shared libraries must report an open failure");

    const auto incompatible = host.load(argv[2]);
    ok &= require(!incompatible && incompatible.error == NavigationPluginLoadError::incompatibleApi,
                  "incompatible plugin API majors must be rejected before load");

    const auto failed = host.load(argv[3]);
    ok &= require(!failed && failed.error == NavigationPluginLoadError::initializationFailed
                      && planners.size() == 0,
                  "failed initialization must roll back prior registrations");

    const auto legacy = host.load(argv[4]);
    ok &= require(legacy && legacy.plugin->id == "test.fixture-legacy",
                  "plugins targeting an older compatible minor must load");
    ok &= require(host.unload("test.fixture-legacy") == NavigationPluginUnloadStatus::unloaded,
                  "legacy-compatible plugins must unload normally");

    auto loaded = host.load(argv[1]);
    ok &= require(static_cast<bool>(loaded), "the reference plugin must load successfully");
    if (!loaded)
        return EXIT_FAILURE;
    NavigationPluginInfo info = *loaded.plugin;
    ok &= require(
        info.id == "test.fixture" && info.version == NavigationPluginVersion{1, 2, 3}
            && info.capabilities
                   == (BtsPluginCapabilityFlags{BTS_PLUGIN_CAPABILITY_PLANNER}
                       | BTS_PLUGIN_CAPABILITY_TRAVERSAL_COST | BTS_PLUGIN_CAPABILITY_CONSTRAINT
                       | BTS_PLUGIN_CAPABILITY_HEURISTIC | BTS_PLUGIN_CAPABILITY_PROVIDER
                       | BTS_PLUGIN_CAPABILITY_GEOMETRY | BTS_PLUGIN_CAPABILITY_ACTION
                       | BTS_PLUGIN_CAPABILITY_MOTION_MODEL)
            && info.extensions.planners.size() == 1 && info.extensions.costs.size() == 1
            && info.extensions.constraints.size() == 1 && info.extensions.heuristics.size() == 1
            && info.extensions.providers.size() == 1 && info.extensions.geometry.size() == 1
            && info.extensions.actions.size() == 1 && info.extensions.motionModels.size() == 1,
        "plugin metadata and every declared extension must be retained");
    ok &= require(host.plugins().size() == 1 && host.plugin(info.id),
                  "loaded plugins must be discoverable by stable ID");
    ok &= require(events->emitted.load(std::memory_order_relaxed) > 0,
                  "registry events must be able to reenter host discovery without locking");

    const auto duplicate = host.load(argv[1]);
    ok &= require(!duplicate && duplicate.error == NavigationPluginLoadError::duplicateId,
                  "duplicate plugin IDs must be rejected transactionally");

    const auto volume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}}, {1.0F, 0.0F, 4'096});
    ok &= require(static_cast<bool>(volume), "plugin integration fixture must build a volume");
    if (!volume)
        return EXIT_FAILURE;

    const auto pluginCost = costs.resolve(info.extensions.costs.front());
    const auto pluginConstraint = constraints.resolve(info.extensions.constraints.front());
    const auto pluginHeuristic = heuristics.resolve(info.extensions.heuristics.front());
    ok &= require(
        pluginCost
            && std::abs(pluginCost->cost(*volume.volume, {0, 0, 0}, {1, 1, 1}) - std::sqrt(3.0F))
                   < 1.0e-5F,
        "plugin traversal costs must execute through their registry adapter");
    ok &= require(pluginConstraint && pluginConstraint->allow(*volume.volume, {0, 0, 0}, {1, 1, 1})
                      && volume.volume->setOccupied(Int3{1, 1, 1}, true)
                      && !pluginConstraint->allow(*volume.volume, {0, 0, 0}, {1, 1, 1})
                      && volume.volume->setOccupied(Int3{1, 1, 1}, false),
                  "plugin constraints must observe the live read-only volume view");
    ok &= require(pluginHeuristic && pluginHeuristic->estimate({0, 0, 0}, {2, 3, 4}, 1.0F) == 9.0F,
                  "plugin heuristics must execute through their registry adapter");

    NavigationQueryCompiler compiler{planners, costs, constraints, heuristics};
    NavigationPipelineRequest request;
    request.planner = info.extensions.planners.front();
    request.cost = info.extensions.costs.front();
    request.constraint = info.extensions.constraints.front();
    request.heuristic = info.extensions.heuristics.front();
    request.options.hierarchy.enabled = false;
    auto pipeline = compiler.compile(request);
    ok &= require(static_cast<bool>(pipeline) && !pipeline.pipeline->builtInAlgorithm().has_value(),
                  "custom plugin planners must not impersonate a built-in algorithm");
    if (!pipeline)
        return EXIT_FAILURE;
    const auto unsupportedPolicies =
        pipeline.pipeline->execute(*volume.volume, {0.5F, 0.5F, 0.5F}, {7.5F, 7.5F, 7.5F});
    ok &= require(unsupportedPolicies.status == PathStatus::invalidRequest
                      && unsupportedPolicies.path.empty(),
                  "plugin planners must not silently discard the compiled policy owners");
    request.cost = {};
    request.constraint = {};
    request.heuristic = {};
    pipeline = compiler.compile(request);
    if (!pipeline)
        return EXIT_FAILURE;
    const auto path =
        pipeline.pipeline->execute(*volume.volume, {0.5F, 0.5F, 0.5F}, {7.5F, 7.5F, 7.5F});
    ok &= require(path && path.path.points.size() == 2 && path.path.expandedNodes == 2,
                  "compiled plugin pipelines must execute through the C ABI");

    NavigationPipelineRequest cancelledRequest = request;
    cancelledRequest.options.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    const auto cancelledPipeline = compiler.compile(cancelledRequest);
    ok &= require(cancelledPipeline
                      && cancelledPipeline.pipeline
                                 ->execute(*volume.volume, {0.5F, 0.5F, 0.5F}, {7.5F, 7.5F, 7.5F})
                                 .status
                             == PathStatus::cancelled,
                  "plugin planners must receive cooperative cancellation controls");

    NavigationPipelineRequest expiredRequest = request;
    expiredRequest.options.execution.deadline =
        std::chrono::steady_clock::now() - std::chrono::milliseconds(1);
    const auto expiredPipeline = compiler.compile(expiredRequest);
    ok &= require(expiredPipeline
                      && expiredPipeline.pipeline
                                 ->execute(*volume.volume, {0.5F, 0.5F, 0.5F}, {7.5F, 7.5F, 7.5F})
                                 .status
                             == PathStatus::timedOut,
                  "plugin planners must receive the remaining deadline budget");

    auto provider = providers.resolve(info.extensions.providers.front());
    ok &= require(provider && provider->findPath({0.5F, 0.5F, 0.5F}, {2.5F, 2.5F, 2.5F}),
                  "plugin providers must execute through their registry adapter");

    std::size_t triangles{};
    info.extensions.geometry.front()->forEachTriangle([&](const Triangle&) { ++triangles; });
    ok &= require(triangles == 1, "plugin geometry must enumerate host-owned triangle values");

    const auto motionModel = motionModels.resolve(info.extensions.motionModels.front());
    NavigationMotionState motionState;
    NavigationMotionControl motionControl;
    motionControl.throttle = 0.5F;
    const auto motionStep =
        motionModel
            ? motionModel->step(motionState, motionControl, NavigationMotionEnvironment{}, 0.5F)
            : NavigationMotionStep{};
    ok &= require(motionModel && motionModel->name() == "fixture.motion" && motionStep.valid()
                      && std::abs(motionStep.linearAcceleration.x - 1.0F) < 1.0e-6F
                      && std::abs(motionStep.state.linearVelocity.x - 0.5F) < 1.0e-6F,
                  "plugin motion models must execute through their registry adapter");

    const NavAction action = info.extensions.actions.front();
    TransitionTraversal traversal;
    traversal.transition = 1;
    traversal.fromProvider = 1;
    traversal.toProvider = 2;
    traversal.action = action;
    const auto execution = actions.begin(1, traversal, {0.0F, 0.0F, 0.0F}, 1.0F);
    ok &= require(execution.has_value(), "plugin action factories must create runtime handlers");
    if (!execution)
        return EXIT_FAILURE;
    ok &= require(host.unload(info.id) == NavigationPluginUnloadStatus::busy,
                  "plugins with active action callbacks must not unload partially");
    ok &= require(actions.update(*execution, {0.0F, 0.0F, 0.0F}, 0.02F)
                          == NavigationActionStatus::succeeded
                      && actions.release(*execution),
                  "plugin actions must complete and release normally");

    const auto unload = host.unload(info.id);
    ok &= require(unload == NavigationPluginUnloadStatus::deferredUntilUnused
                      && !host.plugin(info.id) && host.plugins().empty() && planners.size() == 0
                      && costs.size() == 0 && constraints.size() == 0 && heuristics.size() == 0
                      && providers.size() == 0 && motionModels.ids().empty(),
                  "unload must detach all registries and defer library release for leases");

    const auto detachedPath =
        pipeline.pipeline->execute(*volume.volume, {0.5F, 0.5F, 0.5F}, {7.5F, 7.5F, 7.5F});
    ok &= require(detachedPath && provider
                      && provider->findPath({0.5F, 0.5F, 0.5F}, {2.5F, 2.5F, 2.5F}),
                  "detached pipelines and providers must retain safe plugin leases");
    triangles = 0;
    info.extensions.geometry.front()->forEachTriangle([&](const Triangle&) { ++triangles; });
    ok &= require(triangles == 1, "detached geometry adapters must retain the shared library");
    ok &= require(
        motionModel
            && motionModel->step(motionState, motionControl, NavigationMotionEnvironment{}, 0.5F)
                   .valid(),
        "detached motion models must retain a safe plugin lease");
    ok &= require(host.unload(info.id) == NavigationPluginUnloadStatus::notFound,
                  "detached plugins must disappear from host discovery immediately");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
