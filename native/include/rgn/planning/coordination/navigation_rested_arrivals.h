#pragma once

#include <rgn/planning/coordination/navigation_arrival_placement.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace rgn {
/// Geometric proposal status; success does not certify motion or declare arrival.
enum class NavigationRestedArrivalStatus : std::uint32_t {
    notRequested,
    success,
    unavailable,
    invalidInput,
    denied,
    budgetExceeded,
    cancelled,
    timedOut
};
struct NavigationRestedArrivalParticipant {
    Vec3 position, velocity, acceleration;
    /// Original user region, never the previously generated execution subset.
    NavigationArrivalSubset requestedRegion;
    float executionTolerance{};
    bool pending{};
    /// Explicit owner grant to replace this generated endpoint. Never infer this
    /// from proximity: an obligatory route/action must remain denied by its owner.
    bool allowRetarget{};
};
/// Immutable, synchronous, borrowed cohort snapshot. Include every member of the
/// coupled request, including completed members. Reads are nonthrowing, nonreentrant,
/// remain stable for this call and must not mutate output, controls or the budget.
class NavigationRestedArrivalParticipants final {
public:
    using Reader = std::optional<NavigationRestedArrivalParticipant> (*)(const void*,
                                                                         std::size_t) noexcept;
    NavigationRestedArrivalParticipants() = default;
    NavigationRestedArrivalParticipants(const void* data, std::size_t count, Reader reader) noexcept
        : data_(data), count_(count), reader_(reader) {}
    NavigationRestedArrivalParticipants(
        std::span<const NavigationRestedArrivalParticipant> values) noexcept
        : NavigationRestedArrivalParticipants(values.data(), values.size(), &readSpan) {}
    [[nodiscard]] std::size_t size() const noexcept {
        return count_;
    }
    [[nodiscard]] std::optional<NavigationRestedArrivalParticipant>
    at(std::size_t index) const noexcept {
        return data_ && reader_ && index < count_ ? reader_(data_, index) : std::nullopt;
    }

private:
    static std::optional<NavigationRestedArrivalParticipant> readSpan(const void* data,
                                                                      std::size_t index) noexcept {
        return static_cast<const NavigationRestedArrivalParticipant*>(data)[index];
    }
    const void* data_{};
    std::size_t count_{};
    Reader reader_{};
};
struct NavigationRestedArrivalResult {
    NavigationRestedArrivalStatus status{NavigationRestedArrivalStatus::invalidInput};
    std::size_t proposed{};
    /// Peak admitted payload, including preexisting owners; not a process RSS bound.
    std::size_t peakBytes{};
};
/** @par Proposal contract
 * Propose a subset centered at each pending member's observed position with its
 * unchanged executionTolerance. The complete cohort must be at exact rest inside
 * its original requested regions; every proposed closed subset must fit its region.
 * All pending members must carry an explicit owner grant. Partial finalization is
 * deliberately refused: prematurely freezing one member can obstruct its peers.
 * Only pending indices are written, and only on success. All other outputs remain
 * untouched. The nonthrowing output port is borrowed, sized to the complete cohort,
 * and must not reenter or publish live controllers. All writes follow the final
 * cooperative cancellation/deadline check, with no input reads after that boundary.
 *
 * This is a stateless geometric data transformation, not a route/layout strategy,
 * collision certificate, terminal event or authority to move another actor. The
 * owner must retain original regions, reject obligatory route/action replacement,
 * validate its snapshot/revisions, certify terrain/dynamics/separation and install
 * any new plans atomically before executing a real controller step. Ordinary route
 * prefix/arrival semantics are unchanged. Finite cohorts do not prove progress.
 *
 * maximumParticipants is a required owner quota. O(n) scratch is admitted to budget
 * and, when distinct, execution.memoryBudget; both ledgers must outlive this call.
 * Readers are captured once before publication. Time O(n), scratch O(n), excluding
 * allocator, reader and writer costs; refusal releases all scratch. No state or
 * callback is retained. Independent calls may run concurrently with disjoint output.
 */
[[nodiscard]] NavigationRestedArrivalResult
proposeNavigationRestedArrivals(NavigationRestedArrivalParticipants participants,
                                NavigationArrivalPlacementOutput output,
                                std::size_t maximumParticipants,
                                RetainedMemoryBudget& budget,
                                const QueryControl& execution = {});
} // namespace rgn
