#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars {

class Volume;

struct NavigationSpatialQuerySettings {
    float agentRadius{};
    float maximumProjectionDistance{10.0F};
    std::size_t maximumVisitedVoxels{100'000};
    std::size_t randomAttemptBudget{4'096};
    std::uint64_t randomSeed{0x4254534E41565155ULL};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationProjection {
    Vec3 position{};
    Int3 voxel{};
    float distance{};
};

class NavigationSpatialQuery final {
public:
    [[nodiscard]] static bool navigable(const Volume& volume, Vec3 point, float agentRadius = 0.0F);
    [[nodiscard]] static std::optional<NavigationProjection>
    project(const Volume& volume, Vec3 point, const NavigationSpatialQuerySettings& settings = {});
    [[nodiscard]] static std::vector<std::optional<NavigationProjection>>
    projectBatch(const Volume& volume,
                 std::span<const Vec3> points,
                 const NavigationSpatialQuerySettings& settings = {});
    [[nodiscard]] static std::vector<bool>
    navigableBatch(const Volume& volume, std::span<const Vec3> points, float agentRadius = 0.0F);
    [[nodiscard]] static std::vector<Vec3>
    randomNavigable(const Volume& volume,
                    Aabb region,
                    std::size_t count,
                    const NavigationSpatialQuerySettings& settings = {});
};

} // namespace beyond_the_stars
