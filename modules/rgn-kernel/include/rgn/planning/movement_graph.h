// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_search.h>

namespace rgn {
// Immutable physical view of ONE fixed canonical proposal source. Native
// Ground/Volume sources implement presence/incoming; advanced static sources
// may return unsupported. A new world snapshot shares the SAME source and IDs.
// Remesh/anchors/profile/generation changes require a new domain/restart, not
// a guessed mapping of ordinal IDs. The publisher supplies complete changes.
// Owns source/world; their borrowed geometry/samplers/upstream/program data
// retain their explicit lifetime contracts. No geometry copy, edge matrix or
// query traversal/workspace here. Owner-thread, non-reentrant; no actuation/IO.
class MovementSearchGraph final : public RevisableSearchGraph {
public:
    // Invalid/null inputs produce invalid on use, without source callbacks.
    // Control ownership is ordinary shared_ptr storage, outside session quotas.
    MovementSearchGraph(std::shared_ptr<MovementSource>,
                        std::shared_ptr<MovementWorld>,
                        MovementChecks,
                        SourceRevision,
                        std::optional<MovementRouteSelection> = {}) noexcept;
    SourceRevision revision() const noexcept override;
    // Pinned world definition while this view is coherent, otherwise empty.
    SourceRevision worldRevision() const noexcept {
        return fault_ == SearchSourceStatus::ready && current() ? worldRevision_ : SourceRevision{};
    }
    SearchPresence presence(SearchState, WorkContext&) const override;
    SearchSourceStatus
    arcs(SearchState, SearchAdjacency, SearchArcSink&, WorkContext&) const override;
    // h=0 deliberately: no cost/distance lower bound is imposed on host models.
    SearchBound estimate(SearchState, SearchState, WorkContext&) const override;
    SearchSourceStatus exhaustionStatus() const noexcept override;
    // Canonical physical proposal, reusing the static description validator.
    // Preparing/admitting it remains required; this call never actuates.
    MovementLookup describe(SearchAction, WorkContext&) const;

private:
    bool current() const noexcept;
    SearchSourceStatus health(const WorkContext&) const noexcept;
    template <class F>
    SearchSourceStatus run(WorkContext&, F&&) const;
    std::shared_ptr<MovementSource> source_;
    std::shared_ptr<MovementWorld> world_;
    MovementChecks checks_;
    SourceRevision identity_, sourceRevision_, worldRevision_;
    std::optional<MovementRouteSelection> route_;
    mutable bool busy_{};
    mutable SearchSourceStatus fault_{SearchSourceStatus::ready};
};
} // namespace rgn
