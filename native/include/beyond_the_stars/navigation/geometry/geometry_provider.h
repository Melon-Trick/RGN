#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <functional>

namespace beyond_the_stars {

/// Pull-based, engine-neutral source of triangle geometry for navigation builds.
///
/// Implementations may stream or generate triangles during the call; the visitor and referenced
/// Triangle values are borrowed only for each invocation. Providers must not retain the visitor.
class GeometryProvider {
public:
    GeometryProvider() = default;
    GeometryProvider(const GeometryProvider&) = default;
    GeometryProvider& operator=(const GeometryProvider&) = default;
    GeometryProvider(GeometryProvider&&) = default;
    GeometryProvider& operator=(GeometryProvider&&) = default;
    /// Enables destruction through the interface.
    virtual ~GeometryProvider() = default;
    /// Invokes @p visitor once for every triangle exposed by this provider.
    /// @note Thread-safety and geometry snapshot consistency are implementation responsibilities.
    virtual void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const = 0;
};

} // namespace beyond_the_stars
