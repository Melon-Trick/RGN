#include <rgn/planning/core/query_capabilities.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/incremental/navigation_provider_graph.h>
#include <rgn/planning/incremental/navigation_provider_routes.h>
#include <rgn/planning/incremental/route_execution.h>
#include <rgn/world/topology/connectivity_snapshot.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "rgn/navigation/foundation/navigation_topology.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/i_navigation_provider.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"
#include "rgn/planning/incremental/navigation_compute_backend.h"
#include "rgn/planning/incremental/navigation_incremental_routes.h"
#include "rgn/world/topology/navigation_connectivity_graph.h"

namespace rgn {
struct NavigationProviderRoutes::Impl {
    std::shared_ptr<const INavigationProvider> provider;
    NavigationIncrementalSettings settings;
    bool flow{};
    mutable std::mutex mutex;
    std::shared_ptr<NavigationConnectivityGraph> graph =
        std::make_shared<NavigationConnectivityGraph>();
    std::shared_ptr<const NavigationProviderGraph> snapshot;
    std::unique_ptr<NavigationIncrementalRoutes> solver;
    std::shared_ptr<RetainedMemoryBudget> budget;
    std::optional<QueryPathPolicy> policy;
    QueryPolicySet custom;
    std::optional<std::uint64_t> revision;
    NavigationTopologyNodeId goal{};
    bool fieldDirty{true};
    bool refreshRequired{true};
    NavigationIncrementalInfo last;
    std::string message;

