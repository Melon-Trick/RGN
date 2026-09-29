#pragma once
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/incremental/compute/batch_backend.h>

#include <memory>
namespace beyond_the_stars::compute_detail {
class BatchField final {
public:
    BatchField(NavigationComputeBackend backend, std::shared_ptr<RetainedMemoryBudget> budget);
    ~BatchField();
    BatchField(const BatchField&) = delete;
    BatchField& operator=(const BatchField&) = delete;
    BatchField(BatchField&&) = delete;
    BatchField& operator=(BatchField&&) = delete;
    [[nodiscard]] BatchResult solve(std::span<const Edge> edges,
                                    std::size_t goal,
                                    std::span<Score> scores,
                                    std::span<std::size_t> selected,
                                    std::size_t maximumExpansions);
    [[nodiscard]] BatchMetrics metrics() const;

private:
    std::unique_ptr<IBatchBackend> backend_;
};
} // namespace beyond_the_stars::compute_detail
