// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/movement_search.h>
#include <rgn/world/ground.h>

namespace rgn {
class GroundStateSink {
public:
    virtual ~GroundStateSink() = default;
    virtual bool offer(const MovementState&) = 0;
};
// Maps a discretized LOCAL mesh point to zero or more physical states (body
// reference position, support, velocity, posture/resources). ready promises all
// variants for the host's declared sampling policy. No actuation or publication.
// Callback/context/sink are synchronous; false must stop. Its coherent revision
// covers physical geometry, body and sampling semantics. It outlives the source,
// as does the mesh. Sampled-state IDs/data stay valid under that revision.
class GroundStateSampler {
public:
    virtual ~GroundStateSampler() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual SearchSourceStatus sample(
        const GroundMesh&, std::uint32_t polygon, Vec3 local, GroundStateSink&, WorkContext&) = 0;
};
struct GroundMovementSettings {
    GroundMovementSettings(double edgeSpacing, double projectionDistance) noexcept
        : edgeSpacing(edgeSpacing), maximumProjectionDistance(projectionDistance) {}
    double edgeSpacing, maximumProjectionDistance;
};
struct GroundMovementLimits {
    GroundMovementLimits(std::size_t states, std::size_t bytes) noexcept
        : maximumStates(states), maximumBytes(bytes) {}
    std::size_t maximumStates, maximumBytes;
};
class GroundMovementSource : public MovementSource {
public:
    // Immutable canonical states, shared by queries. Consumers select anchors
    // explicitly; no implicit snap/projection of a requested start or goal.
    virtual std::span<const MovementState> states() const noexcept = 0;
    virtual std::optional<GroundCorridorSurface> corridorSurface() const noexcept {
        return {};
    }
};
struct GroundMovementStatistics {
    std::uint64_t work{};
    std::size_t states{}, choices{}, residentBytes{}, peakBytes{}, controlBytes{};
};
struct GroundMovementBuild {
    SearchSourceStatus status;
    std::unique_ptr<GroundMovementSource> source;
    GroundMovementStatistics statistics;
};
// Centres + edge starts/intermediate samples at configured nominal spacing.
// Samples/choices are retained, directed edges remain implicit. Every finite
// model/duration within its configured horizon is proposed; validation happens
// in MovementSearchSpace. No continuous reachability/completeness claim.
// Limits include transient vector growth and callback scratch blocks. Models,
// input geometry and fixed source control have separately owned storage.
// Resource outlives the returned source; work remains cumulative. The provided
// revision identifies geometry/profile/body/policy semantics, not a new world.
// Optional exact host anchors precede sampled states in the supplied order.
// The host supplies complete supported physical states under this revision;
// anchors are not snapped/projected or declared reachable by insertion. Normal
// movement validation still proves every offered transition. No state merging.
GroundMovementBuild buildGroundMovementSource(const GroundMesh&,
                                              GroundStateSampler&,
                                              std::span<const MovementChoice>,
                                              MovementBody,
                                              GroundMovementSettings,
                                              GroundMovementLimits,
                                              SourceRevision,
                                              WorkBudget&,
                                              std::pmr::memory_resource&,
                                              std::span<const MovementState> anchors = {});

class GroundSampleSet;
struct GroundSampleBuild {
    SearchSourceStatus status;
    std::shared_ptr<const GroundSampleSet> samples;
    GroundMovementStatistics statistics;
};
// An immutable table and spatial index under one explicit shared quota.
// Mesh, sampling policy and resource outlive every borrowing source.
GroundSampleBuild buildGroundSampleSet(const GroundMesh&,
                                       GroundStateSampler&,
                                       GroundMovementSettings,
                                       GroundMovementLimits,
                                       WorkBudget&,
                                       std::pmr::memory_resource&);

struct GroundMovementViewBuild {
    SearchSourceStatus status;
    std::unique_ptr<MovementSource> source;
    GroundMovementStatistics statistics;
};
// Opt in only when the per-body sampler has the same state-offer policy
// as the table. Its revision remains an independent validity guard.
// Anchors precede samples in the same canonical IDs as an owned source.
// The view's state limit includes shared states, while its byte limit
// covers only private allocations. The table has its own byte limit.
GroundMovementViewBuild buildGroundMovementView(std::shared_ptr<const GroundSampleSet>,
                                                GroundStateSampler& bodySampler,
                                                std::span<const MovementChoice>,
                                                MovementBody,
                                                GroundMovementLimits,
                                                SourceRevision,
                                                WorkBudget&,
                                                std::pmr::memory_resource&,
                                                std::span<const MovementState> anchors = {});
} // namespace rgn
