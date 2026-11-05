// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_search.h>
#include <array>

namespace rgn {
enum class MovementSourceSlot {
    first,
    second
};

struct MovementSourceView {
    MovementSource& source;
    Vec3 translation;
};

struct MovementSourceLink {
    SearchState from, target;
    std::shared_ptr<const MovementModel> model;
    double duration;
};

struct JoinedMovementBuild;

// Static outgoing composition. Child sources and the sorted, immutable links
// outlive the join. Their models remain immutable. The common revision covers
// links, body, child identity and frames. Sources can use different origins but
// must share axes, units, and velocity/support/host-state semantics. Translation
// uses double precision; select an origin that preserves required resolution.
// All models receive requests in the common frame and must interpret position
// dependent data in that frame, including models supplied by child sources.
class JoinedMovementSource final : public MovementSource {
public:
    // Source-local IDs use at most 62 bits. Use composed state IDs in links and
    // in queries. Links are sorted by from.value (equal keys retain input order).
    static std::optional<SearchState> stateId(MovementSourceSlot, SearchState) noexcept;
    static JoinedMovementBuild build(MovementSourceView first,
                                     MovementSourceView second,
                                     std::span<const MovementSourceLink>,
                                     MovementBody,
                                     SourceRevision,
                                     WorkContext&);

    SourceRevision revision() const noexcept override;
    SearchSourceStatus exhaustionStatus() const noexcept override;
    MovementNodeResult state(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) override;
    MovementLookup describe(SearchAction, WorkContext&) override;

private:
    JoinedMovementSource(MovementSourceView,
                         MovementSourceView,
                         std::span<const MovementSourceLink>,
                         MovementBody,
                         SourceRevision) noexcept;
    bool current() const noexcept;
    SearchSourceStatus health(const WorkContext&) const noexcept;
    MovementLookup link(std::size_t, WorkContext&);

    std::array<MovementSourceView, 2> views_;
    std::array<SourceRevision, 2> childRevisions_;
    std::span<const MovementSourceLink> links_;
    MovementBody body_;
    SourceRevision revision_;
};

struct JoinedMovementBuild {
    SearchSourceStatus status;
    std::optional<JoinedMovementSource> source;
};
} // namespace rgn
