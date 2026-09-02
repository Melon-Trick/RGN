#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars {

class Volume;

/// Clearance, projection and deterministic sampling budgets for spatial queries.
struct NavigationSpatialQuerySettings {
    float agentRadius{};
    float maximumProjectionDistance{
        configuration::defaults::volume::query::maximumProjectionDistance};
    std::size_t maximumVisitedVoxels{
        static_cast<std::size_t>(configuration::defaults::volume::query::maximumVisitedVoxels)};
    std::size_t randomAttemptBudget{
        static_cast<std::size_t>(configuration::defaults::volume::query::randomAttemptBudget)};
    std::uint64_t randomSeed{0x4254534E41565155ULL};

    [[nodiscard]] bool valid() const noexcept;
};

/// Closest navigable position and its source voxel.
struct NavigationProjection {
    Vec3 position{};
    Int3 voxel{};
    float distance{};
};

/// Stateless projection, occupancy and sampling operations on a volume snapshot.
class NavigationSpatialQuery final {
public:
    /// Tests point occupancy and clearance for @p agentRadius.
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
