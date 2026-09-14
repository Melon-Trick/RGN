#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <span>
#include <stdexcept>
#include <utility>

#include <bts_editor/terrain_brush.h>
namespace bts_editor {
void applyTerrainBrush(std::span<beyond_the_stars::Triangle> triangles,
                       beyond_the_stars::Vec3 center,
                       const TerrainBrush& brush) {
    if (!center.finite() || !std::isfinite(brush.radius) || brush.radius <= 0
        || !std::isfinite(brush.amount) || !std::isfinite(brush.targetHeight)
        || (brush.operation != BrushOperation::elevate && brush.operation != BrushOperation::flatten
            && brush.operation != BrushOperation::smooth))
        throw std::runtime_error("Pinceau invalide");
    using Key = std::array<float, 3>;
    std::map<Key, std::pair<double, std::size_t>> neighbours;
    if (brush.operation == BrushOperation::smooth)
        for (const auto& triangle : triangles) {
            const std::array points{triangle.a, triangle.b, triangle.c};
            for (std::size_t i = 0; i < points.size(); ++i) {
                const auto& point = points[i];
                auto& entry = neighbours[{point.x, point.y, point.z}];
                entry.first += static_cast<double>(points[(i + 1) % 3].z) + points[(i + 2) % 3].z;
                entry.second += 2;
            }
        }
    for (auto& triangle : triangles)
        for (auto* point : {&triangle.a, &triangle.b, &triangle.c}) {
            const auto delta = *point - center;
            const float t = std::max(0.F, 1.F - std::hypot(delta.x, delta.y) / brush.radius);
            float change = brush.amount;
            if (brush.operation != BrushOperation::elevate) {
                float target = brush.targetHeight;
                if (brush.operation == BrushOperation::smooth) {
                    const auto& entry = neighbours.at({point->x, point->y, point->z});
                    target = static_cast<float>(entry.first / static_cast<double>(entry.second));
                }
                change = (target - point->z) * std::clamp(brush.amount, 0.F, 1.F);
            }
            point->z += change * t * t * (3.F - 2.F * t);
        }
}
} // namespace bts_editor
