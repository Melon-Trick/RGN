#pragma once
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/following/navigation_progress_monitor.h>

#include <cstddef>
#include <optional>
#include <span>

namespace rgn::motion_detail {
/// Typed synchronous value reader. Native/C adapters freeze every value into the
/// same admitted owner before foreign callbacks; no transport array is retained.
template <class Value>
struct ContinuationReadView {
    const void* context{};
    std::size_t size{};
    Value (*read)(const void*, std::size_t){};
    Value operator[](std::size_t index) const {
        return read(context, index);
    }
};
struct MovementContinuationAccess {
    [[nodiscard]] static ReservedMovementContinuation
    capture(ContinuationReadView<ReservedMovementMember>, float, const QueryControl&);
    [[nodiscard]] static MovementContinuationInfo
    step(ReservedMovementContinuation&, ContinuationReadView<ReservedMovementObservation>);
    /// Borrow only after a successful step, until the next operation on any alias.
    [[nodiscard]] static std::span<const ReservedMovementStep>
    steps(const ReservedMovementContinuation&) noexcept;
    /// Read-only host diagnostic for a captured slot, not a mutable controller
    /// transfer. Fixed/unknown slots and a reentrant read during step return none.
    /// A value snapshot owns no route or cursor; source controllers remain
    /// independent. O(1) time/space, no allocation, callback or reclamation.
    [[nodiscard]] static std::optional<NavigationProgressSnapshot>
    progress(const ReservedMovementContinuation&, std::size_t capturedIndex) noexcept;
    /// Quiescent owner-thread readback, not mutable execution or a new grant.
    /// O(1) time/space, no allocation/callback. The borrowed immutable control
    /// survives while the facade is retained; busy/empty owners return null.
    [[nodiscard]] static const QueryControl* control(const ReservedMovementContinuation&) noexcept;
    /// Full expected physical observation, including captured intention revision.
    /// Busy/empty/out-of-range returns absent. Never advances or acknowledges.
    [[nodiscard]] static std::optional<ReservedMovementObservation>
    expectedObservation(const ReservedMovementContinuation&, std::size_t) noexcept;
};
} // namespace rgn::motion_detail
