#include <array>
#include <cstddef>
#include <map>
#include <span>
#include <utility>

#include <bts_editor/scene/terrain/terrain_brush.h>

#include "algorithm.h"
#include "deformation.h"

namespace bts_editor::brush_detail {
void smooth(std::span<Triangle> triangles, Vec3 center, const TerrainBrush& brush) {
    using Key = std::array<float, 3>;
    std::map<Key, std::pair<double, std::size_t>> neighbours;
    for (const auto& triangle : triangles) {
        const std::array points{triangle.a, triangle.b, triangle.c};
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto& point = points[i];
            auto& entry = neighbours[{point.x, point.y, point.z}];
            entry.first += static_cast<double>(points[(i + 1) % 3].z) + points[(i + 2) % 3].z;
            entry.second += 2;
        }
    }
    deform(triangles, center, brush.radius, [&brush, &neighbours](Vec3 point) {
        const auto& entry = neighbours.at({point.x, point.y, point.z});
        const float target = static_cast<float>(entry.first / static_cast<double>(entry.second));
        return approach(point.z, target, brush.amount);
    });
}
} // namespace bts_editor::brush_detail
