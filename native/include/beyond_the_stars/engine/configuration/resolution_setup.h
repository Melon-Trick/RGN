#pragma once
#include <beyond_the_stars/engine/configuration/navigation_volume_setup.h>
#include <beyond_the_stars/engine/streaming/navigation_resolution_system.h>

#include <functional>
namespace beyond_the_stars {
class ResolutionSetup final {
public:
    ResolutionSetup& maximumRegions(std::size_t value) {
        value_.maximumRegions = value;
        return *this;
    }
    ResolutionSetup& maximumConnectionGap(float value) {
        value_.maximumConnectionGap = value;
        return *this;
    }
    ResolutionSetup& rejectOverlaps(bool value) {
        value_.rejectOverlaps = value;
        return *this;
    }
    [[nodiscard]] NavigationResolutionBuildSettings settings() const {
        return value_;
    }

private:
    NavigationResolutionBuildSettings value_{};
};
[[nodiscard]] inline NavigationResolutionBuildSettings
resolutionSettings(const std::function<void(ResolutionSetup&)>& configure = {}) {
    ResolutionSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
/// Configures a region using the existing volume builder, with no terminal build call.
[[nodiscard]] inline NavigationResolutionRegion
resolutionRegion(std::string name,
                 Aabb bounds,
                 const std::function<void(NavigationVolumeSetup&)>& configure = {}) {
    NavigationVolumeSetup setup;
    if (configure)
        configure(setup);
    return {bounds, setup.settings(), std::move(name)};
}
} // namespace beyond_the_stars
