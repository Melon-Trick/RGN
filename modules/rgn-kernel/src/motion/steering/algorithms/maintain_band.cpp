// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/range_correction.h"
#include <algorithm>

namespace rgn::steering_detail {
SteeringVelocity
maintainBand(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto offset = targetOffset(input);
    if (!offset)
        return {SteeringStatus::numericRange, {}};
    const auto desired = std::clamp(
        offset->distance, settings.range->minimumDistance, settings.range->maximumDistance);
    return correctedRange(input, *offset, desired, settings.range->responseTime);
}
} // namespace rgn::steering_detail
