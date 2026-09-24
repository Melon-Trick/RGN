#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <cstddef>
#include <utility>

namespace beyond_the_stars::formation_detail {
std::pair<double, double> line(std::size_t index, const LayoutDimensions& d) noexcept {
    return {0, (static_cast<double>(index) - static_cast<double>(d.count - 1) / 2) * d.spacing};
}
} // namespace beyond_the_stars::formation_detail
