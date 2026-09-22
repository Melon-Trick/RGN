#pragma once

#include <cstdint>

namespace beyond_the_stars {
enum class SmoothingCurve : std::uint32_t {
    polyline,
    cubicHermite,
    centripetalCatmullRom,
    naturalCubicSpline
};
enum class SmoothingOptimizer : std::uint32_t {
    none,
    coordinateSearch,
    gradientDescent
};

/// Stable pipeline identifiers, shared by the C ABI and saved scenes.
enum class SmoothingMode : std::uint32_t {
    invalid = UINT32_MAX,
    linear = 0,
    cubicHermite = 1,
    coordinateSearchHermite = 2,
    centripetalCatmullRom = 3,
    gradientDescentHermite = 4,
    gradientDescentCatmullRom = 5,
    coordinateSearchCatmullRom = 6,
    coordinateSearchPolyline = 7,
    gradientDescentPolyline = 8,
    naturalCubicSpline = 9,
    coordinateSearchNaturalSpline = 10,
    gradientDescentNaturalSpline = 11,
    // Source compatibility; new interfaces display the algorithm names above.
    rounded = cubicHermite,
    comfort = coordinateSearchHermite
};

[[nodiscard]] constexpr SmoothingCurve smoothingCurve(SmoothingMode mode) noexcept {
    switch (mode) {
        case SmoothingMode::linear:
        case SmoothingMode::coordinateSearchPolyline:
        case SmoothingMode::gradientDescentPolyline:
            return SmoothingCurve::polyline;
        case SmoothingMode::centripetalCatmullRom:
        case SmoothingMode::gradientDescentCatmullRom:
        case SmoothingMode::coordinateSearchCatmullRom:
            return SmoothingCurve::centripetalCatmullRom;
        case SmoothingMode::naturalCubicSpline:
        case SmoothingMode::coordinateSearchNaturalSpline:
        case SmoothingMode::gradientDescentNaturalSpline:
            return SmoothingCurve::naturalCubicSpline;
        default:
            return SmoothingCurve::cubicHermite;
    }
}
[[nodiscard]] constexpr SmoothingOptimizer smoothingOptimizer(SmoothingMode mode) noexcept {
    switch (mode) {
        case SmoothingMode::coordinateSearchHermite:
        case SmoothingMode::coordinateSearchCatmullRom:
        case SmoothingMode::coordinateSearchPolyline:
        case SmoothingMode::coordinateSearchNaturalSpline:
            return SmoothingOptimizer::coordinateSearch;
        case SmoothingMode::gradientDescentHermite:
        case SmoothingMode::gradientDescentCatmullRom:
        case SmoothingMode::gradientDescentPolyline:
        case SmoothingMode::gradientDescentNaturalSpline:
            return SmoothingOptimizer::gradientDescent;
        default:
            return SmoothingOptimizer::none;
    }
}
[[nodiscard]] constexpr SmoothingMode smoothingMode(SmoothingCurve curve,
                                                    SmoothingOptimizer optimizer) noexcept {
    constexpr SmoothingMode modes[4][3]{{SmoothingMode::linear,
                                         SmoothingMode::coordinateSearchPolyline,
                                         SmoothingMode::gradientDescentPolyline},
                                        {SmoothingMode::cubicHermite,
                                         SmoothingMode::coordinateSearchHermite,
                                         SmoothingMode::gradientDescentHermite},
                                        {SmoothingMode::centripetalCatmullRom,
                                         SmoothingMode::coordinateSearchCatmullRom,
                                         SmoothingMode::gradientDescentCatmullRom},
                                        {SmoothingMode::naturalCubicSpline,
                                         SmoothingMode::coordinateSearchNaturalSpline,
                                         SmoothingMode::gradientDescentNaturalSpline}};
    if (curve > SmoothingCurve::naturalCubicSpline
        || optimizer > SmoothingOptimizer::gradientDescent)
        return SmoothingMode::invalid;
    return modes[static_cast<std::uint32_t>(curve)][static_cast<std::uint32_t>(optimizer)];
}
} // namespace beyond_the_stars
