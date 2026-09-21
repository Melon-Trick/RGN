#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Connected navigable region and its adjacency/visibility sets.
struct TacticalRegion {
    std::uint32_t id{};
    Aabb bounds{};
    Vec3 center{};
    std::size_t voxelCount{};
    std::vector<std::uint32_t> adjacent;
    std::vector<std::uint32_t> visible;
};

/// Enumeration/visibility work limits and retained-region output limit.
/// maximumRegions is applied after decomposition; it does not bound construction scratch.
struct TacticalBuildSettings {
    std::size_t maximumEnumeratedVoxels{
        configuration::defaults::planning::tactical::maximumEnumeratedVoxels};
    std::size_t maximumRegions{configuration::defaults::planning::tactical::maximumRegions};
    std::size_t maximumVisibilityPairs{
        configuration::defaults::planning::tactical::maximumVisibilityPairs};
    bool buildVisibility{configuration::defaults::planning::tactical::buildVisibility};
};

/// Outcome of converting a volume generation into tactical regions.
enum class TacticalBuildStatus {
    success,
    invalidSettings,
    budgetExceeded,
    staleVolume
};

/// Tactical graph tied to one exact volume revision.
struct TacticalData {
    VolumeId volume{};
    std::uint64_t volumeRevision{};
    std::vector<TacticalRegion> regions;
};

/// Tactical data or a diagnostic build failure.
struct TacticalBuildResult {
    TacticalBuildStatus status{TacticalBuildStatus::invalidSettings};
    TacticalData data;
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == TacticalBuildStatus::success;
    }
};

/// Deterministic bounded converter from voxels to tactical regions and visibility.
class NavigationTacticalDataConverter final {
public:
    /// Builds tactical data without modifying @p volume.
    [[nodiscard]] TacticalBuildResult build(const Volume& volume,
                                            const TacticalBuildSettings& settings = {}) const;
};

} // namespace beyond_the_stars
