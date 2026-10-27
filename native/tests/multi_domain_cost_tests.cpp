#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/planning/multi_domain/navigation_transition_generator.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace {
using namespace rgn;
constexpr std::size_t providerCount = 12;
constexpr std::size_t ports = 3;
Vec3 position(std::size_t provider, std::size_t port) {
    const auto row = provider / 4;
    return {static_cast<float>(provider % 4) * 3 + (static_cast<float>(port) - 1) * .25F,
            static_cast<float>(row) * 3,
            0};
}
float localCost(Vec3 from, Vec3 to, unsigned mode) {
    const float scale = mode == 0   ? 1.F
                        : mode == 1 ? 20.F
                        : mode == 2 ? (from.x < to.x ? .05F : 12.F)
                                    : 0.F;
    return distance(from, to) * scale;
}
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Provider final : public INavigationProvider {
public:
    explicit Provider(std::size_t index,
                      NavDomain domain = navigation_domains::ground,
                      Vec3 shift = {})
        : index_(index), domain_(domain), shift_(shift) {}
    NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        const auto p = position(index_, 1) + shift_;
        return {p - Vec3{.5F, .5F, .5F}, p + Vec3{.5F, .5F, .5F}};
    }
    PathResult findPath(Vec3 from, Vec3 to, const QueryOptions& options) const override {
        if (!bounds().contains(from) || !bounds().contains(to))
            return {PathStatus::noPath, {}, "outside fixture"};
        Path path;
        path.points = {{from}, {to}};
        path.length = distance(from, to);
        path.cost = path.length;
        if (options.policies.generic) {
            QueryPolicyContext context;
            context.domain = domain();
            context.from = from;
            context.to = to;
            context.operation = QueryPolicyOperation::traversalCost;
            context.defaultValue = path.cost;
            path.cost = options.policies.generic->evaluate(context);
        }
        return {PathStatus::success, std::move(path), {}};
    }

