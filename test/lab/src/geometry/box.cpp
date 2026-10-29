#include <rgn/navigation/foundation/math_constants.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/geometry/box.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>
namespace rgn::test_lab {
namespace {
Vec3 rotate(Vec3 point, Vec3 degrees) noexcept {
    const float roll = math::radians(degrees.x);
    const float pitch = math::radians(degrees.y);
    const float yaw = math::radians(degrees.z);

    const float rollCosine = std::cos(roll);
    const float rollSine = std::sin(roll);
    const Vec3 rolled{point.x,
                      point.y * rollCosine - point.z * rollSine,
                      point.y * rollSine + point.z * rollCosine};

    const float pitchCosine = std::cos(pitch);
    const float pitchSine = std::sin(pitch);
    const Vec3 pitched{rolled.x * pitchCosine + rolled.z * pitchSine,
                       rolled.y,
                       -rolled.x * pitchSine + rolled.z * pitchCosine};

    const float yawCosine = std::cos(yaw);
    const float yawSine = std::sin(yaw);
    return {pitched.x * yawCosine - pitched.y * yawSine,
            pitched.x * yawSine + pitched.y * yawCosine,
            pitched.z};
}

std::array<Vec3, 8> boxVertices(const StaticBoxSettings& box) noexcept {
    const Vec3 extent = box.halfExtents;
    std::array<Vec3, 8> vertices{Vec3{-extent.x, -extent.y, -extent.z},
                                 Vec3{extent.x, -extent.y, -extent.z},
                                 Vec3{extent.x, extent.y, -extent.z},
                                 Vec3{-extent.x, extent.y, -extent.z},
                                 Vec3{-extent.x, -extent.y, extent.z},
                                 Vec3{extent.x, -extent.y, extent.z},
                                 Vec3{extent.x, extent.y, extent.z},
                                 Vec3{-extent.x, extent.y, extent.z}};
    for (auto& vertex : vertices) {
        vertex = rotate(vertex, box.rotationDegrees) + box.center;
    }
    return vertices;
}

} // namespace
namespace geometry_detail {
void addBox(std::vector<Triangle>& triangles,
            const StaticBoxSettings& box,
            float& minimumHeight,
            float& maximumHeight) {
    const auto vertices = boxVertices(box);
    for (const auto& vertex : vertices) {
        minimumHeight = std::min(minimumHeight, vertex.z);
        maximumHeight = std::max(maximumHeight, vertex.z);
    }
    constexpr std::array<std::array<std::size_t, 3>, 12> faces{{{{0, 2, 1}},
                                                                {{0, 3, 2}},
                                                                {{4, 5, 6}},
                                                                {{4, 6, 7}},
                                                                {{0, 1, 5}},
                                                                {{0, 5, 4}},
                                                                {{3, 7, 6}},
                                                                {{3, 6, 2}},
                                                                {{0, 4, 7}},
                                                                {{0, 7, 3}},
                                                                {{1, 2, 6}},
                                                                {{1, 6, 5}}}};
    for (const auto& face : faces) {
        triangles.push_back({vertices[face[0]], vertices[face[1]], vertices[face[2]]});
    }
}

} // namespace geometry_detail
bool StaticBoxSettings::valid() const noexcept {
    if (!center.finite() || !halfExtents.finite() || !rotationDegrees.finite()
        || halfExtents.x <= 0.0F || halfExtents.y <= 0.0F || halfExtents.z <= 0.0F)
        return false;
    const auto vertices = boxVertices(*this);
    return std::all_of(vertices.begin(), vertices.end(), [](Vec3 vertex) { return vertex.finite(); });
}

void appendBoxGeometry(std::vector<Triangle>& triangles, const StaticBoxSettings& box) {
    if (!box.valid())
        return;
    float minimum = std::numeric_limits<float>::infinity();
    float maximum = -minimum;
    geometry_detail::addBox(triangles, box, minimum, maximum);
}

} // namespace rgn::test_lab
