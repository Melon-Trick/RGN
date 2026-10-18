#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/batch_field.h>
#include <rgn/planning/incremental/compute/backend_registry.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
namespace rgn::compute_detail {
BatchField::BatchField(NavigationComputeBackend backend,
                       std::shared_ptr<RetainedMemoryBudget> budget) {
    const auto* registration = batchBackendRegistration(backend);
    if (!registration)
        throw NavigationComputeNotSupported("unknown compute backend");
    backend_ = registration->create(std::move(budget));
}
BatchField::~BatchField() = default;
BatchResult BatchField::solve(std::span<const Edge> edges,
                              std::size_t goal,
                              std::span<Score> scores,
                              std::span<std::size_t> selected,
                              std::size_t maximumExpansions,
                              const QueryControl* execution) {
    if (scores.empty() || goal >= scores.size() || selected.size() != scores.size())
        throw std::invalid_argument("invalid batch field");
    for (std::size_t i = 0; i < edges.size(); ++i) {
        if (execution) {
            const auto status = query_detail::interruptionStatus(*execution);
            if (status != PathStatus::success)
                return {false, 0, status};
        }
        const auto& edge = edges[i];
        if (edge.from >= scores.size() || edge.to >= scores.size() || !std::isfinite(edge.cost)
            || edge.cost < 0 || (i && edge.from < edges[i - 1].from))
            throw std::invalid_argument("invalid sorted batch edge");
    }
    return backend_->solve(edges, goal, scores, selected, maximumExpansions, execution);
}
BatchMetrics BatchField::metrics() const {
    return backend_->metrics();
}
} // namespace rgn::compute_detail
