#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstdint>
#include <vector>

namespace bts_editor {
struct RegionTriangle {
    beyond_the_stars::Triangle geometry;
    std::uint32_t region{};
};
/// Copies region triangles from the common native inspection snapshot.
/// Capture once per build; last-query updates must not rebuild this immutable geometry.
[[nodiscard]] std::vector<RegionTriangle>
captureRegions(const beyond_the_stars::NavigationInspection& inspection);
} // namespace bts_editor
