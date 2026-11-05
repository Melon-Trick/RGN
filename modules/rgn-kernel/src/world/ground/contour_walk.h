// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "Recast.h"
#include "RecastAlloc.h"
#include "recast_context.h"

namespace rgn::ground_detail {
// A valid grid boundary walk closes on its initial oriented state. With S
// compact spans and four cardinal directions there are at most 4*S states.
// Exhausting that structural bound signals inconsistent topology, never a
// successfully truncated contour. O(S) worst-case transitions, O(1) retained
// guard memory; emission/allocation costs are separate. The caller's loop
// checkpoints charge public work credits, independently of this invariant.
class ContourWalkBound {
public:
    explicit ContourWalkBound(int spans) {
        if (spans <= 0)
            throw BackendStop::invalidTopology;
        constexpr std::uint64_t cardinalDirections = 4;
        remaining_ = static_cast<std::uint64_t>(spans) * cardinalDirections;
    }
    void step() {
        if (!remaining_)
            throw BackendStop::invalidTopology;
        --remaining_;
    }

private:
    std::uint64_t remaining_{};
};
} // namespace rgn::ground_detail

namespace rgn::ground_backend {
// Private, borrowed compact topology and unpublished output. Connection indices
// must reference valid spans in adjacent cells; seed coordinates/span/direction
// must be in range, and a polygon seed has a nonzero four-bit boundary mask.
// Called inside the explicit backend scope;
// callers discard output after refusal. No runtime IO or host callback.
void tracePolygonContour(int x,
                         int z,
                         int span,
                         const rcCompactHeightfield&,
                         unsigned char* boundaryFlags,
                         rcIntArray& points);
void traceRegionContour(int x,
                        int z,
                        int span,
                        int direction,
                        rcCompactHeightfield&,
                        const unsigned short* regions,
                        rcIntArray& neighbors);
} // namespace rgn::ground_backend
