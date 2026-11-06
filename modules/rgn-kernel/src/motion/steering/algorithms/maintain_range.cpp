// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/range_correction.h"
#include "../detail/response_interval.h"

namespace rgn::steering_detail {
SteeringStatus
validateRange(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.range)
        return SteeringStatus::invalidSettings;
    return compatibleResponse(input.interval, settings.range->responseTime)
               ? SteeringStatus::ready
               : SteeringStatus::incompatibleInterval;
}
SteeringVelocity
maintainRange(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    const auto offset = targetOffset(input);
    if (!offset)
        return {SteeringStatus::numericRange, {}};
    return correctedRange(
        input, *offset, settings.range->preferredDistance, settings.range->responseTime);
}
} // namespace rgn::steering_detail
