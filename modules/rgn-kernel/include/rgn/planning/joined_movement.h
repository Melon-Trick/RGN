// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_search.h>
#include <rgn/world/rigid_rotation.h>
#include <array>

namespace rgn {
enum class MovementSourceSlot {
    first,
    second
};

struct MovementSourceView {
    MovementSource& source;
    Vec3 translation;
    RigidRotation rotation{};
    // Maximum local component errors on the binary64 round trips. General
    // rotations require both bounds. Cardinal positions may be finite-only.
    std::optional<double> maximumRoundTripError{};
    std::optional<double> maximumVelocityRoundTripError{};
};

struct MovementSourceLink {
    SearchState from, target;
    std::shared_ptr<const MovementModel> model;
    double duration;
};

struct JoinedMovementBuild;

// Composition of immutable child sources and directed links. Borrowed data
// outlives the join. The common revision covers
// links, body, child identity and frames. Sources share units and velocity,
// support and opaque host-state semantics. Positions are rotated and translated;
// velocities are rotated only. Translation uses double precision.
// All models receive requests in the common frame and must interpret position
// dependent data in that frame, including models supplied by child sources.
class JoinedMovementSource final : public MovementSource {
public:
    // Source-local IDs use at most 62 bits. Use composed state IDs in links and
    // in queries. Links are sorted by from.value (equal keys retain input order).
    static std::optional<SearchState> stateId(MovementSourceSlot, SearchState) noexcept;
    // Transport a single source into the common frame. Only first-slot IDs
    // are present and the view has no external links.
    static JoinedMovementBuild
    build(MovementSourceView, MovementBody, SourceRevision, WorkContext&);
    static JoinedMovementBuild build(MovementSourceView first,
                                     MovementSourceView second,
                                     std::span<const MovementSourceLink>,
                                     MovementBody,
                                     SourceRevision,
                                     WorkContext&);
    // Enable incoming queries across ports. The borrowed index must be a
    // permutation of link ordinals sorted by (target.value, ordinal). Child
    // sources must implement presence and incoming for revisable search.
    // IDs are stable for the life of these tables. Changing a table or frame
    // requires a new source, even when the visible endpoints compare equal.
    static JoinedMovementBuild buildRevisable(MovementSourceView first,
                                              MovementSourceView second,
                                              std::span<const MovementSourceLink> links,
                                              std::span<const std::size_t> incomingLinks,
                                              MovementBody,
                                              SourceRevision,
                                              WorkContext&);

    SourceRevision revision() const noexcept override;
    SearchSourceStatus exhaustionStatus() const noexcept override;
    MovementNodeResult state(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) override;
    SearchPresence presence(SearchState, WorkContext&) override;
    SearchSourceStatus incoming(SearchState, MovementTransitionSink&, WorkContext&) override;
    MovementLookup describe(SearchAction, WorkContext&) override;

private:
    JoinedMovementSource(MovementSourceView,
                         std::optional<MovementSourceView>,
                         std::span<const MovementSourceLink>,
                         MovementBody,
                         SourceRevision) noexcept;
    bool current() const noexcept;
    SearchSourceStatus health(const WorkContext&) const noexcept;
    SearchSourceStatus
    incident(SearchState, SearchAdjacency, MovementTransitionSink&, WorkContext&);
    SearchSourceStatus offerLink(std::size_t, MovementTransitionSink&, WorkContext&);
    MovementLookup link(std::size_t, WorkContext&);

    std::array<std::optional<MovementSourceView>, 2> views_;
    std::array<SourceRevision, 2> childRevisions_;
    std::span<const MovementSourceLink> links_;
    std::span<const std::size_t> incomingLinks_;
    MovementBody body_;
    SourceRevision revision_;
};

struct JoinedMovementBuild {
    SearchSourceStatus status;
    std::optional<JoinedMovementSource> source;
};
} // namespace rgn
