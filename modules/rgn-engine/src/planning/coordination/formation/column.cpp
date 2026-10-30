#include <rgn/planning/coordination/formation_layout.h>

#include <cstddef>
#include <utility>

namespace rgn::formation_detail {
std::pair<double, double> column(std::size_t index, const LayoutDimensions& d) noexcept {
    return {-static_cast<double>(index) * d.spacing, 0};
}
} // namespace rgn::formation_detail
