#pragma once
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/compute/batch_types.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>

#include <cstddef>
#include <span>
namespace rgn::compute_detail {
/// Retained batch relaxation backend. One instance belongs to one calling thread.
/// Spans are borrowed only during solve; the caller owns all graph/output storage.
/// Edges have finite nonnegative costs and sorted source indices. Scores contain
/// the previous complete rounds, initialized to {0,0} at goal and infinity elsewhere.
/// Every backend minimizes (binary64 cost, hops, edge index), preserves goal and
/// returns complete rounds only; expanded never exceeds maximumExpansions.
/// A partial result can be resumed with the same graph and returned buffers.
/// Execution is borrowed synchronously. Cancellation/deadline returns no partial
/// round: CPU polls staged edges; GPU polls between the existing bounded dispatches.
/// Complete earlier rounds may be retained and resumed. An in-flight dispatch,
/// allocator call or final round copy is not preempted. Null preserves legacy work.
/// Scratch allocations use the retained ledger. Allocation/admission failure throws
/// before output publication; unsupported devices throw NavigationComputeNotSupported.
/// Device-specific address/rounding limits are explicit capability refusals.
class IBatchBackend {
public:
    IBatchBackend() = default;
    IBatchBackend(const IBatchBackend&) = default;
    IBatchBackend& operator=(const IBatchBackend&) = default;
    IBatchBackend(IBatchBackend&&) = default;
    IBatchBackend& operator=(IBatchBackend&&) = default;
    virtual ~IBatchBackend() = default;
    [[nodiscard]] virtual BatchResult solve(std::span<const Edge> edges,
                                            std::size_t goal,
                                            std::span<Score> scores,
                                            std::span<std::size_t> selected,
                                            std::size_t maximumExpansions,
                                            const QueryControl* execution = nullptr) = 0;
    [[nodiscard]] BatchMetrics metrics() const noexcept {
        return metrics_;
    }

protected:
    BatchMetrics metrics_;
};
} // namespace rgn::compute_detail
