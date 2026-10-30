#pragma once

#include <rgn/motion/constraints/separation_rounding.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::motion_detail {
/// Proposal-only reserve for a point envelope bounded by 2*(reach+reserve)
/// from the observed centre (square corners or tangent contact/exit proposals).
/// With k from the native two reserves, solve M >= magnitude+2*(reach+kM),
/// then round M outward. O(1) arithmetic/storage, no allocations/callbacks.
/// This names the existing corner rule; it is not a certificate or a user margin.
/// Every seed and chord still passes the common geometry/terrain sink.
inline double stationarySeedReserve(double reach, float magnitude) noexcept {
    const double unit = 2. * static_cast<double>(separationRoundingMargin(1.F, 1.F));
    const double bound =
        std::max(1., static_cast<double>(magnitude) + 2. * reach) / (1. - 2. * unit);
    const auto outward =
        std::nextafter(static_cast<float>(bound), std::numeric_limits<float>::infinity());
    return 2. * static_cast<double>(separationRoundingMargin(outward, magnitude));
}
} // namespace rgn::motion_detail
