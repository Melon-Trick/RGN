#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/compute/backend_registry.h>
#include <rgn/planning/incremental/compute/batch_backend.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <ratio>
#include <span>
#include <utility>
namespace rgn::compute_detail {
namespace {
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
template <class Poll>
BatchResult reference(std::span<const Edge> edges,
                      std::size_t goal,
                      std::span<Score> scores,
                      std::span<std::size_t> selected,
                      std::size_t maximumExpansions,
                      const RetainedMemoryBudget* budget,
                      Poll poll) {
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
            result.interruption = poll();
            if (result.interruption != PathStatus::success)
                return result;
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
        result.interruption = poll();
        if (result.interruption != PathStatus::success)
            return result;
        // N scores/E edges/R rounds/F signals: keep the legacy two O(N) staging
        // arrays for the entire solve. Polling never restarts the solver or admits
        // fresh scratch per checkpoint. Legacy time remains O(R*(N+E)); controls
        // add O(R*(E+1)*(1+F)) checks with O(1) borrowed state, no extra O(N) storage. Only
        // complete rounds copy into live scores; cancellation discards private
        // staging. Uncontrolled calls do not copy flags or allocate a control.
        // Allocators, callbacks and eventual array destruction have separate costs.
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
                      std::size_t maximumExpansions,
                      const QueryControl* execution) override {
        auto& metrics = metrics_;
        const auto start = std::chrono::steady_clock::now();
        const auto run = [&](auto poll) {
            return reference(edges, goal, scores, selected, maximumExpansions, budget_.get(), poll);
        };
        // Select once per solve: the constant success policy removes all inner
        // polling branches in the legacy kernel, with no duplicated algorithm.
        const auto result = execution
                                ? run([&] { return query_detail::interruptionStatus(*execution); })
                                : run([] { return PathStatus::success; });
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
} // namespace rgn::compute_detail
