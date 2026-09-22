#pragma once

#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace beyond_the_stars {

/// Optional, bounded knot optimization before collision-certified curve fitting.
/// Clearance is a soft preference; narrow passages remain available. Endpoints stay fixed.
struct SmoothingSettings {
    SmoothingMode mode{
        static_cast<SmoothingMode>(configuration::defaults::trajectory::smoothing::mode)};
    float maximumKnotOffset{configuration::defaults::trajectory::smoothing::maximumKnotOffset};
    float preferredClearance{configuration::defaults::trajectory::smoothing::preferredClearance};
    float curvatureWeight{configuration::defaults::trajectory::smoothing::curvatureWeight};
    float clearanceWeight{configuration::defaults::trajectory::smoothing::clearanceWeight};
    std::size_t iterations{configuration::defaults::trajectory::smoothing::iterations};

    std::shared_ptr<const SmoothingStrategy> strategy = nullptr;

    [[nodiscard]] bool valid() const noexcept {
        return (!strategy || static_cast<bool>(*strategy))
               && mode <= SmoothingMode::gradientDescentNaturalSpline
               && std::isfinite(maximumKnotOffset) && maximumKnotOffset > 0
               && std::isfinite(preferredClearance) && preferredClearance >= 0
               && std::isfinite(curvatureWeight) && curvatureWeight >= 0
               && std::isfinite(clearanceWeight) && clearanceWeight >= 0 && iterations > 0
               && iterations <= 64;
    }
};
} // namespace beyond_the_stars
