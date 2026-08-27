#include <beyond_the_stars/ground.hpp>
#include <BeyondTheStars/Nav3D/Nav3DDataGenerator.h>

#include <Recast.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace beyond_the_stars {

GroundBuildResult GroundNavigation::rasterize(const GeometryProvider& geometry, Aabb bounds,
                                               const GroundBuildSettings& settings) const {
    if (!bounds.valid() || bounds.size().x <= 0.0F || bounds.size().z <= 0.0F ||
        !std::isfinite(settings.cellSize) || settings.cellSize <= 0.0F ||
        !std::isfinite(settings.cellHeight) || settings.cellHeight <= 0.0F ||
        !std::isfinite(settings.maximumWalkableSlopeDegrees) ||
        settings.maximumWalkableSlopeDegrees < 0.0F || settings.maximumWalkableSlopeDegrees >= 90.0F ||
        settings.spanMergeThreshold < 0 || settings.maximumTriangles == 0 || settings.maximumCellCount == 0)
        return {GroundBuildStatus::invalidInput, {}, "invalid ground rasterization input"};

    std::vector<float> vertices;
    std::vector<int> indices;
    bool triangleBudgetExceeded{};
    geometry.forEachTriangle([&](const Triangle& triangle) {
        if (indices.size() / 3U >= settings.maximumTriangles ||
            indices.size() / 3U >= static_cast<std::size_t>(std::numeric_limits<int>::max() / 3)) {
            triangleBudgetExceeded = true;
            return;
        }
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite()) return;
        const int base = static_cast<int>(vertices.size() / 3U);
        for (const Vec3 point : {triangle.a, triangle.b, triangle.c}) {
            vertices.push_back(point.x); vertices.push_back(point.y); vertices.push_back(point.z);
        }
        indices.push_back(base); indices.push_back(base + 1); indices.push_back(base + 2);
    });
    if (triangleBudgetExceeded)
        return {GroundBuildStatus::budgetExceeded, {}, "geometry exceeds explicit triangle budget"};
    const int triangleCount = static_cast<int>(indices.size() / 3U);
    if (triangleCount == 0) return {GroundBuildStatus::invalidInput, {}, "geometry contains no valid triangles"};

    const float minimum[3]{bounds.min.x, bounds.min.y, bounds.min.z};
    const float maximum[3]{bounds.max.x, bounds.max.y, bounds.max.z};
    const double requestedWidth = std::ceil(static_cast<double>(bounds.size().x) /
                                            static_cast<double>(settings.cellSize));
    const double requestedDepth = std::ceil(static_cast<double>(bounds.size().z) /
                                            static_cast<double>(settings.cellSize));
    if (!std::isfinite(requestedWidth) || !std::isfinite(requestedDepth) ||
        requestedWidth <= 0.0 || requestedDepth <= 0.0 ||
        requestedWidth > static_cast<double>(std::numeric_limits<int>::max()) ||
        requestedDepth > static_cast<double>(std::numeric_limits<int>::max()) ||
        requestedWidth * requestedDepth > static_cast<double>(settings.maximumCellCount))
        return {GroundBuildStatus::budgetExceeded, {}, "ground grid exceeds explicit cell budget"};
    int width{};
    int depth{};
    rcCalcGridSize(minimum, maximum, settings.cellSize, &width, &depth);
    if (width <= 0 || depth <= 0) return {GroundBuildStatus::invalidInput, {}, "computed ground grid is empty"};
    rcContext context(false);
    rcHeightfield* heightfield = rcAllocHeightfield();
    if (!heightfield) return {GroundBuildStatus::allocationFailure, {}, "Recast heightfield allocation failed"};
    if (!rcCreateHeightfield(&context, *heightfield, width, depth, minimum, maximum,
                             settings.cellSize, settings.cellHeight)) {
        rcFreeHeightField(heightfield);
        return {GroundBuildStatus::allocationFailure, {}, "Recast heightfield initialization failed"};
    }
    std::vector<unsigned char> areas(static_cast<std::size_t>(triangleCount), RC_NULL_AREA);
    rcMarkWalkableTriangles(&context, settings.maximumWalkableSlopeDegrees, vertices.data(),
                            static_cast<int>(vertices.size() / 3U), indices.data(), triangleCount, areas.data());
    const bool rasterized = rcRasterizeTriangles(&context, vertices.data(), static_cast<int>(vertices.size() / 3U),
                                                  indices.data(), areas.data(), triangleCount, *heightfield,
                                                  settings.spanMergeThreshold);
    if (!rasterized) {
        rcFreeHeightField(heightfield);
        return {GroundBuildStatus::rasterizationFailure, {}, "Recast triangle rasterization failed"};
    }
    std::size_t spans{};
    const std::size_t cellCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(depth);
    for (std::size_t index = 0; index < cellCount; ++index)
        for (rcSpan* span = heightfield->spans[index]; span; span = span->next) ++spans;
    const auto walkable = static_cast<std::size_t>(std::count(areas.begin(), areas.end(), RC_WALKABLE_AREA));
    rcFreeHeightField(heightfield);
    return {GroundBuildStatus::success,
            {bounds, width, depth, static_cast<std::size_t>(triangleCount), walkable, spans}, {}};
}

} // namespace beyond_the_stars
