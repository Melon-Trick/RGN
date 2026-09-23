#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>
#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>

#include <array>
#include <utility>

#include "beyond_the_stars/motion/trajectory/smoothing_mode.h"
namespace beyond_the_stars::trajectory_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable curves{std::array{
    std::pair{SmoothingCurve::polyline, CurveAlgorithm{polylineTangents, false}},
    std::pair{SmoothingCurve::cubicHermite, CurveAlgorithm{hermiteTangents, false}},
    std::pair{SmoothingCurve::centripetalCatmullRom, CurveAlgorithm{catmullRomTangents, true}},
    std::pair{SmoothingCurve::naturalCubicSpline, CurveAlgorithm{naturalSplineTangents, true}}}};
constexpr foundation_detail::StaticAlgorithmTable optimizers{
    std::array{std::pair{SmoothingOptimizer::none, KnotOptimizer{}},
               std::pair{SmoothingOptimizer::coordinateSearch, &coordinateSearch},
               std::pair{SmoothingOptimizer::gradientDescent, &gradientDescent}}};
} // namespace
const CurveAlgorithm& curveAlgorithm(SmoothingCurve curve) noexcept {
    const auto* selected = curves.find(curve);
    // Keep the historical Hermite fallback; public settings reject invalid identities first.
    return selected ? *selected : *curves.find(SmoothingCurve::cubicHermite);
}
KnotOptimizer knotOptimizer(SmoothingOptimizer optimizer) noexcept {
    const auto* selected = optimizers.find(optimizer);
    return selected ? *selected : nullptr;
}
} // namespace beyond_the_stars::trajectory_detail
