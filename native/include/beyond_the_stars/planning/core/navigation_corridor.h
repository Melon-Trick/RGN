#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {

/// Surface triangles support motion on a sheet; volume triangles bound free-space cells.
/// Neither representation alone certifies clearance for a moving body.
enum class NavigationCorridorGeometry : std::uint32_t {
    surface,
    volume
};

/// A cell in query order. Boundary vertices precede additional detail vertices in its range.
/// Surface boundaries are polygon rings; volume boundaries are vertices of closed polyhedra.
/// Voxel boxes use XYZ-bit corner order. Their edges are not the consecutive vertex pairs.
/// Transition cells are explicit discontinuities and must never be fitted as walkable surfaces.
struct NavigationCorridorCell {
    std::uint64_t reference{};
    std::size_t firstVertex{};
    std::size_t boundaryVertexCount{};
    std::size_t vertexCount{};
    std::size_t firstTriangle{};
    std::size_t triangleCount{};
    bool transition{};
};

/// Query-owned topology, independent of mutable debug traces and provider lifetime.
/// Only selected cells and their detailed surface are copied, not the entire navigation mesh.
/// References are scoped to (source, revision), not persistent archive identifiers.
/// Producers finish construction before publishing shared_ptr<const NavigationCorridorSnapshot>.
/// This is geometric evidence, NOT by itself a swept-agent collision certificate.
/// Storage is O(selected vertices + triangles + cells), bounded by the provider's corridor budget
/// and its per-cell detail representation. Copies of a Path share the immutable payload.
struct NavigationCorridorSnapshot {
    NavDomain domain;
    std::uint64_t source{};
    std::vector<Vec3> vertices;
    std::vector<std::array<std::size_t, 3>> triangles;
    std::vector<NavigationCorridorCell> cells;
    /// Dimensions already accounted for by the Ground bake. Zero height means unknown.
    float bakedAgentRadius{};
    float bakedAgentHeight{};
    /// Vertical raster resolution. Zero denotes an exact/synthetic surface with no raster band.
    float bakedVerticalResolution{};
    NavigationCorridorGeometry geometry{NavigationCorridorGeometry::surface};
    /// Generation of the source used by the query. Immutable builds may leave this zero.
    std::uint64_t revision{};
    /// Coordinate-frame provenance; zero denotes untransformed provider coordinates.
    NavigationReferenceFrameId referenceFrame{};
    std::uint64_t frameRevision{};

    /// Checks finite data and range/index structure, not geometric coverage or agent clearance.
    [[nodiscard]] bool valid() const noexcept;
    /// Payload capacities and object size; excludes allocator/control-block metadata.
    [[nodiscard]] std::size_t storageBytes() const noexcept;
};

/// Bounded view over a contiguous sequence of query cells, sharing immutable snapshot storage.
/// Indices in cells/triangles remain snapshot-global; ABI readers explicitly rebase their copies.
/// Selecting cells never copies geometry. allCells selects the remaining cells after firstCell.
struct NavigationCorridorView {
    static constexpr std::size_t allCells = std::numeric_limits<std::size_t>::max();
    std::shared_ptr<const NavigationCorridorSnapshot> snapshot;
    std::size_t firstCell{};
    std::size_t cellCount{allCells};

    /// Validates header and selected geometry in O(selected size), not the unrelated cells.
    /// The range must be nonempty. This does not certify geometric coverage.
    [[nodiscard]] bool valid() const noexcept;
    /// Bounded buffer views; malformed ranges return empty spans without out-of-bounds access.
    [[nodiscard]] std::span<const NavigationCorridorCell> cells() const noexcept;
    [[nodiscard]] std::span<const Vec3> vertices() const noexcept;
    [[nodiscard]] std::span<const std::array<std::size_t, 3>> triangles() const noexcept;
    [[nodiscard]] std::size_t firstVertex() const noexcept;
    [[nodiscard]] std::size_t firstTriangle() const noexcept;
};

/// Inclusive point range backed by an immutable cell view; connectors have no inferred coverage.
struct NavigationCorridorSpan {
    std::size_t firstPathPoint{};
    std::size_t lastPathPoint{};
    NavigationCorridorView geometry;

    NavigationCorridorSpan() = default;
    NavigationCorridorSpan(std::size_t first,
                           std::size_t last,
                           std::shared_ptr<const NavigationCorridorSnapshot> snapshot)
        : NavigationCorridorSpan(first, last, NavigationCorridorView{std::move(snapshot)}) {}
    NavigationCorridorSpan(std::size_t first, std::size_t last, NavigationCorridorView view)
        : firstPathPoint(first), lastPathPoint(last), geometry(std::move(view)) {}
};

} // namespace beyond_the_stars
