#include "beyond_the_stars/planning/coordination/navigation_mapf.h"

#include <beyond_the_stars/planning/coordination/mapf_solver.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/one_shot_query.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars {
bool NavigationMapfSettings::valid() const noexcept {
    return maximumAgents > 0 && maximumNodes > 0 && maximumPortals > 0 && maximumTimeSteps > 0
           && maximumTimeSteps < std::numeric_limits<std::uint32_t>::max()
           && maximumHighLevelNodes > 0 && maximumLowLevelStates > 0 && maximumExpansions > 0
           && maximumRetainedSteps > 0
           && maximumNodes <= std::numeric_limits<std::uint64_t>::max() / (maximumTimeSteps + 1)
           && maximumAgents <= std::numeric_limits<std::size_t>::max() / maximumTimeSteps
           && std::isfinite(timeStepSeconds) && timeStepSeconds > 0
           && std::isfinite(timeStepSeconds * static_cast<double>(maximumTimeSteps));
}
namespace {
NavigationMapfResult solveMultiAgentRoutes(const NavigationConnectivityGraph& graph,
                                           std::span<const NavigationMapfAgent> agents,
                                           const NavigationMapfSettings& settings,
                                           const QueryControl& control) {
    NavigationMapfResult result;
    if (!settings.valid() || agents.empty())
        return result;
    if (agents.size() > settings.maximumAgents) {
        result.info.status = PathStatus::budgetExceeded;
        return result;
    }
    try {
        return mapf_detail::Solver(settings, control, agents, result.info).run(graph);
    } catch (const mapf_detail::Failure& failure) {
        result.info.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.info.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.info.status = PathStatus::budgetExceeded;
    }
    if (result.info.generation != 0 && graph.generation() != result.info.generation
        && result.info.status != PathStatus::cancelled
        && result.info.status != PathStatus::timedOut)
        result.info.status = PathStatus::staleVolume;
    return result;
}
} // namespace
struct NavigationMapf::Impl {
    std::shared_ptr<const NavigationConnectivityGraph> graph;
    NavigationMapfSettings settings;
    std::vector<NavigationMapfAgent> agents;
    query_detail::OneShotQuery execution;
    NavigationMapfResult output;
};
NavigationMapf::NavigationMapf(std::shared_ptr<const NavigationConnectivityGraph> graph,
                               NavigationMapfSettings settings)
    : impl_(std::make_unique<Impl>()) {
    if (!graph || !settings.valid())
        throw std::invalid_argument("invalid MAPF graph/settings");
    impl_->graph = std::move(graph);
    impl_->settings = settings;
}
NavigationMapf::~NavigationMapf() = default;
bool NavigationMapf::add(NavigationMapfAgent agent) {
    if (impl_->execution.started() || impl_->agents.size() >= impl_->settings.maximumAgents
        || !agent.valid()
        || std::any_of(impl_->agents.begin(), impl_->agents.end(), [&](const auto& old) {
               return old.id == agent.id;
           }))
        return false;
    impl_->agents.push_back(agent);
    return true;
}
bool NavigationMapf::execute(double timeoutSeconds) {
    return impl_->execution.execute(timeoutSeconds, [&](const QueryControl& control) {
        impl_->output =
            solveMultiAgentRoutes(*impl_->graph, impl_->agents, impl_->settings, control);
    });
}
void NavigationMapf::cancel() noexcept {
    impl_->execution.cancel();
}
const NavigationMapfResult* NavigationMapf::result() const noexcept {
    return impl_->execution.completed() ? &impl_->output : nullptr;
}
} // namespace beyond_the_stars
