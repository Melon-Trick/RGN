#include <beyond_the_stars/motion/control/moving_layout_envelope.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
using namespace beyond_the_stars;
namespace {
void require(bool condition, const char* reason) {
    if (!condition)
        throw std::runtime_error(reason);
}
void generatedBounds() {
    const std::array directions{Vec3{1, 0, 0},
                                Vec3{-1, 0, 0},
                                Vec3{0, 1, 0},
                                Vec3{0, -1, 0},
                                Vec3{0, 0, 1},
                                Vec3{0, 0, -1},
                                Vec3{1, 2, 3},
                                Vec3{-3, 2, -1},
                                Vec3{std::numeric_limits<float>::max(), 0, 0},
                                Vec3{std::numeric_limits<float>::denorm_min(), 0, 0}};
    const std::array orientations{NavigationTransform{},
                                  NavigationTransform{{}, {0, 1, 0}, {0, 0, 1}},
                                  NavigationTransform{{}, {0, 0, 1}, {0, 1, 0}},
                                  NavigationTransform{{}, {.5F, 0, 0}, {0, 0, 2}},
                                  NavigationTransform{{}, {0, 2, 0}, {0, 0, .5F}}};
    std::size_t checks{};
    for (const auto shape : {NavigationFormationShape::line,
                             NavigationFormationShape::column,
                             NavigationFormationShape::grid,
                             NavigationFormationShape::wedge,
                             NavigationFormationShape::circle})
        for (const auto count : {1U, 2U, 8U, 16U})
            for (const auto& frame : orientations) {
                const auto layout = generateFormationLayout(
                    count,
                    .2F,
                    frame,
                    NavigationFormationSettings{}.layout(shape).gridColumns(3).separation(.5F));
                require(layout.status == PathStatus::success, "actual generated layout");
                moving_formation_detail::LayoutEnvelope envelope;
                const auto local = generateFormationLayout(
                    count,
                    .2F,
                    {},
                    NavigationFormationSettings{}.layout(shape).gridColumns(3).separation(.5F));
                require(local.status == PathStatus::success, "local generated layout");
                for (const auto& slot : local.slots)
                    envelope.extend(slot.position);
                require(envelope.extent(frame, {}) == 0,
                        "stationary guide has no leading projection");
                for (const auto direction : directions) {
                    const double length =
                        std::hypot(double(direction.x), double(direction.y), double(direction.z));
                    const double bound = envelope.extent(frame, direction);
                    require(std::isfinite(bound) && bound >= 0,
                            "finite nonnegative extent for extreme finite directions");
                    for (const auto& slot : layout.slots) {
                        const auto offset = slot.position - frame.translation;
                        const double projection = (double(offset.x) * double(direction.x)
                                                   + double(offset.y) * double(direction.y)
                                                   + double(offset.z) * double(direction.z))
                                                  / length;
                        require(projection <= bound + 1e-6,
                                "all generated centres bounded along actual travel");
                        ++checks;
                    }
                }
            }
    moving_formation_detail::LayoutEnvelope column;
    column.extend({-3, 0, 0});
    require(column.extent({}, Vec3{-1, 0, 0}) == 3,
            "backward travel turns nominal tail into leading footprint");
    require(column.extent({}, Vec3{1, 0, 0}) == 0, "forward column retains existing anticipation");
    std::cout << "generated footprint projections=" << checks << '\n';
}
} // namespace
int main() {
    try {
        generatedBounds();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
