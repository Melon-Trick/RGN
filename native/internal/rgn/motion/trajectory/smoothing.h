#pragma once

#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <utility>
#include <vector>

namespace rgn::trajectory_detail {
/// Incoming/outgoing local Hermite derivatives. Nonuniform parameter intervals preserve G1.
[[nodiscard]] std::vector<std::pair<Vec3, Vec3>>
curveTangents(const std::vector<Vec3>& points, SmoothingCurve curve, float tangentScale);
/// Changes private fitting knots only; source topology and action endpoints are retained.
[[nodiscard]] bool smoothKnots(std::vector<Vec3>& points,
                               const TrajectoryConstraint& constraint,
                               float radius,
                               const SmoothingSettings& settings);
} // namespace rgn::trajectory_detail