    bool samePolicy(const QueryOptions& options) const {
        return policy == options.pathPolicy() && custom == options.policies;
    }
    PathStatus fail(PathStatus status, const char* text) {
        last.status = status;
        message = text;
        return status;
    }
    bool configure(const QueryOptions& requested, QueryOptions& options) {
        options = requested;
        if (settings.memoryBudget && options.execution.memoryBudget
            && settings.memoryBudget != options.execution.memoryBudget) {
            fail(PathStatus::invalidRequest, "service and query memory ledgers differ");
            return false;
        }
        if (settings.memoryBudget)
            options.execution.memoryBudget = settings.memoryBudget;
        return true;
    }
    PathStatus prepare(Vec3 target, const QueryOptions& options) {
        message.clear();
        if (!target.finite() || !options.valid() || options.search.allowPartial
            || options.execution.observer)
            return fail(PathStatus::invalidRequest,
                        "fine retained routing requires a complete valid query");
        if (const auto status = query_detail::interruptionStatus(options.execution);
            status != PathStatus::success)
            return fail(status, "fine retained query interrupted");
        const auto current = provider->queryRevision();
        if (!current)
            return fail(PathStatus::staleVolume, "provider publication unavailable");
        const bool changedPolicy = !samePolicy(options) || budget != options.execution.memoryBudget;
        const bool changed = !snapshot || revision != current || changedPolicy;
        if (changed) {
            auto capture = provider->captureRoutingGraph(options, settings);
            if (capture.status != PathStatus::success || !capture.graph) {
                last.status = capture.status == PathStatus::success ? PathStatus::invalidRequest
                                                                    : capture.status;
                message = std::move(capture.message);
                return last.status;
            }
            if (capture.graph->nodes().size() > settings.maximumNodes
                || capture.graph->portals().size() > settings.maximumPortals)
                return fail(PathStatus::budgetExceeded,
                            "provider fine graph exceeds retained quotas");
            if (provider->queryRevision() != current)
                return fail(PathStatus::staleVolume, "provider changed during fine graph capture");
            auto nextGraph =
                changedPolicy ? connectivity_detail::SnapshotAccess::copy(*graph) : graph;
            if (!connectivity_detail::SnapshotAccess::rebuild(*nextGraph,
                                                              capture.graph->nodes(),
                                                              capture.graph->portals(),
                                                              options.execution.memoryBudget))
                return fail(PathStatus::invalidRequest, "invalid provider fine graph");
            if (!solver || changedPolicy) {
                auto effective = settings;
                effective.memory(options.execution.memoryBudget);
                effective.expansions(
                    std::min(settings.maximumExpansions, options.search.maximumExpandedNodes));
                auto replacement =
                    std::make_unique<NavigationIncrementalRoutes>(nextGraph, effective);
                const auto projected = capture.graph->project(target, options);
                if (!projected)
                    return fail(PathStatus::noPath, "fine graph goal projection failed");
                const auto status = incremental_detail::RouteExecution::refresh(
                    *replacement, *projected, options.execution);
                if (status != PathStatus::success)
                    return fail(status, "fine graph refresh refused");
                if (provider->queryRevision() != current)
                    return fail(PathStatus::staleVolume,
                                "provider changed during fine graph capture");
                solver = std::move(replacement);
            }
            graph = std::move(nextGraph);
            budget = options.execution.memoryBudget;
            snapshot = std::move(capture.graph);
            policy = options.pathPolicy();
            custom = options.policies;
            revision = current;
            fieldDirty = true;
            refreshRequired = true;
        }
        const auto projected = snapshot->project(target, options);
        if (!this->current(options))
            return last.status;
        if (!projected)
            return fail(PathStatus::noPath, "fine graph goal projection failed");
        if (refreshRequired || goal != *projected) {
            const auto status =
                incremental_detail::RouteExecution::refresh(*solver, *projected, options.execution);
            last = solver->info();
            fieldDirty = true;
            if (status != PathStatus::success)
                return fail(status, "fine graph refresh refused");
            goal = *projected;
            refreshRequired = false;
        }
        return PathStatus::success;
    }
    bool current(const QueryOptions& options) {
        const auto status = query_detail::interruptionStatus(options.execution);
        if (status != PathStatus::success) {
            fail(status, "fine retained query interrupted");
            return false;
        }
        if (provider->queryRevision() != revision) {
            fail(PathStatus::staleVolume, "provider changed during fine retained query");
            return false;
        }
        return true;
    }
};

NavigationProviderRoutes::NavigationProviderRoutes(
    std::shared_ptr<const INavigationProvider> provider,
    const NavigationIncrementalSettings& settings,
    bool flow)
    : impl_(std::make_unique<Impl>()) {
    if (!provider || !provider->valid() || !settings.valid())
        throw std::invalid_argument("invalid fine retained routing configuration");
    settings.requireSupportedCompute();
    if (settings.computeBackend != NavigationComputeBackend::cpu) {
        const auto capabilities =
            navigationComputeCapabilities(settings.computeBackend, settings.algorithm);
        if (capabilities.support != NavigationComputeSupport::supported)
            throw NavigationComputeNotSupported(capabilities.message);
    }
    impl_->provider = std::move(provider);
    impl_->settings = settings;
    impl_->flow = flow;
}
NavigationProviderRoutes::~NavigationProviderRoutes() = default;
NavigationProviderRoutes::NavigationProviderRoutes(const NavigationProviderRoutes& other)
    : impl_(std::make_unique<Impl>()) {
    std::lock_guard lock(other.impl_->mutex);
    const auto& source = *other.impl_;
    impl_->provider = source.provider;
    impl_->settings = source.settings;
    impl_->flow = source.flow;
    impl_->graph = connectivity_detail::SnapshotAccess::copy(*source.graph);
    impl_->snapshot = source.snapshot;
    if (source.solver)
        impl_->solver.reset(new NavigationIncrementalRoutes(*source.solver, impl_->graph));
    impl_->budget = source.budget;
    impl_->policy = source.policy;
    impl_->custom = source.custom;
    impl_->revision = source.revision;
    impl_->goal = source.goal;
    impl_->fieldDirty = source.fieldDirty;
    impl_->refreshRequired = source.refreshRequired;
    impl_->last = source.last;
    impl_->message = source.message;
}
NavigationIncrementalInfo NavigationProviderRoutes::info() const {
    std::lock_guard lock(impl_->mutex);
    return impl_->last;
}
bool NavigationProviderRoutes::source(std::shared_ptr<const INavigationProvider> provider) {
    std::lock_guard lock(impl_->mutex);
    if (!provider || !provider->valid() || provider->domain() != impl_->provider->domain()
        || provider->queryCapabilities().support(QueryFeature::retainedFineRouting)
               != QueryFeatureSupport::supported)
        return false;
    if (provider == impl_->provider)
        return true;
    impl_->provider = std::move(provider);
    impl_->snapshot.reset();
    impl_->revision.reset();
    impl_->refreshRequired = true;
    impl_->fieldDirty = true;
    impl_->last = {};
    return true;
}
void NavigationProviderRoutes::clear() {
    std::lock_guard lock(impl_->mutex);
    impl_->solver.reset();
    impl_->snapshot.reset();
    impl_->graph->clear();
    impl_->budget.reset();
    impl_->policy.reset();
    impl_->custom = {};
    impl_->revision.reset();
    impl_->goal = 0;
    impl_->last = {};
    impl_->fieldDirty = true;
    impl_->refreshRequired = true;
}
PathResult NavigationProviderRoutes::find(Vec3 start, Vec3 goal, const QueryOptions& requested) {
    std::lock_guard lock(impl_->mutex);
    auto& state = *impl_;
    try {
        QueryOptions options;
        if (!state.configure(requested, options))
            return {state.last.status, {}, state.message};
        if (!start.finite())
            return {state.fail(PathStatus::invalidRequest, "invalid fine graph start"),
                    {},
                    state.message};
        if (state.prepare(goal, options) != PathStatus::success)
            return {state.last.status, {}, state.message};
        const auto source = state.snapshot->project(start, options);
        if (!state.current(options))
            return {state.last.status, {}, state.message};
        if (!source)
            return {state.fail(PathStatus::noPath, "fine graph start projection failed"),
                    {},
                    state.message};
        std::size_t fieldExpansions{};
        if (state.flow && state.fieldDirty) {
            const auto field =
                incremental_detail::RouteExecution::field(*state.solver, options.execution);
            state.last = field.info;
            if (field.info.status != PathStatus::success)
                return {state.last.status, {}, "fine flow repair refused"};
            fieldExpansions = field.info.expandedNodes;
            state.fieldDirty = false;
        }
        const auto route =
            incremental_detail::RouteExecution::find(*state.solver, *source, options.execution);
        state.last = route.info;
        state.last.expandedNodes += fieldExpansions;
        if (route.info.status != PathStatus::success)
            return {route.info.status, {}, "fine retained route unavailable"};
        auto result = state.snapshot->materialize(
            start, goal, route.route, state.last.expandedNodes, options);
        if (!state.current(options))
            return {state.last.status, {}, state.message};
        state.last.status = result.status;
        return result;
    } catch (const std::bad_alloc&) {
        return {state.fail(PathStatus::budgetExceeded, "fine retained allocation refused"),
                {},
                state.message};
    }
}
NavigationFlowField NavigationProviderRoutes::field(Vec3 goal, const QueryOptions& requested) {
    std::lock_guard lock(impl_->mutex);
    auto& state = *impl_;
    try {
        QueryOptions options;
        if (!state.configure(requested, options))
            return {state.last, {}};
        if (state.prepare(goal, options) != PathStatus::success)
            return {state.last, {}};
        auto result = incremental_detail::RouteExecution::field(*state.solver, options.execution);
        state.last = result.info;
        if (!state.current(options))
            return {state.last, {}};
        if (result.info.status == PathStatus::success)
            state.fieldDirty = false;
        return result;
    } catch (const std::bad_alloc&) {
        state.fail(PathStatus::budgetExceeded, "fine field allocation refused");
        return {state.last, {}};
    }
}
} // namespace rgn
