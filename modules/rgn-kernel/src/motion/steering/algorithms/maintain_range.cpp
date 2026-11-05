// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"
#include "../detail/range_correction.h"

namespace rgn::steering_detail {
SteeringStatus
validateRange(const SteeringInput& input, const SteeringSettings& settings, WorkContext&) {
    if (!settings.range)
        return SteeringStatus::invalidSettings;
    // h*k < 2, k=1/responseTime, for the unsaturated constant-velocity,
    // fixed-axis ramp model. h<=T || h-T<T avoids both overflowing 2*T and
    // rounding h/2 up to T for subnormals. For T<h<2*T the subtraction is
    // exact with gradual underflow (Sterbenz/Goldberg theorem 11).
    // O(1) work/local memory, no allocation; no CPU performance claim.
    // This guard does not certify arbitrary host dynamics or weighted blends.
    const auto response = settings.range->responseTime;
    return input.interval <= response || input.interval - response < response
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
