#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/prediction/algorithm.h>

#include <array>
#include <utility>

namespace rgn::prediction_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable algorithms{std::array{
    std::pair{MovementPredictionMode::tracking, Algorithm{&tracking, false, true}},
    std::pair{MovementPredictionMode::brakingPrefix, Algorithm{&brakingPrefix, true, false}}}};
}
const Algorithm* algorithm(MovementPredictionMode mode) noexcept {
    return algorithms.find(mode);
}
} // namespace rgn::prediction_detail
namespace rgn {
bool validMovementPredictionMode(MovementPredictionMode mode) noexcept {
    return prediction_detail::algorithm(mode) != nullptr;
}
bool movementPredictionSupportsDriven(MovementPredictionMode mode) noexcept {
    const auto* selected = prediction_detail::algorithm(mode);
    return selected && selected->supportsDriven;
}
} // namespace rgn
