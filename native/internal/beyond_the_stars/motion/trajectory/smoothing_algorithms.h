#pragma once
#include <beyond_the_stars/motion/trajectory/smoothing.h>

#include <cstddef>
#include <limits>
#include <utility>
#include <vector>
namespace beyond_the_stars::trajectory_detail {
using Tangents = std::vector<std::pair<Vec3, Vec3>>;
using CurveBuilder = Tangents (*)(const std::vector<Vec3>&, float);
struct CurveAlgorithm {
    CurveBuilder tangents;
    bool compactSubdivisions;
};
[[nodiscard]] const CurveAlgorithm& curveAlgorithm(SmoothingCurve curve) noexcept;
[[nodiscard]] Tangents polylineTangents(const std::vector<Vec3>& points, float scale);
[[nodiscard]] Tangents hermiteTangents(const std::vector<Vec3>& points, float scale);
[[nodiscard]] Tangents catmullRomTangents(const std::vector<Vec3>& points, float scale);
[[nodiscard]] Tangents naturalSplineTangents(const std::vector<Vec3>& points, float scale);
using InteriorTangent = std::pair<Vec3, Vec3> (*)(Vec3, Vec3, float, float, float);
[[nodiscard]] Tangents
localTangents(const std::vector<Vec3>& points, float scale, InteriorTangent interior);
/// One proposal step shares the objective and acceptance oracle across all optimizers.
/// The enclosing sweep owns ordering, budgets, anchors and publication of the accepted knot.
struct KnotStep {
    const std::vector<Vec3>& points;
    std::size_t index;
    Vec3 anchor;
    const TrajectoryConstraint& constraint;
    float radius;
    const SmoothingSettings& settings;
    float step;
    Vec3 current, best;
    float bestScore;
    [[nodiscard]] float score(Vec3 candidate,
                              float ceiling = std::numeric_limits<float>::infinity()) const;
    void consider(Vec3 candidate);
};
using KnotOptimizer = void (*)(KnotStep&);
[[nodiscard]] KnotOptimizer knotOptimizer(SmoothingOptimizer optimizer) noexcept;
void coordinateSearch(KnotStep& context);
void gradientDescent(KnotStep& context);
} // namespace beyond_the_stars::trajectory_detail
