#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>
#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <array>
#include <utility>

#include "beyond_the_stars/planning/coordination/navigation_formation.h"

namespace beyond_the_stars::formation_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable algorithms{
    std::array{std::pair{NavigationFormationShape::line, &line},
               std::pair{NavigationFormationShape::column, &column},
               std::pair{NavigationFormationShape::grid, &grid},
               std::pair{NavigationFormationShape::wedge, &wedge},
               std::pair{NavigationFormationShape::circle, &circle}}};
}
LayoutAlgorithm layoutAlgorithm(NavigationFormationShape shape) noexcept {
    const auto* selected = algorithms.find(shape);
    return selected ? *selected : nullptr;
}
} // namespace beyond_the_stars::formation_detail
