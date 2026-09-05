#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>

namespace beyond_the_stars {

/// Collision, cost and clearance measurements for one candidate segment.
struct NavigationPathSegmentEvaluation {
    bool valid{};
    float cost{};
    float minimumClearance{};
    std::size_t validationSamples{};
};

/// Deterministic path simplification, smoothing and final validation utilities.
class NavigationPathPostProcessor final {
public:
    /// Applies the post-processing stages enabled by @p options in place.
    /// Single-Volume paths only. Provider topology/discontinuities are rejected without mutation;
    /// their fitting belongs to MotionPlan, which preserves explicit execution boundaries.
    [[nodiscard]] static bool
    process(Path& path, const Volume& volume, const QueryOptions& options);

    [[nodiscard]] static NavigationPathSegmentEvaluation
    evaluateSegment(const Volume& volume, Vec3 start, Vec3 end, const QueryOptions& options);

    [[nodiscard]] static bool validate(const Path& path,
                                       const Volume& volume,
                                       const QueryOptions& options,
                                       std::size_t* validationSamples = nullptr);
};

} // namespace beyond_the_stars
