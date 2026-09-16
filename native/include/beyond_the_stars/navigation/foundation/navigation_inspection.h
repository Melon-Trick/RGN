#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace beyond_the_stars {

/// Semantic layers, independent of a renderer and of the storage used by a domain.
enum class InspectionLayer : std::uint32_t {
    occupiedCells = 1U << 0U,
    surface = 1U << 1U,
    regions = 1U << 2U,
    partitions = 1U << 3U,
    links = 1U << 4U,
};
using InspectionLayers = std::uint32_t;
[[nodiscard]] constexpr InspectionLayers inspectionLayer(InspectionLayer layer) noexcept {
    return static_cast<InspectionLayers>(layer);
}
inline constexpr InspectionLayers allInspectionLayers = (1U << 5U) - 1U;

/// World-space geometry. Boxes use eight corners in xyz-bit order; other kinds use 1..3 points.
enum class InspectionPrimitiveKind : std::uint32_t {
    point,
    line,
    triangle,
    box
};
[[nodiscard]] constexpr std::size_t inspectionPointCount(InspectionPrimitiveKind kind) noexcept {
    switch (kind) {
        case InspectionPrimitiveKind::point:
            return 1;
        case InspectionPrimitiveKind::line:
            return 2;
        case InspectionPrimitiveKind::triangle:
            return 3;
        case InspectionPrimitiveKind::box:
            return 8;
    }
    return 0;
}
struct InspectionPrimitive {
    InspectionPrimitiveKind kind{};
    InspectionLayer layer{InspectionLayer::surface};
    std::array<Vec3, 8> points{};
    /// Identity scoped to snapshot source, never a persistent world identifier.
    std::uint64_t reference{};
    std::uint32_t region{};
    /// Source is per primitive so aggregation preserves identities from distinct providers.
    std::uint64_t source{};
};

/// Zero capacity queries availability without materializing geometry.
struct InspectionSettings {
    InspectionLayers layers{allInspectionLayers};
    std::size_t maximumPrimitives{configuration::defaults::inspection::capture::maximumPrimitives};
    /// Bounds native items visited, including items that emit no primitive. Zero admits no work.
    std::size_t maximumWorkItems{configuration::defaults::inspection::capture::maximumWorkItems};
    /// Temporary dynamic storage only; output is bounded separately by maximumPrimitives.
    std::size_t maximumScratchBytes{
        configuration::defaults::inspection::capture::maximumScratchBytes};
    [[nodiscard]] bool valid() const noexcept {
        return (layers & ~allInspectionLayers) == 0;
    }
    InspectionSettings& include(InspectionLayers value) noexcept {
        layers = value;
        return *this;
    }
    InspectionSettings& capacity(std::size_t value) noexcept {
        maximumPrimitives = value;
        return *this;
    }
    InspectionSettings& work(std::size_t value) noexcept {
        maximumWorkItems = value;
        return *this;
    }
    InspectionSettings& scratch(std::size_t value) noexcept {
        maximumScratchBytes = value;
        return *this;
    }
};

enum class InspectionStatus : std::uint32_t {
    success,
    invalidRequest,
    unavailable,
    budgetExceeded
};

/// Owned rendering evidence. No callbacks or pointers into live provider storage.
/// A supported layer can be empty. Missing retained data and capacity truncation are explicit.
/// This snapshot is not a collision or path-validity certificate.
struct NavigationInspection {
    InspectionStatus status{InspectionStatus::unavailable};
    NavDomain domain;
    std::uint64_t source{};
    std::uint64_t revision{};
    std::uint64_t referenceFrame{};
    std::uint64_t frameRevision{};
    InspectionLayers supported{};
    InspectionLayers available{};
    InspectionLayers truncated{};
    std::vector<InspectionPrimitive> primitives;
    std::size_t workItems{};
};

} // namespace beyond_the_stars
