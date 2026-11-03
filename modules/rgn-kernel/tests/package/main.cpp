// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/version.h>
#include <rgn/world/geometry.h>

#include <cstdio>
#include <span>

// Compile-only assertions verify transitive C++20 and self-contained public
// metadata through both the build-tree and independently installed package.
constexpr auto versionText = std::span{rgn::version::text};
static_assert(!versionText.empty());
static_assert(versionText.back() == '\0');

int main() {
    const auto bounds = rgn::Aabb::fromCorners({-1, -2, -3}, {1, 2, 3});
    if (!bounds || bounds->center() != rgn::Vec3{}
        || rgn::Vec3{3, 4, 0}.length() != 5) return 2;
    return std::puts(rgn::version::text) < 0 ? 1 : 0;
}
