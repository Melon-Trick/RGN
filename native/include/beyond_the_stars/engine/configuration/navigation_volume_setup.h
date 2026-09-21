#pragma once
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <cstdint>
#include <utility>

namespace beyond_the_stars {
/// Callback-local values; existing engine operations own validation and publication.
class NavigationVolumeSetup final {
public:
    NavigationVolumeSetup& settings(VolumeBuildSettings value) {
        value_ = std::move(value);
        return *this;
    }
    NavigationVolumeSetup& voxelSize(float value) {
        value_.voxelSize = value;
        return *this;
    }
    NavigationVolumeSetup& obstaclePadding(float value) {
        value_.obstaclePadding = value;
        return *this;
    }
    NavigationVolumeSetup& maximumVoxels(std::uint64_t value) {
        value_.maximumVoxelCount = value;
        return *this;
    }
    NavigationVolumeSetup& maximumDistanceFieldVoxels(std::uint64_t value) {
        value_.maximumPropagatedDistanceFieldVoxelCount = value;
        return *this;
    }
    NavigationVolumeSetup& maximumPropagatedDistance(float value) {
        value_.maximumPropagatedDistance = value;
        return *this;
    }

    [[nodiscard]] VolumeBuildSettings settings() const {
        return value_;
    }

private:
    friend class NavigationEngine;
    VolumeBuildSettings value_{};
};
} // namespace beyond_the_stars
