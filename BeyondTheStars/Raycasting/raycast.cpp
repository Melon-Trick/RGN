#include <beyond_the_stars/raycast.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace beyond_the_stars {

RaycastHit Raycaster::trace(const Volume& volume, Vec3 start, Vec3 end, float radius, bool collectTraversal) {
    RaycastHit result;
    if (!start.finite() || !end.finite() || !std::isfinite(radius) || radius < 0.0F) {
        result.blocked = true;
        result.fraction = 0.0F;
        result.position = start;
        return result;
    }
    const auto clipping = intersectSegmentAabb(start, end, volume.navigationBounds());
    if (!clipping.hit) return result;
    const Vec3 fullDirection = end - start;
    const float segmentLength = fullDirection.length();
    if (segmentLength <= 1.0e-7F) {
        const auto coordinate = volume.worldToVoxel(start);
        result.blocked = !coordinate || !volume.traversable(*coordinate, radius);
        result.position = start;
        if (coordinate) result.voxel = *coordinate;
        result.visitedVoxelCount = coordinate ? 1U : 0U;
        return result;
    }

    const float epsilonT = std::min(1.0e-5F, 0.25F * volume.voxelSize() / segmentLength);
    float t = std::clamp(clipping.entry + epsilonT, 0.0F, 1.0F);
    const float tEnd = std::clamp(clipping.exit, 0.0F, 1.0F);
    auto coordinate = volume.worldToVoxel(lerp(start, end, t));
    if (!coordinate) return result;

    const std::array<float, 3> direction{fullDirection.x, fullDirection.y, fullDirection.z};
    const std::array<float, 3> origin{start.x, start.y, start.z};
    const std::array<float, 3> navMin{volume.navigationBounds().min.x, volume.navigationBounds().min.y,
                                      volume.navigationBounds().min.z};
    std::array<std::int32_t, 3> cell{coordinate->x, coordinate->y, coordinate->z};
    std::array<int, 3> step{};
    std::array<float, 3> next{};
    std::array<float, 3> delta{};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (std::abs(direction[axis]) < 1.0e-8F) {
            step[axis] = 0;
            next[axis] = delta[axis] = std::numeric_limits<float>::infinity();
        } else {
            step[axis] = direction[axis] > 0.0F ? 1 : -1;
            const float boundary = navMin[axis] + static_cast<float>(cell[axis] + (step[axis] > 0 ? 1 : 0)) * volume.voxelSize();
            next[axis] = (boundary - origin[axis]) / direction[axis];
            delta[axis] = volume.voxelSize() / std::abs(direction[axis]);
        }
    }

    Vec3 lastNormal{};
    const Int3 dimensions = volume.dimensions();
    const std::size_t safety = static_cast<std::size_t>(dimensions.x + dimensions.y + dimensions.z + 3);
    for (std::size_t iteration = 0; iteration < safety && t <= tEnd + epsilonT; ++iteration) {
        const Int3 current{cell[0], cell[1], cell[2]};
        if (!volume.contains(current)) break;
        ++result.visitedVoxelCount;
        if (collectTraversal) result.traversal.push_back(current);
        if (!volume.traversable(current, radius)) {
            result.blocked = true;
            result.fraction = std::clamp(t, 0.0F, 1.0F);
            result.position = lerp(start, end, result.fraction);
            result.normal = lastNormal;
            result.voxel = current;
            return result;
        }
        std::size_t axis = 0;
        if (next[1] < next[axis]) axis = 1;
        if (next[2] < next[axis]) axis = 2;
        t = next[axis];
        next[axis] += delta[axis];
        cell[axis] += step[axis];
        lastNormal = {};
        if (axis == 0) lastNormal.x = static_cast<float>(-step[axis]);
        if (axis == 1) lastNormal.y = static_cast<float>(-step[axis]);
        if (axis == 2) lastNormal.z = static_cast<float>(-step[axis]);
    }
    result.position = end;
    return result;
}

ConeCastResult castCone(const Volume& volume, const Cone& cone, std::size_t maximumResults) {
    ConeCastResult result;
    if (!cone.origin.finite() || !cone.direction.finite() || !std::isfinite(cone.length) ||
        !std::isfinite(cone.halfAngleRadians) || cone.length <= 0.0F ||
        cone.halfAngleRadians <= 0.0F || cone.halfAngleRadians >= 1.57079632679F) return result;
    const Vec3 direction = cone.direction.normalized();
    const float cosine = std::cos(cone.halfAngleRadians);
    for (const Int3 coordinate : volume.occupiedVoxels()) {
        ++result.testedVoxelCount;
        const Vec3 offset = volume.voxelCenter(coordinate) - cone.origin;
        const float range = offset.length();
        if (range > cone.length + volume.voxelSize() * 0.8660254F || range <= 1.0e-6F) continue;
        if (dot(offset / range, direction) < cosine) continue;
        if (result.occupiedVoxels.size() == maximumResults) { result.truncated = true; break; }
        result.occupiedVoxels.push_back(coordinate);
    }
    return result;
}

} // namespace beyond_the_stars
