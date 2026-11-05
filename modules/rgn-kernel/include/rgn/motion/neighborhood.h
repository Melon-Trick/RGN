// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn {
enum class NeighborKnowledge {
    positionOnly,
    linearVelocity
};
struct NeighborObservation {
    MovementObservation observation;
    // Conservative HOST geometry at observation.time, not a future swept bound.
    Aabb envelope;
    // positionOnly means the velocity field is NOT an observed velocity.
    NeighborKnowledge knowledge;
    // Host assertion of a policy, not inferred from execution owner. A future
    // solver must also verify that its model/reciprocity assumptions are met.
    std::optional<SourceRevision> reciprocalPolicy;
};
struct NeighborDescription {
    SourceRevision revision, frame;
    double sampledAt, validUntil;
    // Host asserts the population is complete IN this closed region at sampledAt.
    // Missing coverage never means empty space. Freshness is not future geometry.
    std::optional<Aabb> coverage;
};
struct NeighborLimits {
    // Caps native arrays and their shared data/control allocation. Bootstrap
    // quota object/control, allocator metadata and build/STL stack are outside
    // this cap. A bounded upstream can constrain aggregate live snapshots too.
    std::size_t maximumActors, maximumLeafActors, maximumRetainedBytes;
};
enum class NeighborStatus {
    ready,
    invalidInput,
    invalidSettings,
    stale,
    incompatibleFrame,
    missingCoverage,
    actorLimit,
    duplicateBody,
    workLimit,
    memoryLimit,
    allocationFailure,
    resourceFailure,
    outputLimit,
    numericRange
};
struct NeighborQuery {
    SourceRevision population, frame;
    double time;
    Aabb envelope;
    std::optional<MovementBody> excluded;
};
struct NeighborQueryStatistics {
    std::uint64_t work{};
    std::size_t visitedNodes{}, testedBodies{};
};
struct NeighborQueryResult {
    NeighborStatus status;
    std::size_t count{}, requiredCount{};
    NeighborQueryStatistics statistics;
};
struct NeighborBuildStatistics {
    std::uint64_t work{};
    std::size_t actors{}, nodes{}, observationBytes{}, indexBytes{}, retainedBytes{},
        peakRetainedBytes{}, controlBytes{}, quotaControlBytes{};
};
// Immutable shared physical observations, NOT avoidance or a motion certificate.
// Metadata/observations remain stable for this revision; no retained per-agent
// state. Same frame/units for every record. Host implementations may supply their
// own index under the same completeness, work and lifetime contract.
class NeighborSource {
public:
    virtual ~NeighborSource() = default;
    virtual const NeighborDescription& description() const noexcept = 0;
    virtual std::span<const NeighborObservation> observations() const noexcept = 0;
    virtual NeighborBuildStatistics statistics() const noexcept = 0;
    // Complete closed-AABB overlap query over frozen sampledAt envelopes.
    // Output indices live under this source/revision, NOT globally. No proximity
    // order promised. On failure count=0 and output is unchanged; requiredCount
    // is meaningful only after a complete counting pass. No partial success.
    // Output must not alias source storage. Native queries allocate no memory;
    // simultaneous readers require separate outputs and cumulative budgets.
    virtual NeighborQueryResult
    query(const NeighborQuery&, std::span<std::size_t>, WorkBudget&) const noexcept = 0;
};
struct NeighborBuild {
    NeighborStatus status;
    std::shared_ptr<const NeighborSource> source;
    NeighborBuildStatistics statistics;
};
class NeighborPopulationBuilder {
public:
    // Borrowed only through build; native publication owns one immutable copy.
    NeighborPopulationBuilder& observations(std::span<const NeighborObservation>) noexcept;
    // Upstream must outlive all strong AND weak source references. Quota and
    // data/control ownership reuse the common native resource mechanism.
    NeighborBuild build(const NeighborDescription&,
                        NeighborLimits,
                        WorkBudget&,
                        std::pmr::memory_resource&) const noexcept;

private:
    std::span<const NeighborObservation> observations_;
};
} // namespace rgn
