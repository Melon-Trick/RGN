#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

namespace beyond_the_stars::formation_detail {
std::pair<double, double> circle(std::size_t index, const LayoutDimensions& d) noexcept {
    const double angle =
        2 * std::numbers::pi * static_cast<double>(index) / static_cast<double>(d.count);
    return {d.circleRadius * std::cos(angle), d.circleRadius * std::sin(angle)};
}
} // namespace beyond_the_stars::formation_detail
