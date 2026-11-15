// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_builder.h>
#include <rgn/planning/declared_movement_source.h>

namespace rgn {
struct DeclaredCubicMovement {
    SourceRevision model;
    MovementLimits limits;
    MovementObjective objective;
    MovementMetric metric;
    MovementContact contact;
    EndpointSupport endpoints;
    double duration;
};
struct DeclaredCubicEdge {
    SearchState target;
    DeclaredCubicMovement movement;
};

// The reader lends one row at a time during construction. Each stream advances
// in input order. Topology and cubic parameters are copied under the resource.
class DeclaredCubicReader {
public:
    virtual ~DeclaredCubicReader() = default;
    virtual std::optional<DeclaredMovementNode> nextNode() = 0;
    virtual std::optional<DeclaredCubicEdge> nextEdge() = 0;
};

// Models are materialized only when an edge is requested. Models own their
// configuration and may outlive the source and its allocator.
[[nodiscard]] DeclaredMovementSourceBuild
makeDeclaredCubicMovementSource(SourceRevision,
                                MovementBody,
                                DeclaredCubicReader&,
                                std::size_t nodeCount,
                                std::size_t edgeCount,
                                bool complete,
                                WorkBudget&,
                                std::pmr::memory_resource&) noexcept;
}
