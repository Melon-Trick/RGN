#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/planning/incremental/compute/backend_registry.h>
#include <beyond_the_stars/planning/incremental/compute/batch_backend.h>
#include <beyond_the_stars/planning/incremental/compute/batch_types.h>
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <ratio>
#include <span>
#include <utility>
namespace beyond_the_stars::compute_detail {
namespace {
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
BatchResult reference(std::span<const Edge> edges,
                      std::size_t goal,
                      std::span<Score> scores,
                      std::span<std::size_t> selected,
                      std::size_t maximumExpansions,
                      const RetainedMemoryBudget* budget) {
    if (maximumExpansions < scores.size())
        return {};
    SharedBudgetVector<Score> next(scores.size(), Score{}, SharedBudgetAllocator<Score>(budget));
    SharedBudgetVector<std::size_t> best(
        selected.size(), absent, SharedBudgetAllocator<std::size_t>(budget));
    BatchResult result;
    while (maximumExpansions - result.expanded >= scores.size()) {
        std::copy(scores.begin(), scores.end(), next.begin());
        std::copy(selected.begin(), selected.end(), best.begin());
        for (std::size_t index = 0; index < edges.size(); ++index) {
            const auto& edge = edges[index];
            if (edge.from == goal || !std::isfinite(scores[edge.to].cost))
                continue;
            const Score candidate{edge.cost + scores[edge.to].cost, scores[edge.to].hops + 1};
            if (candidate < next[edge.from]
                || (candidate == next[edge.from] && index < best[edge.from])) {
                next[edge.from] = candidate;
                best[edge.from] = index;
            }
        }
        result.converged = std::equal(scores.begin(), scores.end(), next.begin())
                           && std::equal(selected.begin(), selected.end(), best.begin());
        std::copy(next.begin(), next.end(), scores.begin());
        std::copy(best.begin(), best.end(), selected.begin());
        result.expanded += scores.size();
        if (result.converged)
            break;
    }
    return result;
}

class CpuBatchBackend final : public IBatchBackend {
public:
    explicit CpuBatchBackend(std::shared_ptr<RetainedMemoryBudget> budget)
        : budget_(std::move(budget)) {}
    BatchResult solve(std::span<const Edge> edges,
                      std::size_t goal,
                      std::span<Score> scores,
                      std::span<std::size_t> selected,
                      std::size_t maximumExpansions) override {
        auto& metrics = metrics_;
        const auto start = std::chrono::steady_clock::now();
        const auto result =
            reference(edges, goal, scores, selected, maximumExpansions, budget_.get());
        metrics = {};
        metrics.totalMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count();
        metrics.searchMs = metrics.totalMs;
        metrics.iterations = result.expanded / scores.size();
        return result;
    }

private:
    std::shared_ptr<RetainedMemoryBudget> budget_;
};
} // namespace
std::unique_ptr<IBatchBackend> makeCpuBatchBackend(std::shared_ptr<RetainedMemoryBudget> budget) {
    return std::make_unique<CpuBatchBackend>(std::move(budget));
}
NavigationComputeCapabilities cpuBatchCapabilities() {
    return {NavigationComputeSupport::supported, false, true, false, 0, "CPU", {}};
}
} // namespace beyond_the_stars::compute_detail
