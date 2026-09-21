#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Named world region and the voxel-build resolution assigned to it.
struct NavigationResolutionRegion {
    Aabb bounds{};
    VolumeBuildSettings settings{};
    std::string name;

    [[nodiscard]] bool valid() const noexcept;
};

/// Outcome of a variable-resolution world build.
enum class NavigationResolutionBuildStatus {
    success,
    invalidRegion,
    overlappingRegions,
    regionBudgetExceeded,
    buildFailed,
};

/// Global admission and stitching rules for variable-resolution regions.
struct NavigationResolutionBuildSettings {
    std::size_t maximumRegions{
        static_cast<std::size_t>(configuration::defaults::volume::resolution::maximumRegions)};
    float maximumConnectionGap{configuration::defaults::volume::resolution::maximumConnectionGap};
    bool rejectOverlaps{true};

    [[nodiscard]] bool valid() const noexcept;
};

/// Variable-resolution build outcome and diagnostic summary.
struct NavigationResolutionBuildResult {
    NavigationResolutionBuildStatus status{NavigationResolutionBuildStatus::invalidRegion};
    std::size_t builtRegions{};
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == NavigationResolutionBuildStatus::success;
    }
};

/// Builds and queries a stitched set of volumes with per-region resolution.
class NavigationResolutionSystem final {
public:
    NavigationResolutionSystem();
    ~NavigationResolutionSystem();
    NavigationResolutionSystem(NavigationResolutionSystem&&) noexcept;
    NavigationResolutionSystem& operator=(NavigationResolutionSystem&&) noexcept;
    NavigationResolutionSystem(const NavigationResolutionSystem&) = delete;
    NavigationResolutionSystem& operator=(const NavigationResolutionSystem&) = delete;

    [[nodiscard]] NavigationResolutionBuildResult
    build(const GeometryProvider& geometry,
          std::span<const NavigationResolutionRegion> regions,
          NavigationResolutionBuildSettings settings = {});
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const;
    [[nodiscard]] std::shared_ptr<const Volume> volumeAt(Vec3 point) const;
    [[nodiscard]] std::vector<std::shared_ptr<const Volume>> volumes() const;
    [[nodiscard]] std::vector<NavigationResolutionRegion> regions() const;
    [[nodiscard]] std::uint64_t generation() const noexcept;
    void clear();

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
