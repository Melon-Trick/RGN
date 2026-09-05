#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace beyond_the_stars {

/// A cell in query order. Boundary vertices precede additional detail vertices in its range.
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
/// References are scoped to source, a process-local build identity, not a persistent archive ID.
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

    /// Checks finite data and range/index structure, not geometric coverage or agent clearance.
    [[nodiscard]] bool valid() const noexcept;
    /// Payload capacities and object size; excludes allocator/control-block metadata.
    [[nodiscard]] std::size_t storageBytes() const noexcept;
};

/// Inclusive point range backed by one immutable corridor; connectors have no inferred coverage.
struct NavigationCorridorSpan {
    std::size_t firstPathPoint{};
    std::size_t lastPathPoint{};
    std::shared_ptr<const NavigationCorridorSnapshot> snapshot;
};

} // namespace beyond_the_stars
