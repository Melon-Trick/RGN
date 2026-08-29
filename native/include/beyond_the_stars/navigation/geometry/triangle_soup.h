#pragma once

#include <beyond_the_stars/navigation/geometry/geometry_provider.h>

#include <utility>
#include <vector>

namespace beyond_the_stars {

class TriangleSoup final : public GeometryProvider {
public:
    TriangleSoup() = default;
    explicit TriangleSoup(std::vector<Triangle> triangles)
        : triangles_(std::move(triangles)) {}

    void add(Triangle triangle) { triangles_.push_back(triangle); }
    [[nodiscard]] const std::vector<Triangle>& triangles() const noexcept {
        return triangles_;
    }
    void forEachTriangle(
        const std::function<void(const Triangle&)>& visitor) const override;

private:
    std::vector<Triangle> triangles_;
};

} // namespace beyond_the_stars
