// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/planar_controls.h>
#include <array>
#include <span>

namespace rgn::planar_detail {
inline constexpr std::array directions{PlanarControlAxes{1, 0},
                                       PlanarControlAxes{0, 1},
                                       PlanarControlAxes{-1, 0},
                                       PlanarControlAxes{0, -1},
                                       PlanarControlAxes{1, 1},
                                       PlanarControlAxes{-1, 1},
                                       PlanarControlAxes{-1, -1},
                                       PlanarControlAxes{1, -1}};

inline std::span<const PlanarControlAxes>
directionsFor(const PlanarControlSettings& settings) noexcept {
    return std::span{directions}.first(settings.diagonal ? directions.size() : 4);
}
inline std::optional<Vec3> planarUnit(Vec3 direction, Vec3 up, double minimumFraction) noexcept {
    const auto unit = direction.unit();
    if (!unit)
        return {};
    const auto planar = cross(up, cross(*unit, up));
    if (planar.length() < minimumFraction)
        return {};
    return planar.unit();
}
} // namespace rgn::planar_detail
