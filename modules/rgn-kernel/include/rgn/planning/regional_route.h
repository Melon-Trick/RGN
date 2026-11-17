// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/regional_movement.h>

namespace rgn {
struct RegionalRouteAnchor {
    SearchSourceStatus status;
    std::optional<RegionalMovementAnchor> anchor;
};
struct RegionalRouteLink {
    // ready certifies the directed (from, target, action) tuple is in the
    // declared topology. A ready local link has no port. Unavailable data
    // and unknown tuples must report missingData or invalid, respectively.
    SearchSourceStatus status;
    std::optional<RegionalMovementPort> port;
};

// A goal-specific, owner-thread SearchSpace for the static registry. States
// denote complete local anchor IDs under a region revision, not just positions
// or region IDs. Edges are abstract and never certify movement feasibility.
// The same revision covers the goal, body/profile, costs, anchors and links.
// The host retains the compact topology. Neither lookup loads region detail
// or retains context; returned models follow RegionalMovementProvider's
// lifetime contract. Enumeration and lookup must agree under the revision.
class RegionalRouteTopology : public SearchSpace {
public:
    virtual RegionalRouteAnchor anchor(SearchState, WorkContext&) = 0;
    virtual RegionalRouteLink
    link(SearchState from, SearchState target, SearchAction, WorkContext&) = 0;
    virtual RegionalRouteLink linkSelected(SearchState from,
                                           SearchState target,
                                           SearchAction action,
                                           const NavigationConfiguration&,
                                           WorkContext& context) {
        return link(from, target, action, context);
    }
};

struct RegionalRouteStep {
    SearchSourceStatus status;
    std::optional<RegionalMovementRequest> request;
};

// Resolve path[index] -> path[index+1], or index zero for a singleton path.
// Pass the unmodified complete path copied from the same found report and
// topology. The caller owns/bounds the path and assigns the physical window
// revision. Use the same body/profile as the topology. Work is cumulative;
// temporary lookup allocations are limited by maximumScratchBytes and do not
// escape. The caller can load/refine the resulting window separately. A
// successful resolution is not a physical admission or a cost certificate.
[[nodiscard]] RegionalRouteStep resolveRegionalStep(RegionalRouteTopology&,
                                                    const SearchReport&,
                                                    std::span<const SearchPathStep>,
                                                    std::size_t index,
                                                    MovementBody,
                                                    SourceRevision windowRevision,
                                                    std::size_t maximumScratchBytes,
                                                    WorkBudget&,
                                                    std::pmr::memory_resource&,
                                                    const NavigationConfiguration* = nullptr);
} // namespace rgn
