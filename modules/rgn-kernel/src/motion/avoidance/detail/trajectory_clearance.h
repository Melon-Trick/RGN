// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn {
class MovementEngagement;
class MovementContingency;
class MovementContingencyWindow;
}
namespace rgn::avoidance_detail {
struct SweptPeer {
    Vec3 center;
    double minimumDistance;
    const MovementEngagement* engagement{};
    const MovementContingency* contingency{};
    MovementTrajectory* trajectory{};
    const MovementContingencyWindow* window{};
};
// Closed time intervals and an isotropic peer displacement bound of speed*t.
// Returns unsupported if separation cannot be proved within the subdivisions.
// The caller supplies verified root bounds and finite positive distances.
MovementStatus verifySweptClearance(MovementTrajectory&,
                                    const Aabb& root,
                                    std::span<const SweptPeer>,
                                    double peerSpeed,
                                    unsigned maximumSubdivision,
                                    WorkContext&);
} // namespace rgn::avoidance_detail
