#pragma once

#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <functional>
#include <span>

namespace beyond_the_stars {
struct SmoothingSettings;

/// Borrowed for one proposal. Coordinates use the constraint's frame and world units.
struct SmoothingContext {
    std::span<const Vec3> source;
    TrajectoryConstraintStamp stamp;
    float agentRadius{};
    const SmoothingSettings& settings;
};

/// Proposes private fitting knots, initially copied from source, without changing their count.
/// Return false to reject the build. Endpoints must remain exact; each interior displacement
/// is bounded by maximumKnotOffset. The common fitter certifies the resulting curve.
/// Configure before sharing; captures must support concurrent invocations and must not mutate
/// the world/constraint. Exceptions fail this build. The trajectory retains the strategy for
/// retarget.
using SmoothingStrategy = std::function<bool(const SmoothingContext&, std::span<Vec3>)>;
} // namespace beyond_the_stars
