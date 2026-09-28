#pragma once
#include <beyond_the_stars/world/geometry/triangle_soup.h>
namespace beyond_the_stars::test {
inline beyond_the_stars::TriangleSoup makeFloorWallCeiling() {
    using beyond_the_stars::Triangle;
    return beyond_the_stars::TriangleSoup({
        Triangle{{0.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 0.0F}},
        Triangle{{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 0.0F}, {0.0F, 2.0F, 0.0F}},
        Triangle{{0.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}, {0.0F, 2.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 2.0F}, {2.0F, 2.0F, 2.0F}, {2.0F, 0.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 2.0F}, {2.0F, 0.0F, 2.0F}, {0.0F, 0.0F, 2.0F}},
    });
}
} // namespace beyond_the_stars::test
