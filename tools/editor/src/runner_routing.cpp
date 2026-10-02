#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <memory>
#include <new>
#include <utility>

#include <bts_editor/runner.h>
#include <bts_editor/scene/document.h>

#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_compute_backend.h"
#include "beyond_the_stars/planning/incremental/navigation_provider_routes.h"
#include "bts_editor/actors/definition.h"
#include "bts_editor/retained_routing.h"

namespace bts_editor {
using namespace beyond_the_stars;
RunnerRoutingCache Runner::routingCache() const {
    RunnerRoutingCache result;
    for (const auto& actor : actors_)
        if (actor.retainedRouting
            && std::ranges::find(result, actor.retainedRouting) == result.end())
            result.push_back(actor.retainedRouting);
    return result;
}
PathResult Runner::findRoute(ActorState& state,
                             const ActorDefinition& definition,
                             Vec3 destination,
                             const QueryOptions& options) try {
    state.retainedInfo = {};
    if (!definition.incremental.useFineGraph) {
        state.retainedRouting.reset();
        return state.groundProvider
                   ? state.groundProvider->findPath(state.position, destination, options)
                   : NavigationPlanner::findPath(
                         *navigation_.volume, state.position, destination, options);
    }
    auto settings = definition.incremental;
    if (routingBudget_)
        settings.memory(routingBudget_);
    const auto compatible = [&](const auto& entry, bool sameGoal = true) {
        return entry && entry->provider->domain() == definition.navigationDomain
               && entry->settings == settings && entry->flow == definition.incrementalFlow
               && (!sameGoal || entry->goal == destination) && entry->policy == options.pathPolicy()
               && entry->custom == options.policies;
    };
    const auto matches = [&](const auto& entry, const ActorState& owner, bool sameGoal = true) {
        return owner.groundProvider == state.groundProvider && compatible(entry, sameGoal);
    };
    std::shared_ptr<const RetainedActorRouting> topologySeed;
    if (matches(state.retainedRouting, state, false))
        topologySeed = state.retainedRouting;
    if (!matches(state.retainedRouting, state)) {
        state.retainedRouting.reset();
        // Live agents bound the retained catalog. No extra per-goal archive grows over time.
        for (const auto& other : actors_)
            if (matches(other.retainedRouting, other)) {
                state.retainedRouting = other.retainedRouting;
                break;
            } else if (!topologySeed && matches(other.retainedRouting, other, false))
                topologySeed = other.retainedRouting;
    }
    if (!state.retainedRouting) {
        std::shared_ptr<const INavigationProvider> provider = state.groundProvider;
        if (!provider && navigation_.volume)
            provider = std::make_shared<VolumeNavigationProvider>(navigation_.volume);
        if (!provider
            || provider->queryCapabilities().support(QueryFeature::retainedFineRouting)
                   != QueryFeatureSupport::supported)
            return {PathStatus::invalidRequest, {}, "Graphe fin indisponible pour ce terrain"};
        auto entry = std::make_shared<RetainedActorRouting>();
        entry->settings = settings;
        entry->flow = definition.incrementalFlow;
        entry->goal = destination;
        entry->policy = options.pathPolicy();
        entry->custom = options.policies;
        entry->provider = std::move(provider);
        if (topologySeed) {
            // Different destinations need independent solver state, but not another capture
            // of the same immutable terrain. A live seed belongs to this exact runner world;
            // retaining its provider avoids rebinding (and recapturing) Volume wrappers.
            entry->provider = topologySeed->provider;
            entry->routes = std::make_shared<NavigationProviderRoutes>(*topologySeed->routes);
        } else {
            for (const auto& seed : routingSeeds_)
                if (compatible(seed)) {
                    entry->routes = std::make_shared<NavigationProviderRoutes>(*seed->routes);
                    if (!entry->routes->source(entry->provider))
                        entry->routes.reset();
                    break;
                }
        }
        if (!entry->routes)
            entry->routes = std::make_shared<NavigationProviderRoutes>(
                entry->provider, entry->settings, entry->flow);
        state.retainedRouting = std::move(entry);
    }
    auto result = state.retainedRouting->routes->find(state.position, destination, options);
    state.retainedInfo = state.retainedRouting->routes->info();
    auto& entry = *state.retainedRouting;
    if (result.status == PathStatus::success && entry.flow && !entry.field)
        entry.field =
            std::make_shared<const NavigationFlowField>(entry.routes->field(destination, options));
    return result;
} catch (const std::bad_alloc&) {
    state.retainedInfo.status = PathStatus::budgetExceeded;
    return {PathStatus::budgetExceeded, {}, "Budget memoire des champs depasse"};
} catch (const NavigationComputeNotSupported& error) {
    state.retainedInfo.status = PathStatus::invalidRequest;
    return {PathStatus::invalidRequest, {}, error.what()};
}
} // namespace bts_editor
