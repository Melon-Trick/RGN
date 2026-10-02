#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/planning/coordination/formation_layout.h>

#include <array>
#include <utility>

#include "rgn/planning/coordination/navigation_formation.h"

namespace rgn::formation_detail {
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
} // namespace rgn::formation_detail
