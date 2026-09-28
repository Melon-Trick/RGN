#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>

#include <memory>
#include <utility>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>

#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_provider_routes.h"
#include "bts_editor/retained_routing.h"

namespace bts_editor {
using namespace beyond_the_stars;
PathResult Runner::findRoute(ActorState& state,
                             const ActorDefinition& definition,
                             Vec3 destination,
                             const QueryOptions& options) {
    state.retainedInfo = {};
    if (!definition.incremental.useFineGraph) {
        state.retainedRouting.reset();
        return state.groundProvider
                   ? state.groundProvider->findPath(state.position, destination, options)
                   : NavigationPlanner::findPath(*volume_, state.position, destination, options);
    }
    const auto matches = [&](const std::shared_ptr<RetainedActorRouting>& entry,
                             const ActorState& owner) {
        return entry && owner.groundProvider == state.groundProvider
               && entry->settings == definition.incremental
               && entry->flow == definition.incrementalFlow && entry->goal == destination
               && entry->policy == options.pathPolicy() && entry->custom == options.policies;
    };
    if (!matches(state.retainedRouting, state)) {
        state.retainedRouting.reset();
        // Live agents bound the retained catalog. No extra per-goal archive grows over time.
        for (const auto& other : actors_)
            if (matches(other.retainedRouting, other)) {
                state.retainedRouting = other.retainedRouting;
                break;
            }
    }
    if (!state.retainedRouting) {
        std::shared_ptr<const INavigationProvider> provider = state.groundProvider;
        if (!provider && volume_)
            provider = std::make_shared<VolumeNavigationProvider>(volume_);
        if (!provider
            || provider->queryCapabilities().support(QueryFeature::retainedFineRouting)
                   != QueryFeatureSupport::supported)
            return {PathStatus::invalidRequest, {}, "Graphe fin indisponible pour ce terrain"};
        auto entry = std::make_shared<RetainedActorRouting>();
        entry->settings = definition.incremental;
        entry->flow = definition.incrementalFlow;
        entry->goal = destination;
        entry->policy = options.pathPolicy();
        entry->custom = options.policies;
        entry->provider = std::move(provider);
        entry->routes = std::make_shared<NavigationProviderRoutes>(
            entry->provider, entry->settings, entry->flow);
        state.retainedRouting = std::move(entry);
    }
    auto result = state.retainedRouting->routes->find(state.position, destination, options);
    state.retainedInfo = state.retainedRouting->routes->info();
    return result;
}
} // namespace bts_editor
