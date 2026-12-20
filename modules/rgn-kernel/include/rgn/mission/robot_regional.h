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
    // Per action, across all windows. Requires a profile requesting replan
    // and a host authorizing a new execution after each observed stop.
    std::size_t maximumRestarts{};
};

struct RobotRegionalRenewal {
    SourceRevision previous;
    std::uint64_t observationVersion;
    double time;
    friend bool operator==(const RobotRegionalRenewal&, const RobotRegionalRenewal&) = default;
};

// Echo the entire request. The host checks both windows, the frontier,
// authorization and its fallback again at the actual physical handoff.
struct RobotRegionalHandoff {
    MissionActionTicket ticket;
    SourceRevision execution, world, topology, current, successor;
    MovementState frontier;
    std::uint64_t body;
    std::optional<RobotRegionalRenewal> renewal{};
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

// Only a confirmed, released execution can request a new departure. The
// destination remains fixed. Reusing an anchor ID requires host confirmation
// that it still denotes the same destination in the published topology.
struct RobotRegionalRestartKey {
    MissionActionTicket ticket;
    SourceRevision previous, world, topology, firstWindow;
    SearchState destination;
    std::uint64_t observationVersion;
    friend bool operator==(const RobotRegionalRestartKey&,
                           const RobotRegionalRestartKey&) = default;
};

struct RobotRegionalRestart {
    RobotRegionalRestartKey key;
    SearchState anchor;
    std::optional<NavigationStopConnector> connector;
    std::uint64_t executionIdentity;
};
} // namespace rgn
