// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>
#include <rgn/world/volume.h>
#include <vector>

namespace rgn {
struct VolumeSearchPosition {
    SearchSourceStatus status;
    std::optional<Vec3> position;
};
// Immutable borrowed multi-port input, independent of query/frontier storage.
struct VolumeSearchPorts {
    std::span<const Vec3> positions;
    SearchState terminal;
};
// Geometric connectivity, NOT locomotion/body motion. Local exact start/goal
// anchors plus free-leaf centers and positive-area face neighbors. Euclidean
// edge costs, explicit zero heuristic; optimality only in this discrete graph.
// No snap, diagonal corner links, stored edge matrix, world copy, actuation or
// implicit rebuild. A body/trajectory still needs movement-layer validation.
// Volume outlives source/query; caller revision covers volume/anchors/semantics.
// In the start/goal constructor, state 0/1 are exact anchors and other states
// are 2+opaque uint32 cell id. The multi-port constructor documents its layout. An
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
    // Multi-port topology: all exact anchors are ordinary vertices with both
    // incoming and outgoing connections. Borrow immutable positions through all
    // queries; IDs [0,A) are anchors, A+opaque uint32 cell id are centers. Equal
    // positions keep distinct IDs. The goal is an explicit anchor; no shortcut
    // removes its outgoing edges. Table/order edits require a new revision.
    VolumeSearchSpace(const Volume& volume,
                      VolumeSearchPorts ports,
                      std::size_t maximumScratchBytes,
                      SourceRevision revision) noexcept
        : volume_(volume), maximumScratch_(maximumScratchBytes), revision_(revision),
          volumeRevision_(volume.revision()), ports_(ports.positions), terminal_(ports.terminal) {}
    // Optional immutable index for a borrowed multi-port table. Validate every
    // anchor and publish the complete index atomically under the same revision.
    // The retained resource outlives this space; context memory is scratch only.
    // Without an index the allocation-free geometric view still borrows ports.
    SearchSourceStatus indexPorts(std::pmr::memory_resource& retained, WorkContext&);
    // Convenience IDs for the start/goal constructor only.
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
    struct IndexedPort {
        VolumeCellId leaf;
        std::size_t ordinal;
    };
    using PortIndex = std::pmr::vector<IndexedPort>;
    std::uint64_t anchorCount() const noexcept;
    Resolved anchor(std::uint64_t, WorkContext&);
    void guard(WorkContext&) const;
    void prepare(WorkContext&);
    Resolved resolve(SearchState, WorkContext&);
    void emit(SearchState, Vec3 target, Vec3 from, SearchTransitionSink&, WorkContext&);
    void emitPorts(SearchState, const Resolved&, SearchTransitionSink&, WorkContext&);
    SearchSourceStatus
    enumerate(SearchState, SearchTransitionSink&, WorkContext&, bool directShortcut);
    const Volume& volume_;
    Vec3 start_{}, goal_{};
    std::size_t maximumScratch_;
    SourceRevision revision_, volumeRevision_;
    std::optional<Anchors> anchors_;
    std::optional<std::span<const Vec3>> ports_;
    std::shared_ptr<const PortIndex> portIndex_;
    SearchState terminal_{1};
};
} // namespace rgn
