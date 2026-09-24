#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <cstddef>
#include <utility>

namespace beyond_the_stars::formation_detail {
std::pair<double, double> column(std::size_t index, const LayoutDimensions& d) noexcept {
    return {-static_cast<double>(index) * d.spacing, 0};
}
} // namespace beyond_the_stars::formation_detail
