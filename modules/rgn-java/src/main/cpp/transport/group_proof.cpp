// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"

namespace rgn_java {
namespace {
using namespace rgn;

RgnStatus neighborStatus(NeighborStatus status) noexcept {
    using enum NeighborStatus;
    switch (status) {
        case ready:
            return rgnReady;
        case stale:
            return rgnStale;
        case missingCoverage:
            return rgnMissingData;
        case workLimit:
            return rgnWorkLimit;
        case actorLimit:
        case memoryLimit:
        case outputLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case resourceFailure:
            return rgnNativeFailure;
        case numericRange:
            return rgnNumericRange;
        case invalidInput:
        case invalidSettings:
        case incompatibleFrame:
        case duplicateBody:
            return rgnInvalid;
    }
    return rgnNativeFailure;
}

} // namespace

RgnStatus buildGroupPopulation(const RgnGroupStartInput& input,
                               std::span<const RgnGroupStartActor> actors,
                               const Aabb& coverage,
                               WorkContext& context,
                               std::optional<AvoidancePopulation>& output) {
    // A observed actors require O(A) conversion payload. Index construction
    // and all requested live bytes share the enclosing grant and quota.
    std::pmr::vector<NeighborObservation> observed(&context.memory);
    observed.reserve(actors.size());
    const auto world = revision(input.world);
    for (const auto& actor : actors) {
        const auto box =
            Aabb::fromCorners(vector(actor.envelope.minimum), vector(actor.envelope.maximum));
        if (!box || actor.hasVelocity > 1 || actor.reserved || !valid(actor.observation))
            return rgnInvalid;
        if (revision(actor.observation.source) != world)
            return rgnStale;
        observed.push_back({observation(actor.observation),
                            *box,
                            actor.hasVelocity ? NeighborKnowledge::linearVelocity
                                              : NeighborKnowledge::positionOnly,
                            {}});
    }
    const auto snapshot = NeighborPopulationBuilder().observations(observed).build(
        {revision(input.population),
         revision(input.frame),
         input.sampledAt,
         input.validUntil,
         coverage},
        {input.maximumActors, input.maximumLeafActors, input.maximumBytes},
        context.work,
        context.memory);
    if (!snapshot.source)
        return neighborStatus(snapshot.status);

    // This path uses only continuous separation. The shared ORCA population
    // requires a nonzero side axis and nonnegative solver fields structurally.
    auto population = AvoidancePopulation::prepare(snapshot.source,
                                                   {input.horizon,
                                                    input.maximumActorSpeed,
                                                    input.maximumActorRadius,
                                                    input.clearance,
                                                    {1, 0, 0},
                                                    0,
                                                    0,
                                                    0},
                                                   context.work);
    if (!population.population)
        return neighborStatus(population.status);
    output = std::move(population.population);
    return rgnReady;
}
} // namespace rgn_java
