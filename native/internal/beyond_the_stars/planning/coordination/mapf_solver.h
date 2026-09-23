#pragma once

#include <beyond_the_stars/navigation/foundation/distance.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/coordination/navigation_mapf.h>
#include <beyond_the_stars/planning/core/one_shot_query.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/world/topology/connectivity_snapshot.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <queue>
#include <set>
#include <span>
#include <stdexcept>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars::mapf_detail {
using geometry_detail::distanceDouble;
constexpr auto absent = std::numeric_limits<std::size_t>::max();
constexpr std::size_t pairMergeConflicts = 8;
using Failure = query_detail::QueryFailure;
struct Move {
    std::size_t from{}, to{}, portal{absent}, begin{}, end{};
};
struct Constraint {
    std::size_t agent{}, from{}, portal{absent}, begin{};
    bool positive{};
    // Goal constraints partition final arrival: <= begin (positive), > begin (negative).
    // A positive goal occupies the target continuously through the whole horizon.
    bool goal{};
};
struct ConstraintLess {
    bool operator()(const Constraint& a, const Constraint& b) const {
        return std::tie(a.agent, a.from, a.portal, a.begin, a.positive, a.goal)
               < std::tie(b.agent, b.from, b.portal, b.begin, b.positive, b.goal);
    }
};
struct ConstraintSetLess {
    bool operator()(const std::vector<Constraint>& a, const std::vector<Constraint>& b) const {
        return std::lexicographical_compare(
            a.begin(), a.end(), b.begin(), b.end(), ConstraintLess{});
    }
};
struct Retention {
    std::size_t used{}, maximum{};
};
struct Plan {
    Plan() = default;
    Plan(const Plan&) = delete;
    Plan& operator=(const Plan&) = delete;
    Plan(Plan&&) = delete;
    Plan& operator=(Plan&&) = delete;
    std::vector<Move> moves;
    std::size_t arrival{}, charge{};
    std::shared_ptr<Retention> retention;
    ~Plan() {
        if (retention)
            retention->used -= charge;
    }
};
struct TreeNode {
    std::vector<Constraint> constraints;
    std::vector<std::shared_ptr<const Plan>> plans;
    std::size_t cost{}, collisions{}, serial{};
};
struct TreeGreater {
    bool operator()(const std::shared_ptr<TreeNode>& a, const std::shared_ptr<TreeNode>& b) const {
        if (a->cost != b->cost)
            return a->cost > b->cost;
        return a->collisions != b->collisions ? a->collisions > b->collisions
                                              : a->serial > b->serial;
    }
};
struct SearchState {
    std::size_t node{}, tick{}, parent{absent}, portal{absent};
};
struct SearchEntry {
    std::size_t priority{}, tick{}, index{};
};
struct SearchGreater {
    bool operator()(const SearchEntry& a, const SearchEntry& b) const {
        if (a.priority != b.priority)
            return a.priority > b.priority;
        if (a.tick != b.tick)
            return a.tick > b.tick;
        return a.index > b.index;
    }
};
struct Conflict {
    std::size_t a{}, b{};
    Move first, second;
};
struct ConflictSummary {
    std::optional<Conflict> first;
    std::size_t count{};
};
struct TimedMove {
    std::array<NavigationTimedPoint, 4> points;
    std::size_t count{};
};

