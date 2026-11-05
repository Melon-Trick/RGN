// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>
#include <rgn/world/volume.h>

namespace rgn {
struct VolumeSearchPosition {
    SearchSourceStatus status;
    std::optional<Vec3> position;
};
// Geometric connectivity, NOT locomotion/body motion. Local exact start/goal
// anchors plus free-leaf centers and positive-area face neighbors. Euclidean
// edge costs, explicit zero heuristic; optimality only in this discrete graph.
// No snap, diagonal corner links, stored edge matrix, world copy, actuation or
// implicit rebuild. A body/trajectory still needs movement-layer validation.
// Volume outlives source/query; caller revision covers volume/anchors/semantics.
// State 0/1 are exact anchors; other states are 2+opaque uint32 cell id. An
// action enters its target state (same numeric id), under this source revision.
// Owner-thread like SearchSpace. Cache only fixed anchor proofs under captured
// volume revision; never visited/frontier state or a new budget in the world.
class VolumeSearchSpace final : public SearchSpace {
public:
    VolumeSearchSpace(const Volume& volume,
                      Vec3 start,
                      Vec3 goal,
                      std::size_t maximumScratchBytes,
                      SourceRevision revision) noexcept
        : volume_(volume), start_(start), goal_(goal), maximumScratch_(maximumScratchBytes),
          revision_(revision), volumeRevision_(volume.revision()) {}
    static constexpr SearchState initialState() noexcept {
        return {0};
    }
    static constexpr SearchState goalState() noexcept {
        return {1};
    }
    SourceRevision revision() const noexcept override;
    SearchEvaluation evaluate(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, SearchTransitionSink&, WorkContext&) override;
    // Full topological connections for consumers with dynamic states: retain
    // center entry beside a same-leaf direct goal edge, even at equal anchor
    // positions. No body validation. expand() keeps the pure-point shortcut;
    // this method shares the face kernel without imposing that shortcut on a
    // movement graph whose endpoint velocities/host states can differ.
    SearchSourceStatus connections(SearchState, SearchTransitionSink&, WorkContext&);
    // Directed geometric predecessors (original orientation/action), NOT
    // reversed physical movement. Face incidence is symmetric; anchors are not.
    SearchSourceStatus incoming(SearchState, SearchArcSink&, WorkContext&);
    SearchPresence presence(SearchState, WorkContext&);
    SearchSourceStatus exhaustionStatus() const noexcept override;
    // Recover exact anchors or the center of a graph leaf, never physical state.
    VolumeSearchPosition position(SearchState, WorkContext&);

private:
    struct Anchors {
        VolumeCell from, to;
    };
    struct Resolved {
        VolumeCell cell;
        Vec3 position;
    };
    void guard(WorkContext&) const;
    void prepare(WorkContext&);
    Resolved resolve(SearchState, WorkContext&);
    void emit(SearchState, Vec3 target, Vec3 from, SearchTransitionSink&, WorkContext&);
    SearchSourceStatus
    enumerate(SearchState, SearchTransitionSink&, WorkContext&, bool directShortcut);
    const Volume& volume_;
    Vec3 start_, goal_;
    std::size_t maximumScratch_;
    SourceRevision revision_, volumeRevision_;
    std::optional<Anchors> anchors_;
};
} // namespace rgn
