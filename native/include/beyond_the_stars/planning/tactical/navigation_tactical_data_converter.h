#pragma once

#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>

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

/// Hard work and output budgets for tactical data conversion.
struct TacticalBuildSettings {
    std::size_t maximumEnumeratedVoxels{2'000'000};
    std::size_t maximumRegions{10'000};
    std::size_t maximumVisibilityPairs{2'000'000};
    bool buildVisibility{true};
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