class Solver {
public:
    Solver(const NavigationMapfSettings& s,
           const QueryControl& c,
           std::span<const NavigationMapfAgent> a,
           NavigationMapfInfo& i)
        : settings(s), control(c), agents(a), info(i), retained(std::make_shared<Retention>()) {
        retained->maximum = settings.maximumRetainedSteps;
    }
    void check() const {
        const auto status = query_detail::interruptionStatus(control);
        if (status != PathStatus::success)
            throw Failure(status);
    }
    void prepare(const NavigationConnectivityGraph& graph) {
        check();
        if (!connectivity_detail::SnapshotAccess::capture(
                graph, settings.maximumNodes, settings.maximumPortals, snapshot))
            throw Failure(PathStatus::budgetExceeded);
        info.generation = snapshot.generation;
        indices.reserve(snapshot.nodes.size());
        outgoing.resize(snapshot.nodes.size());
        for (std::size_t n = 0; n < snapshot.nodes.size(); ++n) {
            check();
            if (!center(n).finite())
                throw Failure(PathStatus::invalidRequest);
            indices.emplace(snapshot.nodes[n].id, n);
        }
        for (std::size_t p = 0; p < snapshot.portals.size(); ++p) {
            check();
            outgoing[indices.at(snapshot.portals[p].from)].push_back(p);
        }
        std::unordered_set<std::uint64_t> ids;
        for (const auto& a : agents) {
            if (!a.valid() || !ids.insert(a.id).second || !indices.contains(a.start)
                || !indices.contains(a.goal))
                throw Failure(PathStatus::invalidRequest);
        }
        for (std::size_t a = 0; a < agents.size(); ++a)
            for (std::size_t b = a + 1; b < agents.size(); ++b) {
                check();
                const double separation =
                    static_cast<double>(agents[a].radius) + static_cast<double>(agents[b].radius);
                if (distanceDouble(center(indices.at(agents[a].start)),
                                   center(indices.at(agents[b].start)))
                        <= separation
                    || distanceDouble(center(indices.at(agents[a].goal)),
                                      center(indices.at(agents[b].goal)))
                           <= separation)
                    throw Failure(PathStatus::noPath);
            }
    }
    Vec3 center(std::size_t index) const {
        return snapshot.nodes[index].bounds.center();
    }
    std::array<Vec3, 4> geometry(const Move& move) const {
        if (move.portal == absent) {
            const auto p = center(move.from);
            return {p, p, p, p};
        }
        const auto& p = snapshot.portals[move.portal];
        return {center(move.from), p.exit, p.entry, center(move.to)};
    }
    std::size_t duration(const Move& move, std::size_t agent) const {
        const auto points = geometry(move);
        const double d = distanceDouble(points[0], points[1]) + distanceDouble(points[1], points[2])
                         + distanceDouble(points[2], points[3]);
        const double ticks = std::ceil(
            d / (static_cast<double>(agents[agent].maximumSpeed) * settings.timeStepSeconds));
        if (!std::isfinite(ticks) || ticks > static_cast<double>(settings.maximumTimeSteps))
            return settings.maximumTimeSteps + 1;
        return std::max<std::size_t>(1, static_cast<std::size_t>(ticks));
    }
    TimedMove timed(const Move& move) const {
        const auto points = geometry(move);
        const std::array lengths{distanceDouble(points[0], points[1]),
                                 distanceDouble(points[1], points[2]),
                                 distanceDouble(points[2], points[3])};
        const double total = lengths[0] + lengths[1] + lengths[2];
        const double begin = static_cast<double>(move.begin) * settings.timeStepSeconds;
        const double end = static_cast<double>(move.end) * settings.timeStepSeconds;
        TimedMove result;
        result.points[result.count++] = {points[0], begin};
        if (total > 0) {
            double distanceSoFar{};
            for (std::size_t i = 0; i < 2; ++i) {
                distanceSoFar += lengths[i];
                const auto time = std::lerp(begin, end, distanceSoFar / total);
                if (time > result.points[result.count - 1].seconds && time < end)
                    result.points[result.count++] = {points[i + 1], time};
            }
        }
        result.points[result.count++] = {points[3], end};
        return result;
    }
    bool collide(const Move& first, std::size_t a, const Move& second, std::size_t b) const {
        if (first.end < second.begin || second.end < first.begin)
            return false;
        const auto p = timed(first), q = timed(second);
        for (std::size_t u = 0; u + 1 < p.count; ++u)
            for (std::size_t v = 0; v + 1 < q.count; ++v)
                if (coordination_detail::firstConflict(p.points[u],
                                                       p.points[u + 1],
                                                       q.points[v],
                                                       q.points[v + 1],
                                                       static_cast<double>(agents[a].radius)
                                                           + static_cast<double>(agents[b].radius)))
                    return true;
        return false;
    }
    Move requiredMove(const Constraint& c) const {
        Move m{c.from, c.from, c.portal, c.begin, c.begin + 1};
        if (c.goal)
            m.end = settings.maximumTimeSteps;
        if (c.portal != absent) {
            m.to = indices.at(snapshot.portals[c.portal].to);
            m.end = m.begin + duration(m, c.agent);
        }
        return m;
    }
    bool
    forbidden(const Move& m, std::size_t agent, const std::vector<Constraint>& constraints) const {
        return std::any_of(constraints.begin(), constraints.end(), [&](const auto& c) {
            if (!c.positive)
                return !c.goal && c.agent == agent && c.from == m.from && c.portal == m.portal
                       && c.begin == m.begin;
            const auto required = requiredMove(c);
            if (c.agent != agent)
                return collide(m, agent, required, c.agent);
            if (m.end <= required.begin || required.end <= m.begin)
                return false;
            // A goal hold can cover several required unit waits. Every moving
            // interval must match exactly, including its departure time.
            return m.from != required.from || m.portal != required.portal
                   || (m.portal != absent && m.begin != required.begin);
        });
    }
    bool canHold(std::size_t node,
                 std::size_t tick,
                 std::size_t agent,
                 const std::vector<Constraint>& constraints) const {
        return std::none_of(constraints.begin(),
                            constraints.end(),
                            [&](const auto& c) {
                                return !c.positive && c.agent == agent && c.from == node
                                       && c.portal == absent && c.begin >= tick;
                            })
               && !forbidden(
                   {node, node, absent, tick, settings.maximumTimeSteps}, agent, constraints);
    }
    template <class Visit>
    std::shared_ptr<const Plan>
    retainPlan(std::size_t arrival, std::size_t goal, const Visit& reversed) {
        auto count = settings.maximumTimeSteps - arrival;
        reversed([&](const Move&) { ++count; });
        if (count > retained->maximum - retained->used)
            throw Failure(PathStatus::budgetExceeded);
        auto plan = std::make_shared<Plan>();
        plan->arrival = arrival;
        plan->charge = count;
        plan->retention = retained;
        retained->used += count;
        plan->moves.reserve(count);
        reversed([&](const Move& move) { plan->moves.push_back(move); });
        std::reverse(plan->moves.begin(), plan->moves.end());
        for (auto tick = arrival; tick < settings.maximumTimeSteps; ++tick)
            plan->moves.push_back({goal, goal, absent, tick, tick + 1});
        return plan;
    }
    std::shared_ptr<const Plan> path(std::size_t agent,
                                     const std::vector<Constraint>& constraints) {
        check();
        const auto start = indices.at(agents[agent].start), goal = indices.at(agents[agent].goal);
        std::vector<SearchState> states;
        std::unordered_map<std::uint64_t, std::size_t> discovered;
        std::priority_queue<SearchEntry, std::vector<SearchEntry>, SearchGreater> open;
        const auto add = [&](SearchState state) {
            const auto key =
                static_cast<std::uint64_t>(state.tick) * snapshot.nodes.size() + state.node;
            if (discovered.contains(key))
                return;
            if (states.size() >= settings.maximumLowLevelStates)
                throw Failure(PathStatus::budgetExceeded);
            const auto index = states.size();
            states.push_back(state);
            discovered.emplace(key, index);
            const auto lower = std::floor(
                distanceDouble(center(state.node), center(goal))
                / (static_cast<double>(agents[agent].maximumSpeed) * settings.timeStepSeconds));
            const auto remaining = settings.maximumTimeSteps - state.tick;
            if (lower > static_cast<double>(remaining))
                return;
            open.push({state.tick + static_cast<std::size_t>(lower), state.tick, index});
        };
        add({start, 0});
        while (!open.empty()) {
            check();
            if (info.expandedStates >= settings.maximumExpansions)
                throw Failure(PathStatus::budgetExceeded);
            ++info.expandedStates;
            const auto current = open.top().index;
            open.pop();
            const auto state = states[current];
            if (state.node == goal && canHold(goal, state.tick, agent, constraints)) {
                return retainPlan(state.tick, goal, [&](const auto& emit) {
                    for (auto i = current; states[i].parent != absent; i = states[i].parent) {
                        const auto& child = states[i];
                        const auto& parent = states[child.parent];
                        emit(Move{parent.node, child.node, child.portal, parent.tick, child.tick});
                    }
                });
            }
            if (state.tick == settings.maximumTimeSteps)
                continue;
            const auto next = [&](std::size_t portal, std::size_t to) {
                Move move{state.node, to, portal, state.tick, 0};
                const auto steps = portal == absent ? 1 : duration(move, agent);
                if (steps > settings.maximumTimeSteps - state.tick)
                    return;
                move.end = state.tick + steps;
                if (!forbidden(move, agent, constraints))
                    add({to, move.end, current, portal});
            };
            for (auto portal : outgoing[state.node]) {
                check();
                next(portal, indices.at(snapshot.portals[portal].to));
            }
            next(absent, state.node);
        }
        return {};
    }
    ConflictSummary conflicts(const TreeNode& node) const {
        ConflictSummary result;
        for (std::size_t a = 0; a < agents.size(); ++a)
            for (std::size_t b = a + 1; b < agents.size(); ++b) {
                const auto& first = node.plans[a]->moves;
                const auto& second = node.plans[b]->moves;
                std::size_t i{}, j{};
                while (i < first.size() && j < second.size()) {
                    check();
                    if (collide(first[i], a, second[j], b)) {
                        if (!result.first)
                            result.first = Conflict{a, b, first[i], second[j]};
                        ++result.count;
                    }
                    if (first[i].end < second[j].end)
                        ++i;
                    else
                        ++j;
                }
            }
        return result;
    }
    std::shared_ptr<TreeNode> pairSearch();
    NavigationMapfResult run(const NavigationConnectivityGraph& graph);
    const NavigationMapfSettings& settings;
    const QueryControl& control;
    std::span<const NavigationMapfAgent> agents;
    NavigationMapfInfo& info;
    std::shared_ptr<Retention> retained;
    connectivity_detail::Snapshot snapshot;
    std::unordered_map<NavigationTopologyNodeId, std::size_t> indices;
    std::vector<std::vector<std::size_t>> outgoing;
};
} // namespace beyond_the_stars::mapf_detail
