#pragma once
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <span>

namespace rgn {
class RetainedMemoryBudget;
/// Complete cohort preparation, distinct from allocation-free individual layout proposals.
enum class NavigationArrivalPlacementAlgorithm : std::uint32_t {
    tangentGrid,
    minimumCostPerimeter
};
/// Synchronous, nonthrowing publication port. Storage belongs to the caller and must admit
/// size() writes. The writer must not reenter the operation or modify the input snapshot.
/// No write occurs on refusal; all writes follow the final cancellation/deadline check.
class NavigationArrivalPlacementOutput final {
public:
    using Writer = void (*)(void*, std::size_t, NavigationArrivalSubset) noexcept;
    NavigationArrivalPlacementOutput(void* data, std::size_t count, Writer writer) noexcept
        : data_(data), count_(count), writer_(writer) {}
    NavigationArrivalPlacementOutput(std::span<NavigationArrivalSubset> values) noexcept
        : NavigationArrivalPlacementOutput(values.data(), values.size(), &writeSpan) {}
    [[nodiscard]] std::size_t size() const noexcept {
        return count_;
    }
    [[nodiscard]] bool valid() const noexcept {
        return data_ && writer_ && count_;
    }
    void write(std::size_t index, NavigationArrivalSubset value) const noexcept {
        writer_(data_, index, value);
    }

private:
    static void writeSpan(void* data, std::size_t index, NavigationArrivalSubset value) noexcept {
        static_cast<NavigationArrivalSubset*>(data)[index] = value;
    }
    void* data_;
    std::size_t count_;
    Writer writer_;
};
struct NavigationArrivalPlacementResult {
    PathStatus status{PathStatus::invalidRequest};
    /// Largest ledger payload observed after our allocations; includes preexisting owners.
    std::size_t peakBytes{};
};
/** @par Strategy contract
 * Immutable observations and a bounded output port are borrowed for this call only. Every
 * implementation shares admission, cooperative execution and transactional publication.
 * tangentGrid preserves the individual proposal assignments. minimumCostPerimeter places a
 * regular tangent perimeter then minimizes the sum of squared approach distances within exact
 * common-goal/up groups, using the shared assignment kernel. No terrain or motion certificate
 * is implied. Neither strategy retains state, changes user settings, or promises arrival.
 * O(n) scratch is charged to budget and, when distinct, execution.memoryBudget. Allocation
 * admission failure returns budgetExceeded; all exits release scratch and preserve output on
 * refusal. Caller observations/writers must be immutable/nonthrowing and nonreentrant.
 */
[[nodiscard]] NavigationArrivalPlacementResult
prepareNavigationArrivalPlacement(NavigationArrivalPlacementAlgorithm algorithm,
                                  NavigationArrivalParticipants participants,
                                  NavigationArrivalPlacementOutput output,
                                  std::size_t option,
                                  std::size_t maximumOptions,
                                  float margin,
                                  RetainedMemoryBudget& budget,
                                  const QueryControl& execution = {});
} // namespace rgn
