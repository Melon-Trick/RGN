// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/version.h>

#include <cstdio>
#include <span>

// Compile-only assertions verify transitive C++20 and self-contained public
// metadata through both the build-tree and independently installed package.
constexpr auto versionText = std::span{rgn::version::text};
static_assert(!versionText.empty());
static_assert(versionText.back() == '\0');

int main() {
    return std::puts(rgn::version::text) < 0 ? 1 : 0;
}
