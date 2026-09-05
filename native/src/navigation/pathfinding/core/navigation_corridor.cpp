#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>

#include <cmath>
#include <cstddef>
#include <limits>

namespace beyond_the_stars {

bool NavigationCorridorSnapshot::valid() const noexcept {
    if (!domain.valid() || source == 0 || cells.empty() || !std::isfinite(bakedAgentRadius)
        || bakedAgentRadius < 0.0F || !std::isfinite(bakedAgentHeight) || bakedAgentHeight < 0.0F
        || !std::isfinite(bakedVerticalResolution) || bakedVerticalResolution < 0.0F)
        return false;
    for (const auto point : vertices)
        if (!point.finite())
            return false;
    std::size_t nextVertex{};
    std::size_t nextTriangle{};
    for (const auto& cell : cells) {
        if (cell.firstVertex != nextVertex || cell.firstTriangle != nextTriangle)
            return false;
        if (cell.reference == 0 || cell.firstVertex > vertices.size()
            || cell.vertexCount > vertices.size() - cell.firstVertex
            || cell.boundaryVertexCount > cell.vertexCount || cell.firstTriangle > triangles.size()
            || cell.triangleCount > triangles.size() - cell.firstTriangle)
            return false;
        if (cell.transition ? (cell.boundaryVertexCount != 2 || cell.triangleCount != 0)
                            : (cell.boundaryVertexCount < 3 || cell.triangleCount == 0))
            return false;
        for (std::size_t index = 0; index < cell.triangleCount; ++index)
            for (const auto vertex : triangles[cell.firstTriangle + index])
                if (vertex < cell.firstVertex || vertex - cell.firstVertex >= cell.vertexCount)
                    return false;
        nextVertex += cell.vertexCount;
        nextTriangle += cell.triangleCount;
    }
    return nextVertex == vertices.size() && nextTriangle == triangles.size();
}

std::size_t NavigationCorridorSnapshot::storageBytes() const noexcept {
    std::size_t bytes = sizeof(*this);
    const auto add = [&](std::size_t count, std::size_t size) {
        constexpr auto maximum = std::numeric_limits<std::size_t>::max();
        bytes = count > (maximum - bytes) / size ? maximum : bytes + count * size;
    };
    add(vertices.capacity(), sizeof(decltype(vertices)::value_type));
    add(triangles.capacity(), sizeof(decltype(triangles)::value_type));
    add(cells.capacity(), sizeof(decltype(cells)::value_type));
    return bytes;
}

} // namespace beyond_the_stars
