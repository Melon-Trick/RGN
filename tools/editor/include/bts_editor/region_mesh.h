#pragma once
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstdint>
#include <vector>

namespace bts_editor {
struct RegionTriangle {
    beyond_the_stars::Triangle geometry;
    std::uint32_t region{};
};
/// Copies the actual detail triangles, joining region IDs by native polygon reference.
/// Capture once per build; last-query updates must not rebuild this immutable geometry.
[[nodiscard]] std::vector<RegionTriangle>
captureRegions(const beyond_the_stars::GroundNavigationProvider& provider);
} // namespace bts_editor
