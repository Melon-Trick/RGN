#include <beyond_the_stars/planning/coordination/mapf_solver.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <queue>
#include <set>
#include <utility>
#include <vector>

#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars::mapf_detail {
std::shared_ptr<TreeNode> Solver::pairSearch() {
    // Merge-and-restart for a two-agent problem. Each state retains the motions
    // currently in flight; only agents reaching a motion endpoint choose again.
    // Charging complete motion durations makes g the sum of planned arrivals.
    std::vector<std::vector<std::size_t>> incoming(snapshot.nodes.size());
    for (std::size_t portal = 0; portal < snapshot.portals.size(); ++portal) {
        check();
        incoming[indices.at(snapshot.portals[portal].to)].push_back(portal);
    }
    std::array<std::vector<std::size_t>, 2> lowerBounds;
    for (std::size_t agent = 0; agent < 2; ++agent) {
        auto& lower = lowerBounds[agent];
        lower.assign(snapshot.nodes.size(), absent);
        using Entry = std::pair<std::size_t, std::size_t>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<>> pending;
        const auto goal = indices.at(agents[agent].goal);
        lower[goal] = 0;
        pending.emplace(0, goal);
        while (!pending.empty()) {
            check();
            const auto [cost, node] = pending.top();
            pending.pop();
            if (lower[node] != cost)
                continue;
            if (info.expandedStates >= settings.maximumExpansions)
                throw Failure(PathStatus::budgetExceeded);
            ++info.expandedStates;
            for (const auto portal : incoming[node]) {
                const auto from = indices.at(snapshot.portals[portal].from);
                const auto steps = duration({from, node, portal, 0, 0}, agent);
                if (steps <= settings.maximumTimeSteps - cost && cost + steps < lower[from]) {
                    lower[from] = cost + steps;
                    pending.emplace(cost + steps, from);
                }
            }
        }
    }
    struct State {
        std::array<Move, 2> moves;
        unsigned finished{};
        std::size_t parent{absent};
    };
    using Key = std::array<std::size_t, 9>;
    std::vector<State> states;
    std::set<Key> discovered;
    std::priority_queue<SearchEntry, std::vector<SearchEntry>, SearchGreater> open;
    const auto add = [&](const State& state) {
        const auto& a = state.moves[0];
        const auto& b = state.moves[1];
        const Key key{
            a.from, a.portal, a.begin, a.end, b.from, b.portal, b.begin, b.end, state.finished};
        if (discovered.contains(key))
            return;
        std::size_t cost{}, estimate{};
        for (std::size_t agent = 0; agent < 2; ++agent) {
            const auto& move = state.moves[agent];
            if ((state.finished & (1U << agent)) != 0) {
                cost += move.begin;
                continue;
            }
            cost += move.end;
            const auto lower = lowerBounds[agent][move.to];
            if (lower > settings.maximumTimeSteps - move.end)
                return;
            estimate += lower;
        }
        if (states.size() >= settings.maximumLowLevelStates)
            throw Failure(PathStatus::budgetExceeded);
        const auto index = states.size();
        states.push_back(state);
        discovered.insert(key);
        open.push({cost + estimate, cost, index});
    };
    State initial;
    for (std::size_t agent = 0; agent < 2; ++agent) {
        const auto start = indices.at(agents[agent].start);
        initial.moves[agent] = {start, start, absent, 0, 0};
    }
    add(initial);
    std::array<std::vector<std::pair<Move, bool>>, 2> options;
    while (!open.empty()) {
        check();
        if (info.expandedStates >= settings.maximumExpansions)
            throw Failure(PathStatus::budgetExceeded);
        ++info.expandedStates;
        const auto current = open.top().index;
        open.pop();
        const auto state = states[current];
        if (state.finished == 3) {
            auto result = std::make_shared<TreeNode>();
            for (std::size_t agent = 0; agent < 2; ++agent) {
                auto plan = retainPlan(
                    state.moves[agent].begin,
                    indices.at(agents[agent].goal),
                    [&](const auto& emit) {
                        for (auto i = current; states[i].parent != absent; i = states[i].parent)
                            if ((states[i].finished & (1U << agent)) == 0
                                && states[i].moves[agent].end
                                       != states[states[i].parent].moves[agent].end)
                                emit(states[i].moves[agent]);
                    });
                result->cost += plan->arrival;
                result->plans.push_back(std::move(plan));
            }
            return result;
        }
        std::size_t tick = settings.maximumTimeSteps;
        for (std::size_t agent = 0; agent < 2; ++agent)
            if ((state.finished & (1U << agent)) == 0)
                tick = std::min(tick, state.moves[agent].end);
        for (auto& choices : options)
            choices.clear();
        for (std::size_t agent = 0; agent < 2; ++agent) {
            const auto& move = state.moves[agent];
            const bool finished = (state.finished & (1U << agent)) != 0;
            if (finished || move.end > tick) {
                options[agent].emplace_back(move, finished);
                continue;
            }
            if (move.to == indices.at(agents[agent].goal))
                options[agent].emplace_back(
                    Move{move.to, move.to, absent, tick, settings.maximumTimeSteps}, true);
            if (tick == settings.maximumTimeSteps)
                continue;
            const auto next = [&](std::size_t portal, std::size_t to) {
                Move candidate{move.to, to, portal, tick, 0};
                const auto steps = portal == absent ? 1 : duration(candidate, agent);
                if (steps <= settings.maximumTimeSteps - tick) {
                    candidate.end = tick + steps;
                    options[agent].emplace_back(candidate, false);
                }
            };
            for (const auto portal : outgoing[move.to]) {
                check();
                next(portal, indices.at(snapshot.portals[portal].to));
            }
            next(absent, move.to);
        }
        for (const auto& a : options[0])
            for (const auto& b : options[1]) {
                check();
                if (!collide(a.first, 0, b.first, 1))
                    add({{a.first, b.first},
                         static_cast<unsigned>(a.second) | (static_cast<unsigned>(b.second) << 1U),
                         current});
            }
    }
    return {};
}
} // namespace beyond_the_stars::mapf_detail
