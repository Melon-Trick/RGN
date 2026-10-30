#pragma once
#include <rgn/world/geometry/triangle_soup.h>
namespace rgn::test {
inline rgn::TriangleSoup makeFloorWallCeiling() {
    using rgn::Triangle;
    return rgn::TriangleSoup({
        Triangle{{0.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 0.0F}},
        Triangle{{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 0.0F}, {0.0F, 2.0F, 0.0F}},
        Triangle{{0.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}, {0.0F, 2.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 2.0F}, {2.0F, 2.0F, 2.0F}, {2.0F, 0.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 2.0F}, {2.0F, 0.0F, 2.0F}, {0.0F, 0.0F, 2.0F}},
    });
}
} // namespace rgn::test
