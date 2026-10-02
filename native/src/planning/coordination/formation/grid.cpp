#include <rgn/planning/coordination/formation_layout.h>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace rgn::formation_detail {
std::pair<double, double> grid(std::size_t index, const LayoutDimensions& d) noexcept {
    const auto row = index / d.columns;
    const auto count = std::min(d.columns, d.count - row * d.columns);
    return {-static_cast<double>(row) * d.spacing,
            (static_cast<double>(index % d.columns) - static_cast<double>(count - 1) / 2)
                * d.spacing};
}
} // namespace rgn::formation_detail
