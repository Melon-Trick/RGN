#pragma once
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_setup.h>

#include <functional>
namespace beyond_the_stars {
/// Fluent Surface residency configuration; the runtime validates the resulting policy.
class SurfaceStreamingSetup final {
public:
    SurfaceStreamingSetup& maximumLoadedTiles(std::size_t value) {
        value_.maximumLoadedTiles = value;
        return *this;
    }
    SurfaceStreamingSetup& memoryBudgetBytes(std::size_t value) {
        value_.memoryBudgetBytes = value;
        return *this;
    }
    SurfaceStreamingSetup&
    transitions(const std::function<void(TransitionGenerationSetup&)>& configure) {
        TransitionGenerationSetup setup(value_.transitions);
        if (configure)
            configure(setup);
        value_.transitions = setup.settings();
        return *this;
    }
    [[nodiscard]] SurfaceNavigationRuntimeSettings settings() const {
        return value_;
    }

private:
    SurfaceNavigationRuntimeSettings value_{};
};
/// Configures residency without a terminal builder method.
[[nodiscard]] inline SurfaceNavigationRuntimeSettings
surfaceStreamingSettings(const std::function<void(SurfaceStreamingSetup&)>& configure = {}) {
    SurfaceStreamingSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
