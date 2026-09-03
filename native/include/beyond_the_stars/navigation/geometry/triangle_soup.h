#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>

#include <utility>
#include <vector>

namespace beyond_the_stars {

/// Owning in-memory GeometryProvider for importers, tests and procedural worlds.
class TriangleSoup final : public GeometryProvider {
public:
    /// Constructs an empty soup.
    TriangleSoup() = default;
    /// Takes ownership of an existing triangle array without copying it.
    explicit TriangleSoup(std::vector<Triangle> triangles) : triangles_(std::move(triangles)) {}

    /// Appends one triangle copy. Existing references returned by triangles() may be invalidated.
    void add(const Triangle& triangle) {
        triangles_.push_back(triangle);
    }
    /// Returns owned storage, valid until the next mutation or this object's destruction.
    [[nodiscard]] const std::vector<Triangle>& triangles() const noexcept {
        return triangles_;
    }
    /// Visits triangles in insertion order.
    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override;
    [[nodiscard]] std::span<const Triangle> contiguousTriangles() const noexcept override {
        return std::span<const Triangle>(triangles_);
    }

private:
    std::vector<Triangle> triangles_;
};

} // namespace beyond_the_stars
