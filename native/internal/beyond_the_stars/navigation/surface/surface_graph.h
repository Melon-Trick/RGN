#pragma once

#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace beyond_the_stars::surface_detail {

inline constexpr std::size_t invalidPatchIndex = std::numeric_limits<std::size_t>::max();

struct SurfacePortal {
    std::size_t patch{};
    /// Local triangle edge, avoiding duplicate endpoint storage per adjacency.
    std::uint8_t edge{};
};

struct SurfacePatch {
    SurfacePatchId id{};
    Triangle triangle{};
    Vec3 center{};
    Vec3 normal{};
    std::vector<SurfacePortal> neighbours;
    bool enabled{true};
};

struct SurfaceGraph {
    std::vector<SurfacePatch> patches;
    SurfaceBuildSettings settings{};
    Aabb bounds{};
    std::size_t edgeCount{};
    std::uint64_t revision{1};
    std::uint64_t source{};
};

struct SurfaceProjection {
    std::size_t patch{invalidPatchIndex};
    Vec3 point{};
    float distanceSquared{std::numeric_limits<float>::infinity()};
};

} // namespace beyond_the_stars::surface_detail
