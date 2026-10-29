#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <vector>
namespace rgn::test_lab {
struct StaticBoxSettings {
    Vec3 center{};
    Vec3 halfExtents{1.0F, 1.0F, 1.0F};
    Vec3 rotationDegrees{};

    // Requires finite scalar inputs and finite transformed vertices.
    [[nodiscard]] bool valid() const noexcept;
};

/// Append a valid box, preserving winding and vertex order; invalid input is ignored.
void appendBoxGeometry(std::vector<Triangle>& triangles, const StaticBoxSettings& box);
namespace geometry_detail {
/// Admitted box only; accumulate terrain height bounds while appending its triangles.
void addBox(std::vector<Triangle>& triangles,
            const StaticBoxSettings& box,
            float& minimumHeight,
            float& maximumHeight);
} // namespace geometry_detail
} // namespace rgn::test_lab
