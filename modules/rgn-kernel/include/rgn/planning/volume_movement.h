// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_search.h>
#include <rgn/world/volume.h>

namespace rgn {
// Canonical state at every free-leaf center, in the Volume LOCAL frame. No
// support is inferred. Variants are distinct even at the same position; their
// velocity/host-state semantics belong to the profile/host under source revision.
struct VolumeMovementVariant {
    Vec3 velocity;
    std::uint64_t hostState;
};
struct VolumeMovementLimits {
    constexpr VolumeMovementLimits(std::size_t retained,
                                   std::size_t scratch,
                                   std::uint64_t proposals) noexcept
        : maximumRetainedBytes(retained), maximumScratchBytes(scratch),
          maximumProposalsPerState(proposals) {}
    std::size_t maximumRetainedBytes, maximumScratchBytes;
    std::uint64_t maximumProposalsPerState;
};
struct VolumeMovementStatistics {
    std::uint64_t work{};
    std::size_t variants{}, choices{}, residentBytes{}, peakBytes{}, controlBytes{};
};
struct VolumeMovementBuild {
    SearchSourceStatus status;
    std::unique_ptr<MovementSource> source;
    SearchState initialState, goalState;
    VolumeMovementStatistics statistics;
};
// Shared implicit graph, NOT a body validator or flight executor. Exact local
// anchor states + configured variants at free-leaf centers. Same-leaf direct
// edge AND center/face graph; all configured model/duration choices in horizon.
// Work is cumulative; retained config and per-operation scratch/proposals have
// separate explicit limits. A limit never means complete enumeration/noPath.
// No per-cell state/edge table, IO, retries or source-order assumption: neighbors
// are sorted by opaque identity, then variants/options follow configuration order.
// Actions encode source state and proposal ordinal in the public bounded stride;
// describe re-enumerates, not caches. Reject unrepresentable identity products.
// Source owns copied config and model references. Models stay immutable; Volume
// and upstream resource outlive source/query. Revision covers body/profile/frame.
// initialState==goalState only when FULL anchor states equal, not position alone.
VolumeMovementBuild buildVolumeMovementSource(const Volume&,
                                              MovementState initial,
                                              MovementState terminal,
                                              std::span<const VolumeMovementVariant>,
                                              std::span<const MovementChoice>,
                                              MovementBody,
                                              VolumeMovementLimits,
                                              SourceRevision,
                                              WorkBudget&,
                                              std::pmr::memory_resource&);
// Multi-port overload: copies complete exact LOCAL anchor states and indexes
// their free leaves under the retained cap before publishing. All anchors have
// incoming AND outgoing edges; even equal full
// states retain their supplied distinct IDs. Endpoints must be anchor IDs in
// [0,A); centers use A+cellId*V+variant. Order/data/model/body/frame changes need
// a new source revision. The graph proposes every same-leaf anchor connection
// plus anchor/center and face/center connections, subject to the same choices,
// horizons, work and proposal caps. No snap, physical admission or hidden port
// cap. Geometry is shared; retained private data is O(A+V+C), not O(cells/edges).
VolumeMovementBuild buildVolumeMovementSource(const Volume&,
                                              std::span<const MovementState> anchors,
                                              SearchState initial,
                                              SearchState terminal,
                                              std::span<const VolumeMovementVariant>,
                                              std::span<const MovementChoice>,
                                              MovementBody,
                                              VolumeMovementLimits,
                                              SourceRevision,
                                              WorkBudget&,
                                              std::pmr::memory_resource&);
} // namespace rgn
