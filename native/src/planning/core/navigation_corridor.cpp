#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>

namespace beyond_the_stars {
namespace {

bool validCellRange(const NavigationCorridorSnapshot& data,
                    std::span<const NavigationCorridorCell> selected) noexcept {
    if (!data.domain.valid() || data.source == 0 || selected.empty()
        || !std::isfinite(data.bakedAgentRadius) || data.bakedAgentRadius < 0.0F
        || !std::isfinite(data.bakedAgentHeight) || data.bakedAgentHeight < 0.0F
        || !std::isfinite(data.bakedVerticalResolution) || data.bakedVerticalResolution < 0.0F
        || (data.geometry != NavigationCorridorGeometry::surface
            && data.geometry != NavigationCorridorGeometry::volume))
        return false;
    std::size_t nextVertex = selected.front().firstVertex;
    std::size_t nextTriangle = selected.front().firstTriangle;
    for (const auto& cell : selected) {
        if (cell.firstVertex != nextVertex || cell.firstTriangle != nextTriangle)
            return false;
        if (cell.reference == 0 || cell.firstVertex > data.vertices.size()
            || cell.vertexCount > data.vertices.size() - cell.firstVertex
            || cell.boundaryVertexCount > cell.vertexCount
            || cell.firstTriangle > data.triangles.size()
            || cell.triangleCount > data.triangles.size() - cell.firstTriangle)
            return false;
        if (cell.transition ? (cell.boundaryVertexCount != 2 || cell.triangleCount != 0)
                            : (cell.boundaryVertexCount < 3 || cell.triangleCount == 0))
            return false;
        if (!cell.transition && data.geometry == NavigationCorridorGeometry::volume
            && (cell.boundaryVertexCount < 4 || cell.triangleCount < 4))
            return false;
        for (std::size_t index = 0; index < cell.vertexCount; ++index)
            if (!data.vertices[cell.firstVertex + index].finite())
                return false;
        for (std::size_t index = 0; index < cell.triangleCount; ++index)
            for (const auto vertex : data.triangles[cell.firstTriangle + index])
                if (vertex < cell.firstVertex || vertex - cell.firstVertex >= cell.vertexCount)
                    return false;
        nextVertex += cell.vertexCount;
        nextTriangle += cell.triangleCount;
    }
    return true;
}

} // namespace

std::span<const NavigationCorridorCell> NavigationCorridorView::cells() const noexcept {
    if (!snapshot || firstCell > snapshot->cells.size())
        return {};
    const auto count = cellCount == allCells ? snapshot->cells.size() - firstCell : cellCount;
    if (count > snapshot->cells.size() - firstCell)
        return {};
    return std::span(snapshot->cells).subspan(firstCell, count);
}

bool NavigationCorridorView::valid() const noexcept {
    return snapshot && validCellRange(*snapshot, cells());
}

std::size_t NavigationCorridorView::firstVertex() const noexcept {
    const auto selected = cells();
    return selected.empty() ? 0 : selected.front().firstVertex;
}

std::size_t NavigationCorridorView::firstTriangle() const noexcept {
    const auto selected = cells();
    return selected.empty() ? 0 : selected.front().firstTriangle;
}

std::span<const Vec3> NavigationCorridorView::vertices() const noexcept {
    const auto selected = cells();
    if (selected.empty())
        return {};
    const auto& last = selected.back();
    if (last.firstVertex > snapshot->vertices.size()
        || last.vertexCount > snapshot->vertices.size() - last.firstVertex)
        return {};
    const auto end = last.firstVertex + last.vertexCount;
    const auto first = selected.front().firstVertex;
    return first <= end ? std::span(snapshot->vertices).subspan(first, end - first)
                        : std::span<const Vec3>{};
}

std::span<const std::array<std::size_t, 3>> NavigationCorridorView::triangles() const noexcept {
    const auto selected = cells();
    if (selected.empty())
        return {};
    const auto& last = selected.back();
    if (last.firstTriangle > snapshot->triangles.size()
        || last.triangleCount > snapshot->triangles.size() - last.firstTriangle)
        return {};
    const auto end = last.firstTriangle + last.triangleCount;
    const auto first = selected.front().firstTriangle;
    return first <= end ? std::span(snapshot->triangles).subspan(first, end - first)
                        : std::span<const std::array<std::size_t, 3>>{};
}

bool NavigationCorridorSnapshot::valid() const noexcept {
    if (!validCellRange(*this, cells) || cells.front().firstVertex != 0
        || cells.front().firstTriangle != 0)
        return false;
    const auto& last = cells.back();
    return last.firstVertex + last.vertexCount == vertices.size()
           && last.firstTriangle + last.triangleCount == triangles.size();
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
