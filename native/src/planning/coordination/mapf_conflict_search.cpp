#include <beyond_the_stars/planning/coordination/mapf_solver.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <queue>
#include <set>
#include <utility>
#include <vector>

#include "beyond_the_stars/planning/coordination/navigation_mapf.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars::mapf_detail {
NavigationMapfResult Solver::run(const NavigationConnectivityGraph& graph) {
    prepare(graph);
    auto root = std::make_shared<TreeNode>();
    root->plans.resize(agents.size());
    for (std::size_t a = 0; a < agents.size(); ++a) {
        root->plans[a] = path(a, {});
        if (!root->plans[a])
            throw Failure(PathStatus::noPath);
        root->cost += root->plans[a]->arrival;
    }
    std::priority_queue<std::shared_ptr<TreeNode>,
                        std::vector<std::shared_ptr<TreeNode>>,
                        TreeGreater>
        open;
    root->collisions = conflicts(*root).count;
    open.push(std::move(root));
    // Constraint order does not change admissible schedules. Retain canonical
    // sets, including exhausted branches, so each is admitted at most once.
    std::set<std::vector<Constraint>, ConstraintSetLess> seen;
    seen.emplace();
    info.highLevelNodes = 1;
    while (!open.empty()) {
        check();
        auto current = open.top();
        open.pop();
        const auto collisions = conflicts(*current);
        const auto& collision = collisions.first;
        if (!collision) {
            NavigationMapfResult result;
            for (std::size_t a = 0; a < agents.size(); ++a) {
                NavigationMapfRoute route;
                route.agent = agents[a].id;
                route.arrivalSeconds =
                    static_cast<double>(current->plans[a]->arrival) * settings.timeStepSeconds;
                for (const auto& move : current->plans[a]->moves) {
                    route.steps.push_back(
                        {snapshot.nodes[move.from].id,
                         snapshot.nodes[move.to].id,
                         move.portal == absent ? std::numeric_limits<std::uint64_t>::max()
                                               : move.portal,
                         static_cast<double>(move.begin) * settings.timeStepSeconds,
                         static_cast<double>(move.end) * settings.timeStepSeconds});
                    const auto points = timed(move);
                    route.points.insert(route.points.end(),
                                        points.points.begin() + (route.points.empty() ? 0 : 1),
                                        points.points.begin()
                                            + static_cast<std::ptrdiff_t>(points.count));
                }
                result.routes.push_back(std::move(route));
            }
            check();
            if (graph.generation() != snapshot.generation)
                throw Failure(PathStatus::staleVolume);
            info.status = PathStatus::success;
            info.sumArrivalSeconds = static_cast<double>(current->cost) * settings.timeStepSeconds;
            result.info = info;
            return result;
        }
        ++info.conflicts;
        if (agents.size() == 2 && info.conflicts == pairMergeConflicts) {
            if (info.highLevelNodes >= settings.maximumHighLevelNodes)
                throw Failure(PathStatus::budgetExceeded);
            ++info.highLevelNodes;
            // Retire the tree before admitting the merged search. Expansion counters
            // are cumulative; the joint state table uses the same low-level quota.
            open = {};
            current.reset();
            auto merged = pairSearch();
            if (!merged)
                throw Failure(PathStatus::noPath);
            open.push(std::move(merged));
            continue;
        }
        // Disjoint split: either the selected move occurs, or it does not.
        // A positive move constrains every other body, including goal holds.
        for (bool positive : {false, true}) {
            const bool firstGoal =
                collision->first.portal == absent
                && collision->first.begin >= current->plans[collision->a]->arrival;
            const bool secondGoal =
                collision->second.portal == absent
                && collision->second.begin >= current->plans[collision->b]->arrival;
            const bool second = !firstGoal
                                && (secondGoal
                                    || collision->second.end - collision->second.begin
                                           > collision->first.end - collision->first.begin);
            const auto agent = second ? collision->b : collision->a;
            const auto move = second ? collision->second : collision->first;
            auto constraints = current->constraints;
            const Constraint extra{
                agent, move.from, move.portal, move.begin, positive, firstGoal || secondGoal};
            constraints.insert(
                std::lower_bound(constraints.begin(), constraints.end(), extra, ConstraintLess{}),
                extra);
            if (seen.contains(constraints))
                continue;
            if (info.highLevelNodes >= settings.maximumHighLevelNodes)
                throw Failure(PathStatus::budgetExceeded);
            seen.insert(constraints);
            auto child = std::make_shared<TreeNode>(*current);
            child->serial = info.highLevelNodes++;
            child->constraints = std::move(constraints);
            bool feasible = true;
            for (std::size_t a = 0; a < agents.size(); ++a) {
                if (canHold(
                        indices.at(agents[a].goal), child->plans[a]->arrival, a, child->constraints)
                    && !std::any_of(
                        child->plans[a]->moves.begin(),
                        child->plans[a]->moves.end(),
                        [&](const auto& m) { return forbidden(m, a, child->constraints); }))
                    continue;
                const auto replacement = path(a, child->constraints);
                if (!replacement) {
                    feasible = false;
                    break;
                }
                child->cost = child->cost - child->plans[a]->arrival + replacement->arrival;
                child->plans[a] = replacement;
            }
            if (!feasible)
                continue;
            child->collisions = conflicts(*child).count;
            if (child->cost == current->cost && child->collisions < collisions.count) {
                // CBS bypass: adopt an equally short path with fewer conflicts, WITHOUT
                // adding its trial constraint. The parent's feasible solution set stays
                // unchanged. Strictly decreasing conflict count prevents bypass cycles.
                // The trial still consumes work/node budgets; its constraint set was not
                // explored and must remain available to a later genuine split.
                seen.erase(child->constraints);
                current->plans = std::move(child->plans);
                current->collisions = child->collisions;
                open.push(std::move(current));
                break;
            }
            open.push(std::move(child));
        }
    }
    throw Failure(PathStatus::noPath);
}
} // namespace beyond_the_stars::mapf_detail
