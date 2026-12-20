// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/action.h>
#include <rgn/navigation/regional_route.h>
#include <rgn/planning/regional_geometry_streaming.h>

namespace rgn {
// Same fixed destination and host epochs throughout an action. The topology
// selects full anchors. The provider retains the actual cache and its leases.
struct RobotRegionalRoute {
    std::shared_ptr<RegionalRouteTopology> topology;
    std::shared_ptr<RegionalMovementProvider> provider;
    SearchState initial, destination;
    RegionalRefinementLimits limits; // load bytes cover BOTH windows together
    std::size_t maximumMissingRetries;
    double guaranteedDeceleration, responseTime, preparationTime;
};

// Echo the entire request. The host checks both windows, the frontier,
// authorization and its fallback again at the actual physical handoff.
struct RobotRegionalHandoff {
    MissionActionTicket ticket;
    SourceRevision execution, world, topology, current, successor;
    MovementState frontier;
    std::uint64_t body;
    friend bool operator==(const RobotRegionalHandoff&, const RobotRegionalHandoff&) = default;
};
struct RobotRegionalPermit {
    RobotRegionalHandoff handoff;
    SourceRevision identity;
};

struct RobotRegionalDemand {
    MissionActionTicket ticket;
    MovementBody body;
    SourceRevision world, topology, region;
    RegionalStreamingDemand priority;
};
} // namespace rgn
