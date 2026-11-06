// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>

namespace rgn::steering_detail {
struct FrameBasis {
    Vec3 forward, left, up;

    Vec3 transform(Vec3 local) const noexcept {
        return forward * local.x + left * local.y + up * local.z;
    }
};

inline std::optional<FrameBasis> frameBasis(Vec3 forwardHint, Vec3 upHint) noexcept {
    // Normalize before the cross products to keep intermediate magnitudes
    // bounded. A pair with no representable transverse axis is invalid.
    const auto forward = forwardHint.unit();
    const auto hint = upHint.unit();
    if (!forward || !hint)
        return {};
    const auto left = cross(*hint, *forward).unit();
    if (!left)
        return {};
    // Rebuild the transverse pair from forward. When the hints are nearly
    // parallel, rounding in their first cross product can skew that axis.
    const auto up = cross(*forward, *left).unit();
    if (!up)
        return {};
    return FrameBasis{*forward, cross(*up, *forward), *up};
}
} // namespace rgn::steering_detail
