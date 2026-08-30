#pragma once

#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace beyond_the_stars {

struct TacticalRegion {
    std::uint32_t id{};
    Aabb bounds{};
    Vec3 center{};
    std::size_t voxelCount{};
    std::vector<std::uint32_t> adjacent;
    std::vector<std::uint32_t> visible;
};

struct TacticalBuildSettings {
    std::size_t maximumEnumeratedVoxels{2'000'000};
    std::size_t maximumRegions{10'000};
    std::size_t maximumVisibilityPairs{2'000'000};
    bool buildVisibility{true};
};

enum class TacticalBuildStatus {
    success,
    invalidSettings,
    budgetExceeded,
    staleVolume
};

struct TacticalData {
    VolumeId volume{};
    std::uint64_t volumeRevision{};
    std::vector<TacticalRegion> regions;
};

struct TacticalBuildResult {
    TacticalBuildStatus status{TacticalBuildStatus::invalidSettings};
    TacticalData data;
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == TacticalBuildStatus::success;
    }
};

class NavigationTacticalDataConverter final {
public:
    [[nodiscard]] TacticalBuildResult build(const Volume& volume,
                                            const TacticalBuildSettings& settings = {}) const;
};

} // namespace beyond_the_stars
