//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include <cstdint>
#include <limits>

#include "ground_builder.h"
#include "ground_builder_assertions.h"
#include "ground_builder_erosion.h"

bool rgnGroundBuildErodeWalkableArea(rgnGroundBuildContext* context,
                                     const int erosionRadius,
                                     rgnGroundBuildCompactHeightfield& compactHeightfield) {
    rgnGroundBuildAssert(context != nullptr);
    rgnGroundBuildScopedTimer timer(context, RGN_GROUND_BUILD_TIMER_ERODE_AREA);
    if (erosionRadius < 0 || compactHeightfield.spanCount < 0)
        return false;
    // The private builder and C ABI use 32-bit int. Widen BEFORE doubling; even INT_MAX
    // is representable. O(1) representation selection never changes the requested radius.
    static_assert(std::numeric_limits<int>::digits <= 31);
    const auto threshold = static_cast<std::uint64_t>(erosionRadius) * 2U;
    using rgnGroundBuildErosion::erode;
    if (threshold <= std::numeric_limits<std::uint8_t>::max())
        return erode(context, static_cast<std::uint8_t>(threshold), compactHeightfield);
    if (threshold <= std::numeric_limits<std::uint16_t>::max())
        return erode(context, static_cast<std::uint16_t>(threshold), compactHeightfield);
    return erode(context, static_cast<std::uint32_t>(threshold), compactHeightfield);
}
