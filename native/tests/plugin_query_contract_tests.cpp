#include <beyond_the_stars/engine/plugins/navigation_plugin_host.h>
#include <beyond_the_stars/engine/plugins/plugin_query_configuration.h>
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_policy_registries.h>
#include <beyond_the_stars/engine/registry/navigation_provider_registry.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <string_view>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
} // namespace

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    if (argc != 3 && argc != 4)
        return EXIT_FAILURE;
    NavigationPlannerRegistry planners;
    NavigationCostRegistry costs;
    NavigationConstraintRegistry constraints;
    NavigationHeuristicRegistry heuristics;
    NavigationProviderRegistry providers;
    NavigationActionSystem actions;
    NavigationMotionModelRegistry motionModels;
    NavigationPluginHost host{
        {&planners, &costs, &constraints, &heuristics, &providers, &actions, &motionModels}};
    const auto legacy = host.load(argv[1]);
    if (!require(legacy && legacy.plugin->extensions.providers.size() == 1,
                 "load actual legacy descriptor"))
        return EXIT_FAILURE;
    std::shared_ptr<const INavigationProvider> provider =
        providers.resolve(legacy.plugin->extensions.providers.front());
    bool ok = require(provider && provider->revision() == 0
                          && provider->queryCapabilities() == QueryCapabilities{},
                      "legacy metadata must remain unknown without reading the descriptor tail");
    if (!provider)
        return EXIT_FAILURE;
    auto result = provider->findPath({-1, 0, 0}, {2, 0, 0});
    ok &= require(result.status == PathStatus::invalidRequest && result.path.empty(),
                  "an ignored writer rejection must poison the entire result");
    result = provider->findPath({-4, 0, 0}, {1.0e20F, 0, 0});
    ok &= require(result.status == PathStatus::invalidRequest && result.path.empty(),
                  "finite points must not publish an overflowing path length");
    QueryOptions invalid;
    invalid.search.maximumExpandedNodes = 0;
    result = provider->findPath({0, 0, 0}, {2, 0, 0}, invalid);
    ok &= require(result.status == PathStatus::invalidRequest && result.path.empty(),
                  "invalid settings must never reach legacy callbacks");
    QueryOptions attached;
    attached.policies.generic = std::make_shared<NavigationQueryCallbacks>();
    result = provider->findPath({0, 0, 0}, {2, 0, 0}, attached);
    ok &= require(result.status == PathStatus::invalidRequest && result.path.empty(),
                  "legacy callbacks must not silently discard an attached native policy");
    provider.reset();
    ok &= require(host.unload(legacy.plugin->id) == NavigationPluginUnloadStatus::unloaded,
                  "release legacy owner");

    // The same legacy contract is linked against the retained pre-fix library for the failure
    // proof.
    if (std::string_view(argv[2]) == "--legacy-only")
        return ok ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc != 4)
        return EXIT_FAILURE;
    const auto rejected = host.load(argv[3]);
    ok &= require(!rejected && rejected.error == NavigationPluginLoadError::initializationFailed
                      && rejected.message == "invalid provider query capabilities"
                      && providers.size() == 0 && planners.size() == 0 && costs.size() == 0
                      && constraints.size() == 0 && heuristics.size() == 0,
                  "conflicting capability declarations must roll back all earlier registrations");
    const auto loaded = host.load(argv[2]);
    if (!require(static_cast<bool>(loaded), "load extended fixture"))
        return EXIT_FAILURE;
    provider = providers.resolve(loaded.plugin->extensions.providers.front());
    ok &= require(provider && provider->revision() == 7
                      && provider->queryCapabilities().support(QueryFeature::cancellation)
                             == QueryFeatureSupport::supported
                      && provider->queryCapabilities().support(QueryFeature::genericPolicy)
                             == QueryFeatureSupport::unavailable,
                  "provider metadata must expose its actual contract");
    if (!provider)
        return EXIT_FAILURE;
    result = provider->findPath({-3, 0, 0}, {2, 0, 0});
    ok &= require(result.status == PathStatus::staleVolume && result.path.empty()
                      && provider->revision() == 8,
                  "a provider edit during a query must reject the captured route");
    QueryOptions unsupported;
    unsupported.policies.generic = std::make_shared<NavigationQueryCallbacks>();
    result = provider->findPath({0, 0, 0}, {2, 0, 0}, unsupported);
    ok &= require(result.status == PathStatus::invalidRequest && result.path.empty(),
                  "explicitly unavailable callbacks must be refused");

    QueryOptions options;
    options.search = {SearchAlgorithm::kinematicAStar, Heuristic::manhattan, 1.5F, 18, 1234, true};
    options.traversal = {0.125F, 0.25F, 3, 2, 0.5F, 0.75F};
    options.postProcessing = {false, 2, 0.125F, 0.5F, 123};
    options.trajectory = {3, 4};
    options.hierarchy = {true, 5, 321};
    options.kinematic = {{0, 1, 0}, 0.75F, 0.5F, 0.25F, 2, true, 3, true, {-1, 0, 0}, 0.25F};
    result = provider->findPath({1.25F, 0, 0}, {2, 0, 0}, options);
    ok &= require(result && result.path.points.size() == 2,
                  "all nondefault value fields must reach the C callback");
    auto snapshot = abi_detail::writePathPolicy(options, {1, 2, 3}, {4, 5, 6});
    QueryOptions restored;
    ok &=
        require(abi_detail::readPathPolicy(snapshot, restored), "decode complete policy snapshot");
    restored.traversal.slopeWeight = options.traversal.slopeWeight;
    restored.traversal.actionWeight = options.traversal.actionWeight;
    ok &= require(restored.pathPolicy() == options.pathPolicy(),
                  "round trip preserves every public value");
    snapshot.algorithm = 0;
    ok &= require(!abi_detail::readPathPolicy(snapshot, restored), "reject zero enum");
    snapshot.algorithm = std::numeric_limits<std::uint32_t>::max();
    ok &= require(!abi_detail::readPathPolicy(snapshot, restored), "reject unknown enum");
    QueryCapabilities conflicting;
    conflicting.supported = conflicting.unavailable =
        static_cast<QueryFeatures>(QueryFeature::cancellation);
    ok &= require(!conflicting.valid() && QueryCapabilities{}.valid(),
                  "capability sets must be disjoint");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
