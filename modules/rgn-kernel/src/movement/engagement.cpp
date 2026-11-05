// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/engagement.h>
#include <rgn/support/interval_arithmetic.h>

namespace rgn {
double MovementEngagement::remaining() const noexcept {
    const auto duration = candidate_.request().duration;
    const auto difference = duration - elapsed_;
    // At least one of duration-elapsed and duration-difference is exact by
    // Sterbenz (the operands are within a factor two). The second subtraction
    // detects an upward-rounded remainder. O(1) work and storage.
    if (elapsed_ >= duration / 2 || duration - difference >= elapsed_)
        return difference;
    return interval_detail::down(difference);
}

MovementBoundsResult MovementEngagement::bounds(double begin, double end, WorkContext& work) const {
    if (!work.work.consume(1))
        return {MovementStatus::workLimit, {}};
    if (!model_ || model_->revision() != candidate_.modelRevision())
        return {MovementStatus::stale, {}};
    if (!std::isfinite(begin) || !std::isfinite(end) || begin < 0 || end < begin
        || end > remaining())
        return {MovementStatus::invalidInput, {}};
    const auto lo = std::max(elapsed_, interval_detail::down(elapsed_ + begin));
    const auto hi = std::min(candidate_.request().duration, interval_detail::up(elapsed_ + end));
    try {
        auto result = model_->bounds(candidate_, lo, hi, work);
        if (work.work.exhausted())
            return {MovementStatus::workLimit, {}};
        if (model_->revision() != candidate_.modelRevision())
            return {MovementStatus::stale, {}};
        if (result.status != MovementStatus::ready)
            return {result.status, {}};
        if (!result.bounds)
            return {MovementStatus::invalidInput, {}};
        return result;
    } catch (const std::bad_alloc&) {
        return {MovementStatus::allocationFailure, {}};
    } catch (...) {
        return {MovementStatus::callbackFailure, {}};
    }
}
} // namespace rgn
