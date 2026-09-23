#include <beyond_the_stars/planning/coordination/navigation_mapf.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <queue>
#include <ratio>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"
#include "connectivity_corpus_support.h"
using namespace beyond_the_stars;
namespace {
NavigationMapfResult solve(NavigationConnectivityGraph& graph,
                           std::span<const NavigationMapfAgent> agents,
                           const NavigationMapfSettings& settings) {
    auto borrowed = std::shared_ptr<const NavigationConnectivityGraph>(&graph, [](const auto*) {});
    NavigationMapf job(borrowed, settings);
    for (const auto& agent : agents)
        if (!job.add(agent))
            throw std::runtime_error("agent admission");
    if (!job.execute())
        throw std::runtime_error("execute");
    return *job.result();
}

int gridRow(int position) {
    return position / 3;
}
template <std::size_t N>
bool finished(const std::array<int, N>& state, std::size_t agent) {
    return (static_cast<unsigned>(state[N - 2]) & (1U << agent)) != 0;
}
std::vector<int> choices(int p, bool finished) {
    std::vector<int> out{p};
    if (!finished)
        for (int q = 0; q < 9; ++q)
            if (std::abs(p % 3 - q % 3) + std::abs(p / 3 - q / 3) == 1)
                out.push_back(q);
    return out;
}
bool separated(int a, int b, int c, int d) {
    const double x = a % 3 - b % 3, y = gridRow(a) - gridRow(b);
    const double dx = (c % 3 - d % 3) - x, dy = (gridRow(c) - gridRow(d)) - y;
    const double speed = dx * dx + dy * dy;
    const double t = speed > 0 ? std::clamp(-(x * dx + y * dy) / speed, 0., 1.) : 0.;
    return (x + t * dx) * (x + t * dx) + (y + t * dy) * (y + t * dy) > .04;
}
template <std::size_t N>
int oracle(std::array<int, N> start, std::array<int, N> goal) {
    using State = std::array<int, N + 2>; // positions, finished mask, time
    using Entry = std::pair<int, State>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
    std::map<State, int> best;
    const auto add = [&](State s, int cost) {
        auto [i, inserted] = best.emplace(s, cost);
        if (inserted || cost < i->second) {
            i->second = cost;
            open.push({cost, s});
        }
    };
    State initial{};
    std::copy(start.begin(), start.end(), initial.begin());
    add(initial, 0);
    while (!open.empty()) {
        auto [cost, s] = open.top();
        open.pop();
        if (cost != best.at(s))
            continue;
        if (s[N] == static_cast<int>((1U << N) - 1))
            return cost;
        for (std::size_t a = 0; a < N; ++a)
            if (!finished(s, a) && s[a] == goal[a]) {
                auto done = s;
                done[N] = static_cast<int>(static_cast<unsigned>(done[N]) | (1U << a));
                add(done, cost);
            }
        if (s[N + 1] == 8)
            continue;
        auto next = s;
        ++next[N + 1];
        int stepCost{};
        for (std::size_t a = 0; a < N; ++a)
            stepCost += finished(s, a) ? 0 : 1;
        const auto enumerate = [&](auto&& self, std::size_t a) -> void {
            if (a == N) {
                add(next, cost + stepCost);
                return;
            }
            for (int p : choices(s[a], finished(s, a))) {
                bool clear = true;
                for (std::size_t b = 0; b < a; ++b)
                    clear = clear && separated(s[a], s[b], p, next[b]);
                if (clear) {
                    next[a] = p;
                    self(self, a + 1);
                }
            }
        };
        enumerate(enumerate, 0);
    }
    return -1;
}
int jointSpace() {
    NavigationConnectivityGraph graph;
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    for (std::uint64_t a = 0; a < 9; ++a) {
        Vec3 p{static_cast<float>(a % 3), static_cast<float>(gridRow(static_cast<int>(a))), 0};
        nodes.push_back({a + 1, {p, p}});
        for (auto b : choices(static_cast<int>(a), false))
            if (a != static_cast<std::uint64_t>(b)) {
                Vec3 q{static_cast<float>(b % 3), static_cast<float>(gridRow(b)), 0};
                portals.push_back({a + 1, static_cast<std::uint64_t>(b + 1), p, q, 0, 0});
            }
    }
    if (!graph.rebuild(nodes, portals))
        return 1;
    NavigationMapfSettings settings;
    settings.timeStepSeconds = 1;
    settings.maximumTimeSteps = 8;
    std::size_t checked{};
    for (int a = 0; a < 9; ++a)
        for (int b = 0; b < 9; ++b)
            if (a != b) {
                for (int c = 0; c < 9; ++c)
                    for (int d = 0; d < 9; ++d) {
                        if (c == d)
                            continue;
                        const std::array<NavigationMapfAgent, 2> agents{
                            {{1,
                              static_cast<std::uint64_t>(a + 1),
                              static_cast<std::uint64_t>(c + 1),
                              .1F,
                              1},
                             {2,
                              static_cast<std::uint64_t>(b + 1),
                              static_cast<std::uint64_t>(d + 1),
                              .1F,
                              1}}};
                        const auto expected = oracle<2>({a, b}, {c, d});
                        const auto actual = solve(graph, agents, settings);
                        if (actual.info.status != PathStatus::success
                            || actual.info.sumArrivalSeconds != expected) {
                            std::cerr << a << ',' << b << " -> " << c << ',' << d
                                      << " expected=" << expected
                                      << " actual=" << actual.info.sumArrivalSeconds
                                      << " status=" << static_cast<int>(actual.info.status) << '\n';
                            return 2;
                        }
                        NavigationReservations reservations;
                        if (reservations.advance(graph.generation(), 0)
                            != ReservationStatus::success)
                            return 3;
                        for (std::size_t i = 0; i < agents.size(); ++i)
                            if (reservations
                                    .reserve(graph.generation(),
                                             agents[i].id,
                                             agents[i].radius,
                                             actual.routes[i].points)
                                    .status
                                != ReservationStatus::success)
                                return 4;
                        ++checked;
                    }
            }
    for (const auto& start : {std::array{0, 2, 7}, std::array{1, 4, 8}, std::array{0, 4, 8}})
        for (const auto& goal : {std::array{8, 6, 1}, std::array{2, 4, 6}, std::array{7, 0, 2}}) {
            std::array<NavigationMapfAgent, 3> agents{};
            for (std::size_t a = 0; a < agents.size(); ++a)
                agents[a] = {a + 1,
                             static_cast<std::uint64_t>(start[a] + 1),
                             static_cast<std::uint64_t>(goal[a] + 1),
                             .1F,
                             1};
            const auto expected = oracle(start, goal);
            const auto actual = solve(graph, agents, settings);
            if (expected < 0 ? actual.info.status != PathStatus::noPath
                             : actual.info.status != PathStatus::success
                                   || actual.info.sumArrivalSeconds != expected)
                return 5;
            NavigationReservations reservations;
            if (reservations.advance(graph.generation(), 0) != ReservationStatus::success)
                return 6;
            for (const auto& route : actual.routes)
                if (reservations.reserve(graph.generation(), route.agent, .1F, route.points).status
                    != ReservationStatus::success)
                    return 7;
            ++checked;
        }
    std::cout << "joint-space comparisons=" << checked << '\n';
    return 0;
}

void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
std::shared_ptr<NavigationConnectivityGraph> crossing() {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    const std::array<Vec3, 5> p{{{-2, 0, 0}, {0, 0, 0}, {2, 0, 0}, {0, -2, 0}, {0, 2, 0}}};
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    nodes.reserve(p.size());
    for (std::size_t i = 0; i < p.size(); ++i)
        nodes.push_back({i + 1, {p[i], p[i]}});
    for (auto i : {1ULL, 3ULL, 4ULL, 5ULL}) {
        portals.push_back({i, 2, p[i - 1], p[1], 0, 0});
        portals.push_back({2, i, p[1], p[i - 1], 0, 0});
    }
    require(graph->rebuild(nodes, portals), "crossing graph");
    return graph;
}
void boundaries() {
    auto graph = crossing();
    const std::array<NavigationMapfAgent, 2> agents{{{1, 1, 3, .3F, 2}, {2, 4, 5, .3F, 2}}};
    const auto config = NavigationMapfSettings{}.horizon(32);
    const auto result = solve(*graph, agents, config);
    require(result.info.status == PathStatus::success && result.info.sumArrivalSeconds == 4.5
                && result.info.conflicts > 0,
            "crossing must be coordinated");
    NavigationReservations reservations;
    require(reservations.advance(graph->generation(), 0) == ReservationStatus::success, "clock");
    for (std::size_t a = 0; a < agents.size(); ++a) {
        const auto& path = result.routes[a].points;
        require(path.back().seconds == 8, "goal held through horizon");
        require(
            reservations.reserve(graph->generation(), agents[a].id, agents[a].radius, path).status
                == ReservationStatus::success,
            "continuous collision rejection");
        for (std::size_t i = 1; i < path.size(); ++i)
            require(static_cast<double>(distance(path[i - 1].position, path[i].position))
                            / (path[i].seconds - path[i - 1].seconds)
                        <= static_cast<double>(agents[a].maximumSpeed) + 1.e-6,
                    "agent speed exceeded");
    }
    for (const auto& limited : {NavigationMapfSettings{}.nodes(4),
                                NavigationMapfSettings{}.portals(2),
                                NavigationMapfSettings{}.highLevelNodes(1),
                                NavigationMapfSettings{}.lowLevelStates(1),
                                NavigationMapfSettings{}.expansions(1),
                                NavigationMapfSettings{}.retainedSteps(1)}) {
        const auto refused = solve(*graph, agents, limited);
        require(refused.info.status == PathStatus::budgetExceeded && refused.routes.empty(),
                "budget publishes no schedules");
    }
    const auto shortHorizon = solve(*graph, agents, NavigationMapfSettings{}.horizon(1));
    require(shortHorizon.info.status == PathStatus::noPath && shortHorizon.routes.empty(),
            "finite horizon refusal");
    NavigationMapf cancelled(graph, config);
    require(cancelled.add(agents[0]), "cancel agent");
    cancelled.cancel();
    require(cancelled.execute() && cancelled.result()->info.status == PathStatus::cancelled
                && cancelled.result()->routes.empty(),
            "pre-cancelled job");
    NavigationMapf timed(graph, config);
    require(timed.add(agents[0]), "timeout agent");
    require(timed.execute(1.e-20) && timed.result()->info.status == PathStatus::timedOut,
            "expired deadline");
    NavigationMapf once(graph, config);
    require(!once.result(), "not ready");
    require(once.add(agents[0]) && !once.add(agents[0]), "duplicate IDs refused");
    require(!once.execute(-1) && once.add(agents[1]), "invalid timeout leaves job open");
    graph.reset();
    require(once.execute() && once.result()->info.status == PathStatus::success,
            "retained graph ownership");
    require(!once.add(agents[0]) && !once.execute(), "one-shot lifecycle");
}
void spatialBodies() {
    // These edges cross in XY without sharing a graph vertex. Collision checks
    // must use the whole 3D trajectory and each agent's body, not node identity.
    for (const float scale : {.125F, 1.F, 128.F}) {
        for (const float altitude : {0.F, 2.F}) {
            NavigationConnectivityGraph graph;
            const std::array<Vec3, 4> positions{{{-2 * scale, 0, 0},
                                                 {2 * scale, 0, 0},
                                                 {0, -2 * scale, altitude * scale},
                                                 {0, 2 * scale, altitude * scale}}};
            std::vector<NavigationConnectivityNode> nodes;
            nodes.reserve(positions.size());
            for (std::size_t i = 0; i < positions.size(); ++i)
                nodes.push_back({i + 1, {positions[i], positions[i]}});
            const std::array<NavigationPortal, 2> portals{
                {{1, 2, positions[0], positions[1], 0, 71},
                 {3, 4, positions[2], positions[3], 0, 72}}};
            require(graph.rebuild(nodes, portals), "overpass graph");
            const std::array<NavigationMapfAgent, 2> agents{
                {{1, 1, 2, .2F * scale, 2 * scale}, {2, 3, 4, .8F * scale, 4 * scale}}};
            const auto result = solve(graph, agents, NavigationMapfSettings{}.horizon(24));
            require(result.info.status == PathStatus::success, "spatial crossing schedule");
            if (altitude == 0)
                require(result.info.conflicts > 0 && result.info.sumArrivalSeconds > 3,
                        "unequal bodies require delay at XY intersection");
            else
                require(result.info.conflicts == 0 && result.info.sumArrivalSeconds == 3,
                        "separated 3D crossing needs no delay");
            NavigationReservations reservations;
            require(reservations.advance(graph.generation(), 0) == ReservationStatus::success,
                    "spatial reservation clock");
            for (std::size_t a = 0; a < agents.size(); ++a) {
                const auto& route = result.routes[a];
                require(
                    reservations
                            .reserve(
                                graph.generation(), agents[a].id, agents[a].radius, route.points)
                            .status
                        == ReservationStatus::success,
                    "spatial continuous clearance");
                for (std::size_t i = 1; i < route.points.size(); ++i)
                    require(static_cast<double>(
                                distance(route.points[i - 1].position, route.points[i].position))
                                    / (route.points[i].seconds - route.points[i - 1].seconds)
                                <= static_cast<double>(agents[a].maximumSpeed) * 1.000001,
                            "individual spatial speed limit");
            }
        }
    }
}
void mergedPairs() {
    NavigationConnectivityGraph graph;
    const std::array<Vec3, 4> points{{{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}}};
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    for (std::size_t i = 0; i < points.size(); ++i) {
        nodes.push_back({i + 1, {points[i], points[i]}});
        const auto next = (i + 1) % points.size();
        portals.push_back({i + 1, next + 1, points[i], points[next], 0, 0});
        portals.push_back({next + 1, i + 1, points[next], points[i], 0, 0});
    }
    require(graph.rebuild(nodes, portals), "ring graph");
    const auto config = NavigationMapfSettings{}.horizon(12).timeStep(1).highLevelNodes(512);
    for (const bool reverse : {false, true}) {
        const std::array<NavigationMapfAgent, 2> agents{
            {{1, reverse ? 2U : 1U, reverse ? 1U : 2U, .1F, .5F},
             {2, reverse ? 1U : 2U, reverse ? 2U : 1U, .2F, 1.F / 3}}};
        const auto result = solve(graph, agents, config);
        // One body must traverse the other three edges. The faster one takes six
        // ticks while the slower crosses directly in three; a wait cannot do better.
        require(result.info.status == PathStatus::success && result.info.sumArrivalSeconds == 9,
                "asynchronous unequal-speed ring optimum");
        NavigationReservations reservations;
        require(reservations.advance(graph.generation(), 0) == ReservationStatus::success,
                "ring clock");
        for (std::size_t a = 0; a < agents.size(); ++a)
            require(reservations
                            .reserve(graph.generation(),
                                     agents[a].id,
                                     agents[a].radius,
                                     result.routes[a].points)
                            .status
                        == ReservationStatus::success,
                    "merged schedules retain continuous body clearance");
    }
    require(graph.rebuild(std::span(nodes).first(2), std::span(portals).first(2)),
            "sealed passage");
    const std::array<NavigationMapfAgent, 2> trapped{{{1, 1, 2, .1F, 1}, {2, 2, 1, .1F, 1}}};
    const auto impossible = solve(graph, trapped, config);
    require(impossible.info.status == PathStatus::noPath && impossible.routes.empty(),
            "joint search proves an unswappable passage has no schedule");
    require(impossible.info.conflicts == 8, "exercise merged search after repeated conflicts");
    for (const auto& limited :
         {NavigationMapfSettings(config).expansions(impossible.info.expandedStates - 1),
          NavigationMapfSettings(config).horizon(128).lowLevelStates(64)}) {
        const auto refusal = solve(graph, trapped, limited);
        require(refusal.info.status == PathStatus::budgetExceeded && refusal.routes.empty()
                    && refusal.info.conflicts == 8,
                "merged search must honor cumulative work and state quotas");
    }
}
void concurrentCancellation() {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    nodes.reserve(5000);
    portals.reserve(9998);
    for (std::uint64_t i = 1; i <= 5000; ++i) {
        const Vec3 position{static_cast<float>(i), 0, 0};
        nodes.push_back({i, {position, position}});
        if (i > 1) {
            const Vec3 previous{static_cast<float>(i - 1), 0, 0};
            portals.push_back({i - 1, i, previous, position, 0, 0});
            portals.push_back({i, i - 1, position, previous, 0, 0});
        }
    }
    require(graph->rebuild(nodes, portals), "cancellation graph");
    NavigationMapf job(graph, NavigationMapfSettings{}.horizon(10000).timeStep(1));
    require(job.add({1, 1, 5000, .1F, 1}) && job.add({2, 5000, 1, .1F, 1}), "cancellation agents");
    auto execution = std::async(std::launch::async, [&] { return job.execute(10); });
    require(execution.wait_for(std::chrono::milliseconds(1)) == std::future_status::timeout,
            "search must remain pending before cancellation");
    job.cancel();
    require(execution.get() && job.result()->info.status == PathStatus::cancelled
                && job.result()->routes.empty(),
            "concurrent cancellation publishes no route");
}
} // namespace
namespace {
void corpus(const std::filesystem::path& source, const std::filesystem::path& output) {
    // Retained successful cases may not regress into a quota/no-path refusal.
    // Previously refused cases may improve without changing these expectations.
    constexpr auto dungeon = std::to_array<std::pair<int, std::size_t>>(
        {{0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 6}, {0, 7}, {0, 8}, {0, 10}, {0, 11},
         {1, 0}, {1, 1}, {1, 2}, {1, 3}, {1, 4}, {1, 6}, {1, 7}, {1, 8}, {1, 10}, {1, 11}});
    constexpr auto undulating = std::to_array<std::pair<int, std::size_t>>({{0, 0},
                                                                            {0, 1},
                                                                            {0, 2},
                                                                            {0, 3},
                                                                            {0, 5},
                                                                            {0, 6},
                                                                            {0, 8},
                                                                            {0, 9},
                                                                            {0, 10},
                                                                            {0, 11},
                                                                            {1, 0},
                                                                            {1, 1},
                                                                            {1, 2},
                                                                            {1, 5},
                                                                            {1, 6},
                                                                            {1, 9},
                                                                            {1, 10},
                                                                            {1, 11}});
    const std::span<const std::pair<int, std::size_t>> successful =
        source.filename() == "dungeon.obj"
            ? std::span<const std::pair<int, std::size_t>>(dungeon)
            : std::span<const std::pair<int, std::size_t>>(undulating);
    const auto mesh = bts_scene::readObj(source);
    auto topology = topology_test::build(mesh.triangles);
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    require(graph->rebuild(topology.nodes, topology.portals), "external graph");
    std::size_t arrived{}, refused{}, conflicts{};
    std::ofstream csv(output);
    require(static_cast<bool>(csv), "external CSV");
    csv << "phase,case,agent,time,x,y,z,status,arrival,conflicts,expansions,high_level_nodes,solve_"
           "ms\n"
        << std::setprecision(9);
    const auto originals = topology.portals;
    const auto stride = std::max<std::size_t>(1, originals.size() / 12);
    for (std::size_t trial = 0; trial < 12 && trial * stride < originals.size(); ++trial) {
        const auto& portal = originals[trial * stride];
        const auto from = topology.nodes[static_cast<std::size_t>(portal.from - 1)].bounds.center();
        const auto to = topology.nodes[static_cast<std::size_t>(portal.to - 1)].bounds.center();
        const auto span = distance(from, to);
        if (span <= .01F)
            continue;
        const auto speed =
            std::max(1.F,
                     2
                         * (distance(from, portal.exit) + distance(portal.exit, portal.entry)
                            + distance(portal.entry, to)));
        const auto radius = std::min(.1F, span * .05F);
        const std::array<NavigationMapfAgent, 2> agents{
            {{1, portal.from, portal.to, radius, speed},
             {2, portal.to, portal.from, radius, speed}}};
        for (int phase = 0; phase < 2; ++phase) {
            topology.portals = originals;
            if (phase == 1)
                std::erase_if(topology.portals, [&](const auto& edge) {
                    return (edge.from == portal.from && edge.to == portal.to)
                           || (edge.from == portal.to && edge.to == portal.from);
                });
            require(graph->rebuild(topology.nodes, topology.portals), "external edited graph");
            const auto publishedPortals = graph->portals();
            const auto started = std::chrono::steady_clock::now();
            const auto result =
                solve(*graph, agents, NavigationMapfSettings{}.horizon(32).highLevelNodes(512));
            const auto elapsed = std::chrono::duration<double, std::milli>(
                                     std::chrono::steady_clock::now() - started)
                                     .count();
            conflicts += result.info.conflicts;
            if (result.info.status != PathStatus::success) {
                std::cerr << "refused phase=" << phase << " case=" << trial
                          << " status=" << static_cast<int>(result.info.status)
                          << " nodes=" << result.info.highLevelNodes
                          << " expanded=" << result.info.expandedStates
                          << " conflicts=" << result.info.conflicts << '\n';
                require(result.routes.empty()
                            && (result.info.status == PathStatus::noPath
                                || result.info.status == PathStatus::budgetExceeded),
                        "external refusal contract");
                ++refused;
                csv << phase << ',' << trial << ",0,0,0,0,0,"
                    << static_cast<int>(result.info.status) << ",0," << result.info.conflicts << ','
                    << result.info.expandedStates << ',' << result.info.highLevelNodes << ','
                    << elapsed << '\n';
                require(std::find(successful.begin(), successful.end(), std::pair{phase, trial})
                            == successful.end(),
                        "previously coordinated external case regressed");
                continue;
            }
            ++arrived;
            NavigationReservations reserved;
            require(reserved.advance(graph->generation(), 0) == ReservationStatus::success,
                    "external reservation generation");
            std::vector<NavigationReservationRequest> requests;
            requests.reserve(result.routes.size());
            for (const auto& path : result.routes)
                requests.push_back({path.agent, radius, path.points});
            require(reserved.reserveAll(graph->generation(), requests).status
                        == ReservationStatus::success,
                    "external atomic schedule publication");
            for (const auto& path : result.routes) {
                for (std::size_t knot = 1; knot < path.points.size(); ++knot) {
                    const auto& fromPoint = path.points[knot - 1];
                    const auto& toPoint = path.points[knot];
                    require(reserved.checkStep(
                                        graph->generation(), path.agent, radius, fromPoint, toPoint)
                                    .status
                                == ReservationStatus::success,
                            "external full segment tracking");
                    const auto time = (fromPoint.seconds + toPoint.seconds) * .5;
                    const auto sampled = reserved.sample(graph->generation(), path.agent, time);
                    require(sampled.status == ReservationStatus::success
                                && sampled.position.finite()
                                && sampled.nextSeconds == toPoint.seconds,
                            "external schedule interpolation");
                    // Admission radius remains unchanged. A slightly smaller observed sphere leaves
                    // room for float interpolation error; the original full segment above is exact.
                    require(reserved.checkStep(graph->generation(),
                                               path.agent,
                                               radius * .99F,
                                               fromPoint,
                                               {sampled.position, time})
                                    .status
                                == ReservationStatus::success,
                            "external subframe tracking");
                }
                for (const auto& step : path.steps) {
                    if (step.portalIndex == std::numeric_limits<std::uint64_t>::max()) {
                        require(step.from == step.to, "invalid wait");
                        continue;
                    }
                    require(step.portalIndex < publishedPortals.size(), "portal index range");
                    const auto& selected =
                        publishedPortals[static_cast<std::size_t>(step.portalIndex)];
                    require(selected.from == step.from && selected.to == step.to,
                            "lost portal identity");
                }
                for (const auto& point : path.points)
                    csv << phase << ',' << trial << ',' << path.agent << ',' << point.seconds << ','
                        << point.position.x << ',' << point.position.y << ',' << point.position.z
                        << ",0," << path.arrivalSeconds << ',' << result.info.conflicts << ','
                        << result.info.expandedStates << ',' << result.info.highLevelNodes << ','
                        << elapsed << '\n';
            }
        }
    }
    require(arrived + refused > 0, "external samples required");
    std::cout << source.filename().string() << ": coordinated=" << arrived << " refused=" << refused
              << " conflicts=" << conflicts << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc == 3)
            corpus(argv[1], argv[2]);
        else {
            boundaries();
            spatialBodies();
            mergedPairs();
            concurrentCancellation();
            require(jointSpace() == 0, "CBS differs from joint search");
        }
        std::cout << "MAPF contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
