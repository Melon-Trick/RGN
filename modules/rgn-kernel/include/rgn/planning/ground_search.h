// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/ground.h>
#include <rgn/planning/search.h>

namespace rgn {
// Connectivity adapter, not a locomotion model. States index mesh polygons,
// actions index source corners. Complete enumeration of local mesh neighbors;
// edge cost is local-frame distance between polygon centers, heuristic explicitly zero.
// Mesh outlives source/query. Caller supplies the composite revision including
// mesh/goal/cost semantics. No geometry copy, source mutation, dynamic allocation,
// point projection or invented jump links. External geometry changes require a
// new candidate/problem; an old immutable mesh remains its original snapshot.
class GroundSearchSpace final : public SearchSpace {
public:
    GroundSearchSpace(const GroundMesh& mesh, std::uint32_t goal, SourceRevision revision) noexcept
        : mesh_(mesh), goal_(goal), revision_(revision) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    SearchEvaluation evaluate(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, SearchTransitionSink&, WorkContext&) override;

private:
    const GroundMesh& mesh_;
    std::uint32_t goal_;
    SourceRevision revision_;
};
} // namespace rgn
