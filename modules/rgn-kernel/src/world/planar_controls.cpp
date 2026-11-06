// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/planar_controls.h>
#include <algorithm>
#include <array>
#include <numbers>

namespace rgn {
namespace {
constexpr auto diagonalScale = 1 / std::numbers::sqrt2;
constexpr std::array directions{PlanarControlAxes{1, 0},
                                PlanarControlAxes{0, 1},
                                PlanarControlAxes{-1, 0},
                                PlanarControlAxes{0, -1},
                                PlanarControlAxes{1, 1},
                                PlanarControlAxes{-1, 1},
                                PlanarControlAxes{-1, -1},
                                PlanarControlAxes{1, -1}};

double scale(PlanarControlAxes axes) noexcept {
    return axes.longitudinal && axes.lateral ? diagonalScale : 1;
}
std::optional<Vec3> planarUnit(Vec3 direction, Vec3 up, double minimumFraction) noexcept {
    const auto unit = direction.unit();
    if (!unit)
        return {};
    const auto planar = cross(up, cross(*unit, up));
    if (planar.length() < minimumFraction)
        return {};
    return planar.unit();
}
} // namespace

bool PlanarControlSettings::valid() const noexcept {
    return up.unit().has_value() && minimumPlanarFraction > 0 && minimumPlanarFraction <= 1
           && tieTolerance >= 0 && tieTolerance < 1;
}
Vec3 PlanarControlFrame::direction(PlanarControlAxes axes) const noexcept {
    return (forward * axes.longitudinal + right * axes.lateral) * scale(axes);
}
PlanarControlSelection selectPlanarControls(Vec3 desired,
                                            Vec3 viewForward,
                                            const PlanarControlSettings& settings) noexcept {
    if (!settings.valid())
        return {PlanarControlStatus::invalidSettings};
    const auto up = *settings.up.unit();
    const auto forward = planarUnit(viewForward, up, settings.minimumPlanarFraction);
    if (!forward)
        return {PlanarControlStatus::invalidView};
    if (!desired.finite())
        return {PlanarControlStatus::invalidInput};
    const auto target = planarUnit(desired, up, settings.minimumPlanarFraction);
    if (!target)
        return {PlanarControlStatus::neutral};
    const PlanarControlFrame frame{*forward, cross(*forward, up)};
    const auto longitudinal = dot(*target, frame.forward), lateral = dot(*target, frame.right);

    // At most eight unit actions: O(1) time, scratch and retained state,
    // with no heap allocation. Excludes host observation and application.
    const auto count = settings.diagonal ? directions.size() : 4;
    const auto score = [&](PlanarControlAxes axes) {
        return (longitudinal * axes.longitudinal + lateral * axes.lateral) * scale(axes);
    };
    double best = -1;
    for (std::size_t i = 0; i < count; ++i)
        best = std::max(best, score(directions[i]));
    for (std::size_t i = 0; i < count; ++i)
        if (best - score(directions[i]) <= settings.tieTolerance)
            return {PlanarControlStatus::ready, directions[i], frame};
    return {PlanarControlStatus::invalidInput};
}
} // namespace rgn
