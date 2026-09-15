#pragma once
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>

#include <cstddef>
#include <utility>

namespace beyond_the_stars {
/// Callback-local values; existing engine operations own validation and publication.
class NavigationSurfaceSetup final {
public:
    NavigationSurfaceSetup& settings(SurfaceBuildSettings value) {
        value_ = std::move(value);
        return *this;
    }
    NavigationSurfaceSetup& maximumProjectionDistance(float value) {
        value_.maximumProjectionDistance = value;
        return *this;
    }
    NavigationSurfaceSetup& edgeWeldTolerance(float value) {
        value_.edgeWeldTolerance = value;
        return *this;
    }
    NavigationSurfaceSetup& maximumNormalAngleDegrees(float value) {
        value_.maximumNormalAngleDegrees = value;
        return *this;
    }
    NavigationSurfaceSetup& normalChangeCost(float value) {
        value_.normalChangeCost = value;
        return *this;
    }
    NavigationSurfaceSetup& maximumTriangles(std::size_t value) {
        value_.maximumTriangles = value;
        return *this;
    }
    NavigationSurfaceSetup& maximumEdges(std::size_t value) {
        value_.maximumEdges = value;
        return *this;
    }

private:
    friend class NavigationEngine;
    SurfaceBuildSettings value_{};
};
} // namespace beyond_the_stars
