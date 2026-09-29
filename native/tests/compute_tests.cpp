#include <beyond_the_stars/planning/incremental/batch_field.h>
#include <beyond_the_stars/planning/incremental/compute/batch_types.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <bit>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/incremental/navigation_compute_backend.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"
using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void budgets(NavigationComputeBackend backend) {
    const std::vector<compute_detail::Edge> edges{{1, 0, 1}, {2, 1, 1}};
    std::vector<compute_detail::Score> scores(3);
    scores[0] = {0, 0};
    std::vector<std::size_t> selected(3, compute_detail::absent);
    auto ledger = std::make_shared<RetainedMemoryBudget>(1);
    compute_detail::BatchField batch(backend, ledger);
    const auto pending = batch.solve(edges, 0, scores, selected, 2);
    require(!pending.converged && pending.expanded == 0 && ledger->used() == 0,
            "less than one round consumes neither nodes nor buffer quota");
    bool refused{};
    try {
        (void)batch.solve(edges, 0, scores, selected, 30);
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && ledger->used() == 0 && std::isinf(scores[1].cost)
                && selected[1] == compute_detail::absent,
            "failed allocation releases admission and preserves scores");
    if (backend == NavigationComputeBackend::vulkan) {
        const auto previous = std::fegetround();
        require(std::fesetround(FE_UPWARD) == 0, "test rounding mode available");
        bool roundingRefused{};
        try {
            compute_detail::BatchField invalid(backend, {});
        } catch (const NavigationComputeNotSupported&) {
            roundingRefused = true;
        } catch (...) {
            (void)std::fesetround(previous);
            throw;
        }
        (void)std::fesetround(previous);
        require(roundingRefused, "GPU never substitutes a different host rounding contract");
    }
}
void invalidInputs(NavigationComputeBackend backend) {
    using compute_detail::Edge;
    using compute_detail::Score;
    auto ledger = std::make_shared<RetainedMemoryBudget>(1);
    compute_detail::BatchField batch(backend, ledger);
    const std::vector<std::vector<Edge>> malformed{
        {{3, 0, 1}},
        {{1, 3, 1}},
        {{1, 0, -1}},
        {{1, 0, std::numeric_limits<double>::quiet_NaN()}},
        {{1, 0, std::numeric_limits<double>::infinity()}},
        {{2, 0, 1}, {1, 0, 1}}};
    for (const auto& edges : malformed) {
        for (const std::size_t limit : {0U, 30U}) {
            std::vector<Score> scores(3);
            scores[0] = {0, 0};
            const auto before = scores;
            std::vector<std::size_t> selected(3, compute_detail::absent);
            bool refused{};
            try {
                (void)batch.solve(edges, 0, scores, selected, limit);
            } catch (const std::invalid_argument&) {
                refused = true;
            }
            require(refused && scores == before && ledger->used() == 0
                        && selected == std::vector<std::size_t>(3, compute_detail::absent),
                    "every backend rejects malformed edges before quota or mutation");
        }
    }
    bool refused{};
    try {
        // Verify rejection of an unknown public identity.
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
        compute_detail::BatchField unknown(static_cast<NavigationComputeBackend>(999), {});
    } catch (const NavigationComputeNotSupported&) {
        refused = true;
    }
    require(refused, "unknown backend cannot fall back to CPU");
}
void arithmetic(NavigationComputeBackend backend) {
    using compute_detail::Edge;
    using compute_detail::Score;
    std::vector<Edge> edges;
    std::vector<double> expected;
    auto append = [&](double a, double b) {
        const auto node = expected.size() * 2 + 1;
        edges.push_back({node, node + 1, a});
        edges.push_back({node + 1, 0, b});
        expected.push_back(a + b);
    };
    const double tiny = std::numeric_limits<double>::denorm_min();
    for (double a : {-0.0,
                     0.,
                     tiny,
                     std::numeric_limits<double>::min(),
                     std::numeric_limits<double>::max(),
                     1.})
        for (double b :
             {0., tiny, std::numeric_limits<double>::min(), std::numeric_limits<double>::max(), 1.})
            append(a, b);
    // Reproducible arithmetic corpus, not a source of security-sensitive randomness.
    // NOLINTNEXTLINE(bugprone-random-generator-seed)
    std::mt19937_64 random(120091);
    for (unsigned i = 0; i < 10000; ++i) {
        const auto a = std::bit_cast<double>(random() & 0x7fefffffffffffffull);
        const auto b = std::bit_cast<double>(random() & 0x7fefffffffffffffull);
        append(a, b);
        if (i < 1000)
            append(a, (std::nextafter(a, std::numeric_limits<double>::infinity()) - a) * .5);
    }
    std::vector<Score> scores(expected.size() * 2 + 1);
    std::vector<std::size_t> selected(scores.size(), compute_detail::absent);
    scores[0] = {0, 0};
    auto ledger = std::make_shared<RetainedMemoryBudget>(32 * 1024 * 1024);
    {
        compute_detail::BatchField batch(backend, ledger);
        const auto result = batch.solve(edges, 0, scores, selected, scores.size() * 4);
        require(result.converged, "arithmetic field converges");
        for (std::size_t i = 0; i < expected.size(); ++i)
            require(std::bit_cast<std::uint64_t>(scores[i * 2 + 1].cost)
                        == std::bit_cast<std::uint64_t>(expected[i]),
                    "binary64 addition bit parity");
        const auto metric = batch.metrics();
        std::cout << "arithmetic=" << expected.size() << " upload_ms=" << metric.uploadMs
                  << " construction_ms=" << metric.constructionMs
                  << " compute_ms=" << metric.searchMs << " readback_ms=" << metric.downloadMs
                  << " total_ms=" << metric.totalMs << '\n';
    }
    require(ledger->used() == 0, "GPU/CPU scratch releases ledger");
}
void topology(NavigationComputeBackend backend) {
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    std::vector<NavigationConnectivityNode> nodes;
    for (std::uint64_t id = 1; id <= 19; ++id) {
        const auto x = static_cast<float>(id);
        nodes.push_back({id, {{x, 0, 0}, {x + 1, 1, 1}}});
    }
    std::vector<NavigationPortal> portals;
    auto edge = [&](std::uint64_t from, std::uint64_t to, float cost) {
        portals.push_back({from,
                           to,
                           nodes[from - 1].bounds.center(),
                           nodes[to - 1].bounds.center(),
                           cost,
                           from * 100 + to});
    };
    for (std::uint64_t id = 1; id < 17; ++id) {
        edge(id, id + 1, 1);
        edge(id + 1, id, 1);
    }
    edge(1, 3, 2);
    edge(3, 1, 0);
    edge(3, 4, 0);
    edge(4, 3, 0);
    edge(5, 17, .00001F);
    edge(1, 17, 1e30F);
    require(graph->rebuild(nodes, portals, ConnectivityCostMode::explicitCost), "graph published");
    auto referenceSettings = NavigationIncrementalSettings{}.expansions(100000);
    NavigationIncrementalRoutes reference(graph, referenceSettings);
    auto settings = referenceSettings;
    settings.strategy(IncrementalAlgorithm::batchBellmanFord)
        .compute(backend)
        .expansions(nodes.size() * 2);
    auto ledger = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    settings.memory(ledger);
    {
        NavigationIncrementalRoutes candidate(graph, settings);
        for (bool edited : {false, true}) {
            if (edited) {
                portals.erase(portals.begin() + 2);
                require(graph->rebuild(nodes, portals, ConnectivityCostMode::explicitCost),
                        "edited publication");
            }
            for (std::uint64_t goal : {1ULL, 17ULL}) {
                require(reference.refresh(goal) == PathStatus::success, "reference refresh");
                require(candidate.refresh(goal) == PathStatus::success, "candidate refresh");
                const auto expected = reference.flowField();
                NavigationFlowField actual;
                unsigned attempts{};
                do {
                    actual = candidate.flowField();
                    ++attempts;
                } while (actual.info.status == PathStatus::budgetExceeded && attempts < 32);
                require(actual.info.status == PathStatus::success, "budget continuation completes");
                require(actual.entries.size() == expected.entries.size(), "field cardinality");
                for (std::size_t i = 0; i < actual.entries.size(); ++i) {
                    require(std::bit_cast<std::uint64_t>(actual.entries[i].cost)
                                == std::bit_cast<std::uint64_t>(expected.entries[i].cost),
                            "LPA and batch costs exact");
                    require(actual.entries[i].portalIndex == expected.entries[i].portalIndex,
                            "equal-cost hop and portal tie");
                }
                for (std::uint64_t from : {1ULL, 8ULL, 17ULL, 19ULL}) {
                    const auto a = candidate.find(from), b = reference.find(from);
                    require(a.info.status == b.info.status && a.route.nodes == b.route.nodes,
                            "route statuses and node sequences");
                }
                require(candidate.flowField().info.expandedNodes == 0,
                        "completed field reused without GPU resubmission");
            }
        }
    }
    require(ledger->used() == 0, "all graph solver buffers released");
    bool rejected{};
    try {
        NavigationIncrementalRoutes unsupported(
            graph, NavigationIncrementalSettings{}.compute(NavigationComputeBackend::vulkan));
    } catch (const NavigationComputeNotSupported&) {
        rejected = true;
    }
    require(rejected, "Vulkan cannot pretend to be LPA repair");
}
} // namespace
int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string_view(argv[1]) == "--unavailable") {
            const auto unavailable = navigationComputeCapabilities(
                NavigationComputeBackend::vulkan, IncrementalAlgorithm::batchBellmanFord);
            require(unavailable.support == NavigationComputeSupport::notSupported,
                    "absent GPU is explicit");
            bool rejected{};
            try {
                NavigationIncrementalRoutes value(
                    std::make_shared<NavigationConnectivityGraph>(),
                    NavigationIncrementalSettings{}
                        .strategy(IncrementalAlgorithm::batchBellmanFord)
                        .compute(NavigationComputeBackend::vulkan));
            } catch (const NavigationComputeNotSupported&) {
                rejected = true;
            }
            require(rejected, "unavailable GPU creation cannot fall back to CPU");
            std::cout << unavailable.message << '\n';
            return 0;
        }
        const auto backend = argc > 1 && std::string_view(argv[1]) == "--gpu"
                                 ? NavigationComputeBackend::vulkan
                                 : NavigationComputeBackend::cpu;
        const auto capabilities =
            navigationComputeCapabilities(backend, IncrementalAlgorithm::batchBellmanFord);
        require(capabilities.support == NavigationComputeSupport::supported,
                "requested backend must actually be available");
        require(capabilities.binary64Costs, "exact binary64 cost contract");
        if (backend == NavigationComputeBackend::vulkan)
            require(capabilities.hardware, "GPU tests cannot use software device");
        std::cout << capabilities.device << '\n';
        invalidInputs(backend);
        budgets(backend);
        arithmetic(backend);
        topology(backend);
        std::cout << "compute contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
