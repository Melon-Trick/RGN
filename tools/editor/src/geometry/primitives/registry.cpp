#include <beyond_the_stars/framework/dispatch/static_algorithm_table.h>

#include <array>
#include <cstddef>
#include <utility>

#include <bts_editor/geometry/scene_object.h>

#include "generator.h"
namespace bts_editor::scene_geometry {
namespace {
constexpr beyond_the_stars::foundation_detail::
    StaticAlgorithmTable<ObjectKind, Generator, static_cast<std::size_t>(ObjectKind::count)>
        generators{std::array{std::pair{ObjectKind::box, &box},
                              std::pair{ObjectKind::slab, &box},
                              std::pair{ObjectKind::wall, &box},
                              std::pair{ObjectKind::ramp, &ramp},
                              std::pair{ObjectKind::stairs, &stairs},
                              std::pair{ObjectKind::ladder, &ladder},
                              std::pair{ObjectKind::column, &column},
                              std::pair{ObjectKind::bridge, &bridge}}};
}
Generator generator(ObjectKind kind) noexcept {
    const auto* selected = generators.find(kind);
    return selected ? *selected : nullptr;
}
} // namespace bts_editor::scene_geometry
