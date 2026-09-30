#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

#include <bts_editor/geometry/scene_object.h>

#include "assertions.h"

namespace {
using namespace bts_editor;
using beyond_the_stars::Vec3;
using editor_tests::require;
std::uint64_t hash = 14695981039346656037ULL;
void capture(Vec3 p) {
    for (const auto value : {p.x, p.y, p.z}) {
        hash ^= std::bit_cast<std::uint32_t>(value);
        hash *= 1099511628211ULL;
    }
}
void geometry() {
    for (const int segments : {3, 8}) {
        const std::array<std::size_t, 8> counts{12,
                                                12,
                                                12,
                                                8,
                                                static_cast<std::size_t>(12 * segments),
                                                static_cast<std::size_t>(12 * (segments + 2)),
                                                static_cast<std::size_t>(4 * segments),
                                                36};
        for (int index = 0; index < static_cast<int>(ObjectKind::count); ++index) {
            SceneObject object;
            object.kind = static_cast<ObjectKind>(index);
            object.segments = segments;
            const auto local = objectGeometry(object);
            require(local.size() == counts[static_cast<std::size_t>(index)],
                    "primitive triangle count");
            object.transform = {0, 2, 0, 0, -3, 0, 0, 0, 0, 0, 4, 0, 10, -5, 7, 1};
            const auto world = objectGeometry(object);
            require(world.size() == local.size(), "transform changed topology");
            for (std::size_t i = 0; i < local.size(); ++i) {
                require(local[i].normal().finite() && local[i].normal().length() > .99F,
                        "degenerate local triangle");
                require(world[i].normal().finite() && world[i].normal().length() > .99F,
                        "degenerate transformed triangle");
                const std::array points{local[i].a, local[i].b, local[i].c};
                const std::array transformed{world[i].a, world[i].b, world[i].c};
                for (std::size_t j = 0; j < points.size(); ++j) {
                    const auto p = points[j];
                    const Vec3 expected{-3 * p.y + 10, 2 * p.x - 5, 4 * p.z + 7};
                    require((transformed[j] - expected).length() < 1.e-5F,
                            "rotation, scale, translation or vertex ordering changed");
                    capture(p);
                    capture(transformed[j]);
                }
            }
            object.enabled = false;
            require(objectGeometry(object).empty(), "disabled geometry generated");
        }
    }
}
void admission() {
    const auto rejected = [](const SceneObject& object) {
        try {
            (void)objectGeometry(object);
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    };
    for (const int kind : {-1, static_cast<int>(ObjectKind::count), 9999}) {
        SceneObject object;
        object.kind = static_cast<ObjectKind>(kind);
        require(rejected(object), "unknown geometry identity accepted");
        object.enabled = false;
        require(rejected(object), "disabled state bypassed admission");
    }
    SceneObject object;
    object.segments = 65;
    require(rejected(object), "segment budget accepted");
    object.segments = 2;
    object.kind = ObjectKind::column;
    require(rejected(object), "degenerate column accepted");
    object = {};
    object.transform[0] = std::numeric_limits<float>::infinity();
    require(rejected(object), "nonfinite transform accepted");
    object = {};
    object.transform[0] = 0;
    require(rejected(object), "collapsed transform accepted");
}
} // namespace
int main() {
    try {
        geometry();
        admission();
        std::cout << "Eight object kinds, topology/transforms/admission passed; fingerprint="
                  << hash << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
