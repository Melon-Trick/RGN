#pragma once
#include <beyond_the_stars/engine/persistence/navigation_world_archive.h>

#include <functional>

namespace beyond_the_stars {
/// Fluent configuration passed to native operations without a terminal build call.
class WorldArchiveLimitsSetup final {
public:
    WorldArchiveLimitsSetup& maximumArchiveBytes(std::size_t value) {
        value_.maximumArchiveBytes = value;
        return *this;
    }
    WorldArchiveLimitsSetup& maximumChunks(std::size_t value) {
        value_.maximumChunks = value;
        return *this;
    }
    WorldArchiveLimitsSetup& maximumDeltas(std::size_t value) {
        value_.maximumDeltas = value;
        return *this;
    }
    WorldArchiveLimitsSetup& maximumDeltaVoxels(std::size_t value) {
        value_.maximumDeltaVoxels = value;
        return *this;
    }
    WorldArchiveLimitsSetup& chunkLimits(NavigationChunkLimits value) {
        value_.chunkLimits = value;
        return *this;
    }
    [[nodiscard]] NavigationWorldArchiveLimits settings() const {
        return value_;
    }

private:
    NavigationWorldArchiveLimits value_{};
};
/// Configures native settings; the consuming operation performs validation.
[[nodiscard]] inline NavigationWorldArchiveLimits
worldArchiveLimits(const std::function<void(WorldArchiveLimitsSetup&)>& configure = {}) {
    WorldArchiveLimitsSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
