#pragma once
#include <rgn/motion/control/reserved_movement_continuation.h>

#include <cstddef>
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
};
} // namespace rgn::motion_detail
