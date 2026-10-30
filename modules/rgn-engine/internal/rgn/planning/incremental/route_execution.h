#pragma once
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <cstddef>
#include <span>

namespace rgn::incremental_detail {
struct RouteNodesResult {
    NavigationIncrementalInfo info;
    std::size_t written{};
    float estimatedCost{};
};
/// Synchronous execution port for owners that already expose QueryControl. Uses the
/// same serialized solver/state as the standalone facade. Borrow controls only for
/// this call; never retain flags, observers or deadlines in mutable routing state.
/// Precondition: the owning facade rejects execution.observer; voxel-coordinate
/// telemetry is incompatible with this region graph (NavigationProviderRoutes does so).
/// Refused calls publish no route/field prefix. Completed repair work may remain
/// resumable; cancellation observed before refresh commit preserves the old state.
/// Polls occur at complete repair steps, preparation records and batch safe points;
/// allocator calls, adjacency construction and an in-flight GPU dispatch cannot be
/// preempted. A distinct incoming ledger is rejected, like NavigationProviderRoutes.
struct RouteExecution {
    /// Reconstruct into caller-owned private scratch, admitting no output vectors.
    /// Scratch may be touched on refusal, but written is zero unless successful.
    /// The caller must not expose scratch concurrently and publishes only on success.
    /// Same search/tie-breaks as find(), with O(P) writes for P route nodes and O(1)
    /// local storage. Caller scratch admission, solve, allocation and retirement are separate.
    [[nodiscard]] static RouteNodesResult writeNodes(NavigationIncrementalRoutes&,
                                                     NavigationTopologyNodeId,
                                                     std::span<NavigationTopologyNodeId>,
                                                     const QueryControl&);
    [[nodiscard]] static PathStatus
    refresh(NavigationIncrementalRoutes&, NavigationTopologyNodeId, const QueryControl&);
    [[nodiscard]] static NavigationIncrementalResult
    find(NavigationIncrementalRoutes&, NavigationTopologyNodeId, const QueryControl&);
    [[nodiscard]] static NavigationFlowField field(NavigationIncrementalRoutes&,
                                                   const QueryControl&);
};
} // namespace rgn::incremental_detail
