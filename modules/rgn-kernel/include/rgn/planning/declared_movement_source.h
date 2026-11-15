// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_search.h>

namespace rgn {
struct DeclaredMovementNode {
    MovementState state;
    std::size_t firstEdge, edgeCount;
};
struct DeclaredMovementEdge {
    SearchState target;
    std::size_t modelIndex;
};
struct DeclaredMovementModel {
    std::shared_ptr<const MovementModel> model;
    MovementState initial, terminal;
    double duration;
};
struct DeclaredMovementSourceStatistics {
    std::size_t residentBytes{}, peakBytes{}, controlBytes{};
};
struct DeclaredMovementSourceBuild {
    MovementStatus status;
    std::shared_ptr<MovementSource> source;
    DeclaredMovementSourceStatistics statistics;
};
// Immutable, finite canonical proposals. Node/edge ordinals are IDs only in this
// source revision, not correspondence across rebuilds. Inputs are stable/borrowed
// through creation; the source copies topology/states and shares native models.
// Declared endpoints must match canonical states exactly. Models are not executed
// or certified here: MovementSearchSpace/preparation retain physical validation.
// Upstream and the models' borrowed dependencies outlive every source capture.
// maximumBytes covers retained PMR arrays, not fixed control/shared_ptr blocks,
// input storage, model payloads, or allocator metadata. One existing work grant.
// No incoming topology capability is implied. No concurrent/reentrant mutation.
[[nodiscard]] DeclaredMovementSourceBuild
makeDeclaredMovementSource(SourceRevision,
                           MovementBody,
                           std::span<const DeclaredMovementNode>,
                           std::span<const DeclaredMovementEdge>,
                           std::span<const DeclaredMovementModel>,
                           std::size_t maximumBytes,
                           WorkBudget&,
                           std::pmr::memory_resource& = *std::pmr::new_delete_resource()) noexcept;
} // namespace rgn
