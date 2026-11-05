// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_builder.h>
#include <limits>
#include <string_view>

namespace rgn::studio::simulation::demonstration {
// Host-owned examples: DATA, no prediction/physics implementation or reserved
// kernel behavior keys. The same public builder interprets every description.
namespace keys {
inline constexpr std::string_view walk = "rgn.walk", jump = "rgn.jump", dash = "rgn.dash",
                                  flight = "rgn.flight", transfer = "rgn.transfer";
}
inline MovementDescription walking(MovementLimits limits, MovementObjective objective) {
    return {limits,
            MovementMetric::spatial,
            objective,
            MovementContact::continuousSupport,
            EndpointSupport::required,
            {},
            {}};
}
inline MovementDescription dashing(MovementLimits limits, MovementObjective objective) {
    return {limits,
            MovementMetric::spatial,
            objective,
            MovementContact::endpointSupport,
            EndpointSupport::any,
            {},
            {}};
}
inline MovementDescription
flying(MovementLimits limits, MovementObjective objective, double control) {
    return {limits,
            MovementMetric::spatial,
            objective,
            MovementContact::endpointSupport,
            EndpointSupport::forbidden,
            {},
            control};
}
inline MovementDescription
jumping(MovementLimits limits, MovementObjective objective, double departure, double arrival) {
    const auto infinity = std::numeric_limits<double>::infinity();
    return {limits,
            MovementMetric::gravityPlane,
            objective,
            MovementContact::takeoffAndLanding,
            EndpointSupport::required,
            GravityTransfer{{0, departure}, {-arrival, arrival}, {0, infinity}, {0, infinity}},
            {}};
}
} // namespace rgn::studio::simulation::demonstration
