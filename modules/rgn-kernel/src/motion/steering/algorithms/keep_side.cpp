// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/side_guide.h"

namespace rgn {
SidePreferenceResult resolveKeepSide(const SideGuide& guide,
                                     SideGuideEpoch expected,
                                     SteeringSide side,
                                     double offset,
                                     WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    if (!steering_detail::validSide(side))
        return {SteeringStatus::invalidInput, {}};
    const auto status = steering_detail::validateSideGuide(guide, expected);
    if (status != SteeringStatus::ready)
        return {status, {}};
    if (!std::isfinite(offset) || offset <= 0)
        return {SteeringStatus::invalidSettings, {}};
    const auto basis = steering_detail::frameBasis(guide.frame.forward, guide.frame.upHint);
    if (!basis)
        return {SteeringStatus::invalidInput, {}};
    // Fixed basis and signed offset, O(1) work and storage without allocation.
    return steering_detail::sidePlane(
        guide, basis->left, side == SteeringSide::left ? offset : -offset);
}
} // namespace rgn
