// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn {
// Closed sphere for the trajectory's reference point, in the source's
// coordinates and length units. The host owns the boundary under that
// revision and applies it to planned, realized and fallback trajectories.
struct MovementAnchorBoundary {
    Vec3 center;
    double radius;
    std::size_t maximumSubdivision;
    SourceRevision source;
};

// Uses the trajectory's whole-interval enclosure contract. An outside
// sample refuses range. Unresolved inclusion refuses coverage. Zero
// duration is valid for a hold. Work and scratch belong to the caller,
// as does translation of callback or allocation exceptions.
[[nodiscard]] MovementBodyCheck checkAnchorBoundary(const MovementAnchorBoundary&,
                                                    SourceRevision,
                                                    MovementTrajectory&,
                                                    WorkContext&);
} // namespace rgn