private:
    std::size_t index_;
    NavDomain domain_;
    Vec3 shift_;
};
struct Edge {
    std::size_t from{}, to{}, entry{}, exit{};
    float toll{};
};
constexpr std::size_t oracleStateCount = providerCount * ports;
using OracleCosts = std::array<std::array<double, oracleStateCount>, oracleStateCount>;
// Pure independent all-pairs cost oracle; preserve the original float edge
// expression and double Floyd-Warshall iteration order.
OracleCosts oracleCosts(const std::vector<Edge>& edges, unsigned mode) {
    // Independent all-pairs Floyd-Warshall over explicit provider/port states.
    OracleCosts costs{};
    for (auto& row : costs)
        row.fill(std::numeric_limits<double>::infinity());
    for (std::size_t i = 0; i < oracleStateCount; ++i)
        costs[i][i] = 0;
    for (const auto& edge : edges)
        for (std::size_t port = 0; port < ports; ++port) {
            const auto a = edge.from * ports + port, b = edge.to * ports + edge.exit;
            const auto start = position(edge.from, port), entry = position(edge.from, edge.entry),
                       exit = position(edge.to, edge.exit);
            costs[a][b] = std::min(costs[a][b],
                                   static_cast<double>(localCost(start, entry, mode)
                                                       + distance(entry, exit) + edge.toll));
        }
    for (std::size_t k = 0; k < oracleStateCount; ++k)
        for (std::size_t i = 0; i < oracleStateCount; ++i)
            for (std::size_t j = 0; j < oracleStateCount; ++j)
                costs[i][j] = std::min(costs[i][j], costs[i][k] + costs[k][j]);
    return costs;
}
std::size_t
compareOracleMode(const MultiDomainPlanner& planner, const OracleCosts& costs, unsigned mode) {
    std::size_t compared{};
    auto policy = std::make_shared<NavigationQueryCallbacks>();
    policy->traversalCost(
        [mode](const QueryPolicyContext& c) { return localCost(c.from, c.to, mode); });
    QueryOptions options;
    options.search.allowPartial = false;
    options.customPolicy(policy);
    for (std::size_t from = 0; from < providerCount; ++from)
        for (std::size_t to = 0; to < providerCount; ++to) {
            double expected = std::numeric_limits<double>::infinity();
            for (std::size_t port = 0; port < ports; ++port)
                expected = std::min(expected,
                                    costs[from * ports + 1][to * ports + port]
                                        + static_cast<double>(
                                            localCost(position(to, port), position(to, 1), mode)));
            auto result = planner.findPath(position(from, 1), position(to, 1), options);
            require(std::isfinite(expected) == static_cast<bool>(result),
                    "directed reachability differs from independent oracle");
            if (result) {
                require(std::abs(static_cast<double>(result.query.path.cost) - expected)
                            < 1.e-4 * std::max(1., expected),
                        "directed path cost differs from Floyd-Warshall");
                require(result.query.path.points.front().position == position(from, 1)
                            && result.query.path.points.back().position == position(to, 1),
                        "route endpoint extraction");
                require(result.highLevelExpansions <= 1024, "shared quota exceeded");
            }
            ++compared;
        }
    return compared;
}
void oracleChecks() {
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    std::array<NavProviderId, providerCount> providers{};
    auto transaction = planner.beginGraphTransaction();
    for (std::size_t i = 0; i < providerCount; ++i) {
        auto id = planner.registerProvider(std::make_shared<Provider>(i));
        require(id.has_value(), "provider registration");
        providers[i] = *id;
    }
    std::vector<Edge> edges;
    for (std::size_t from = 0; from < providerCount; ++from)
        for (std::size_t to = 0; to < providerCount; ++to) {
            // Deliberately directed, with two distinct entry/exit ports and nonuniform tolls.
            if (from == to || (from * 13 + to * 7) % 5 > 1)
                continue;
            Edge edge{from,
                      to,
                      (from + to) % 2 == 0 ? 0U : 2U,
                      (from * 3 + to) % 2 == 0 ? 2U : 0U,
                      static_cast<float>((from + to) % 3)};
            NavDomainTransition link;
            link.fromProvider = providers[from];
            link.toProvider = providers[to];
            link.entry = position(from, edge.entry);
            link.exit = position(to, edge.exit);
            link.traversalCost = edge.toll;
            require(planner.addTransition(link).has_value(), "directed transition admission");
            edges.push_back(edge);
        }
    transaction.commit();
    std::size_t compared{};
    for (unsigned mode = 0; mode < 4; ++mode) {
        const auto costs = oracleCosts(edges, mode);
        compared += compareOracleMode(planner, costs, mode);
    }
    std::cout << "directed_cost_oracle_comparisons=" << compared << '\n';
}
void guidedIncumbent() {
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    std::array<NavProviderId, providerCount> ids{};
    for (std::size_t i = 0; i < providerCount; ++i) {
        const auto id = planner.registerProvider(std::make_shared<Provider>(i));
        require(id.has_value(), "guided provider");
        ids[i] = *id;
    }
    const auto link = [&](std::size_t from, std::size_t to, float toll, float height = 0.F) {
        NavDomainTransition edge;
        edge.fromProvider = ids[from];
        edge.toProvider = ids[to];
        edge.entry = position(from, 1);
        edge.exit = position(to, 1);
        edge.exit.z += height;
        edge.traversalCost = toll;
        require(planner.addTransition(edge).has_value(), "guided link");
    };
    link(0, 1, 100);
    link(0, 4, 0);
    link(4, 1, 0);
    link(1, 3, 0);
    // Large disconnected component activates the bounded incumbent probe without changing
    // the four-node shortest-path oracle. The geometrically attractive route costs 109.
    for (unsigned i = 1; i <= 40; ++i)
        link(11, 11, 0, static_cast<float>(i) * .01F);
    auto policy = std::make_shared<NavigationQueryCallbacks>();
    policy->traversalCost([](const QueryPolicyContext& c) { return c.defaultValue; });
    QueryOptions options;
    options.search.allowPartial = false;
    options.customPolicy(policy);
    MultiDomainSettings settings;
    settings.maximumHighLevelExpansions = 64;
    const auto route = planner.findPath(position(0, 1), position(3, 1), options, settings);
    const float expected = distance(position(0, 1), position(4, 1))
                           + distance(position(4, 1), position(1, 1))
                           + distance(position(1, 1), position(3, 1));
    require(route.query.status == PathStatus::success
                && std::abs(route.query.path.cost - expected) < 1.e-4F,
            "Dijkstra must improve the greedy incumbent through reopened labels");
    require(route.highLevelExpansions <= settings.maximumHighLevelExpansions,
            "guided work must consume the shared expansion quota");
}
void boundedSearch() {
    const auto memory = std::make_shared<RetainedMemoryBudget>(4'000'000);
    MultiDomainPlanner planner(NavigationTransitionGenerationSettings{}, memory);
    planner.disableAutomaticTransitions();
    std::array<NavProviderId, providerCount> ids{};
    for (std::size_t i = 0; i < providerCount; ++i) {
        const auto id = planner.registerProvider(std::make_shared<Provider>(i));
        require(id.has_value(), "chain provider");
        ids[i] = *id;
        if (i == 0)
            continue;
        NavDomainTransition edge;
        edge.fromProvider = ids[i - 1];
        edge.toProvider = ids[i];
        edge.entry = position(i - 1, 2);
        edge.exit = position(i, 0);
        require(planner.addTransition(edge).has_value(), "chain link");
    }
    QueryOptions options;
    options.search.allowPartial = false;
    auto policy = std::make_shared<NavigationQueryCallbacks>();
    policy->traversalCost([](const QueryPolicyContext& c) { return c.defaultValue * 20; });
    options.customPolicy(policy);
    const auto start = position(0, 1), goal = position(providerCount - 1, 1);
    auto result = planner.findPath(start, goal, options);
    require(result.query.status == PathStatus::success, "directed chain arrival");
    require(planner.findPath(goal, start, options).query.status == PathStatus::noPath,
            "reverse search invented reverse links");
    MultiDomainSettings settings;
    settings.maximumHighLevelExpansions = 1;
    result = planner.findPath(start, goal, options, settings);
    require(result.query.status == PathStatus::budgetExceeded && result.highLevelExpansions == 1
                && result.query.path.points.empty(),
            "frontiers must share one quota without a fake partial path");
    const auto retained = memory->used();
    {
        auto pressure = memory->tryReserve(memory->maximum() - retained);
        require(pressure.has_value(), "scratch pressure admission");
        const auto rejected = planner.findPath(start, goal, options);
        require(rejected.query.status == PathStatus::budgetExceeded
                    && rejected.query.path.points.empty(),
                "bidirectional scratch must obey the shared memory ledger");
    }
    require(memory->used() == retained, "failed search leaked scratch admission");
    require(planner.findPath(start, goal, options).query.status == PathStatus::success
                && memory->used() == retained,
            "successful search leaked scratch admission");
    auto cancelDuring = std::make_shared<std::atomic_bool>(false);
    options.execution.cancellationFlag = cancelDuring;
    policy->traversalCost([cancelDuring](const QueryPolicyContext& c) {
        cancelDuring->store(true);
        return c.defaultValue;
    });
    require(planner.findPath(start, goal, options).query.status == PathStatus::cancelled,
            "cancel during reverse seed queries");
    policy->traversalCost([](const QueryPolicyContext& c) { return c.defaultValue; });
    options.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(planner.findPath(start, goal, options).query.status == PathStatus::cancelled,
            "cancel before reverse preparation");
    options.execution.cancellationFlag.reset();
    options.execution.deadline = std::chrono::steady_clock::now();
    require(planner.findPath(start, goal, options).query.status == PathStatus::timedOut,
            "deadline before reverse preparation");
}
void feasibleFirstCase(
    NavDomain domain, std::size_t quota, float multiplier, bool reversedRegistration, Vec3 shift) {
    // A unique directed chain fits in the user's total quota. An early proof
    // restart repeats its discovered prefix before either front can meet.
    const std::size_t count = quota * 13 / 16;
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    auto transaction = planner.beginGraphTransaction();
    std::vector<NavProviderId> ids(count);
    for (std::size_t n = 0; n < count; ++n) {
        const auto index = reversedRegistration ? count - n - 1 : n;
        const auto id = planner.registerProvider(std::make_shared<Provider>(index, domain, shift));
        require(id.has_value(), "feasible-first provider registration");
        ids[index] = *id;
    }
    double expected = double(count) * .5 * double(multiplier);
    for (std::size_t n = 1; n < count; ++n) {
        NavDomainTransition edge;
        edge.fromProvider = ids[n - 1];
        edge.toProvider = ids[n];
        edge.entry = position(n - 1, 2) + shift;
        edge.exit = position(n, 0) + shift;
        expected += double(distance(edge.entry, edge.exit));
        require(planner.addTransition(edge).has_value(), "feasible-first directed link");
    }
    transaction.commit();
    auto policy = std::make_shared<NavigationQueryCallbacks>();
    policy->traversalCost(
        [multiplier](const QueryPolicyContext& c) { return c.defaultValue * multiplier; });
    QueryOptions options;
    options.search.allowPartial = false;
    options.customPolicy(policy);
    MultiDomainSettings settings;
    settings.maximumHighLevelExpansions = quota;
    const Vec3 start = position(0, 0) + shift, goal = position(count - 1, 2) + shift;
    const auto result = planner.findPath(start, goal, options, settings);
    require(result.query.status == PathStatus::success,
            "feasible-first chain lost within total quota");
    require(result.query.path.points.front().position == start
                && result.query.path.points.back().position == goal
                && std::abs(double(result.query.path.cost) - expected)
                       < 1.e-4 * std::max(1., expected),
            "feasible-first unique-chain route or cost changed");
    require(result.highLevelExpansions <= quota, "feasible-first work exceeded the shared quota");
    settings.maximumHighLevelExpansions = count - 2;
    const auto refused = planner.findPath(start, goal, options, settings);
    require(refused.query.status == PathStatus::budgetExceeded && refused.query.path.empty()
                && refused.highLevelExpansions == settings.maximumHighLevelExpansions,
            "feasible-first short quota silently renewed work or emitted a partial path");
    require(planner.findPath(goal, start, options).query.status == PathStatus::noPath,
            "feasible-first invented reversed transitions");
}
void feasibleFirstCases() {
    for (auto domain :
         {navigation_domains::ground, navigation_domains::volume, navigation_domains::surface})
        for (std::size_t quota : {32U, 64U, 128U})
            for (float multiplier : {0.F, .125F, 8.F})
                for (bool reversed : {false, true})
                    for (float offset : {-32.F, 32.F})
                        feasibleFirstCase(
                            domain, quota, multiplier, reversed, {offset, -offset, offset});
    std::cout << "feasible_first_chains=108 successful=108 short_quota_refusals=108 "
                 "reverse_no_path=108\n";
}
} // namespace
int main() {
    try {
        oracleChecks();
        guidedIncumbent();
        boundedSearch();
        feasibleFirstCases();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
