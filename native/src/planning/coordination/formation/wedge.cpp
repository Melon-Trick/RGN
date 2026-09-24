#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <cstddef>
#include <utility>

namespace beyond_the_stars::formation_detail {
std::pair<double, double> wedge(std::size_t index, const LayoutDimensions& d) noexcept {
    if (!index)
        return {0, 0};
    const auto row = (index + 1) / 2;
    const double x = -static_cast<double>(row) * d.spacing;
    return {x, (index % 2 ? -1 : 1) * -x};
}
} // namespace beyond_the_stars::formation_detail
