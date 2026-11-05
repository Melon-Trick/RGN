// Box wire/face topology adapted from former Studio; licenses/LEGACY_MIT_LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <array>

namespace rgn::studio {
// Structural twelve-triangle box, O(1) temporary/storage, no allocation.
// Callback costs excluded. Both scene geometry and body rendering use it.
template <class Emit>
void forBoxTriangle(const Aabb& box, Vec3 origin, Emit emit) {
    const auto a = box.minimum() + origin, b = box.maximum() + origin;
    const std::array<Vec3, 8> p{a,
                                Vec3{b.x, a.y, a.z},
                                Vec3{b.x, b.y, a.z},
                                Vec3{a.x, b.y, a.z},
                                Vec3{a.x, a.y, b.z},
                                Vec3{b.x, a.y, b.z},
                                b,
                                Vec3{a.x, b.y, b.z}};
    constexpr std::array<std::array<int, 3>, 12> faces{{{0, 2, 1},
                                                        {0, 3, 2},
                                                        {4, 5, 6},
                                                        {4, 6, 7},
                                                        {0, 1, 5},
                                                        {0, 5, 4},
                                                        {3, 7, 6},
                                                        {3, 6, 2},
                                                        {0, 4, 7},
                                                        {0, 7, 3},
                                                        {1, 2, 6},
                                                        {1, 6, 5}}};
    for (const auto& f : faces)
        emit(Triangle{p[f[0]], p[f[1]], p[f[2]]});
}
} // namespace rgn::studio
