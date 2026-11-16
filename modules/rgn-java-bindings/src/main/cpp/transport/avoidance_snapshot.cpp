// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "plan.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java {
namespace {
using namespace rgn;

struct PopulationBuildInput {
    rgn::SourceRevision world;
    rgn::NeighborDescription description;
    rgn::NeighborLimits limits;
    rgn::AvoidancePopulationSettings avoidance;
};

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

RgnStatus buildPopulation(const PopulationBuildInput& input,
                          std::span<const RgnAvoidanceSnapshotActor> actors,
                          WorkContext& context,
                          std::optional<AvoidancePopulation>& output) {
    // A observed actors require O(A) conversion payload. Index construction
    // and all requested live bytes share the enclosing grant and quota.
    std::pmr::vector<NeighborObservation> observed(&context.memory);
    observed.reserve(actors.size());
    for (const auto& actor : actors) {
        const auto box =
            Aabb::fromCorners(vector(actor.envelope.minimum), vector(actor.envelope.maximum));
        if (!box || actor.hasVelocity > 1 || actor.reserved || !valid(actor.observation))
            return rgnInvalid;
        if (revision(actor.observation.source) != input.world)
            return rgnStale;
        observed.push_back({observation(actor.observation),
                            *box,
                            actor.hasVelocity ? NeighborKnowledge::linearVelocity
                                              : NeighborKnowledge::positionOnly,
                            {}});
    }
    const auto snapshot = NeighborPopulationBuilder().observations(observed).build(
        input.description, input.limits, context.work, context.memory);
    if (!snapshot.source)
        return neighborStatus(snapshot.status);
    auto population = AvoidancePopulation::prepare(snapshot.source, input.avoidance, context.work);
    if (!population.population)
        return neighborStatus(population.status);
    output = std::move(population.population);
    return rgnReady;
}
} // namespace
} // namespace rgn_java

struct RgnAvoidanceSnapshot {
    RgnAvoidanceSnapshot(rgn::SourceRevision source, std::size_t maximumBytes)
        : world(source), memory(maximumBytes, *std::pmr::new_delete_resource()) {}

    const std::thread::id owner{std::this_thread::get_id()};
    const rgn::SourceRevision world;
    rgn::QuotaResource memory;
    // The indexed source releases allocations back to memory on destruction.
    std::optional<rgn::AvoidancePopulation> population;
};

RgnStatus rgn_java::borrowPopulation(const RgnAvoidanceSnapshot* snapshot,
                                     const rgn::AvoidancePopulation*& population,
                                     rgn::SourceRevision* world) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!snapshot)
        return rgnInvalid;
    if (snapshot->owner != std::this_thread::get_id())
        return rgnWrongThread;
    population = &*snapshot->population;
    if (world)
        *world = snapshot->world;
    return rgnReady;
}

extern "C" RgnStatus rgnAvoidanceSnapshotBuild(const RgnAvoidanceSnapshotInput* input,
                                               const RgnAvoidanceSnapshotActor* actors,
                                               uint64_t actorCount,
                                               RgnAvoidanceSnapshot** handle,
                                               RgnAvoidanceSnapshotReport* report) {
    using namespace rgn;
    using namespace rgn_java;
    if (!report || !handle)
        return rgnInvalid;
    *handle = nullptr;
    *report = {};
    if (CallGuard::busy())
        return report->status = rgnReentrant;
    if (!input || !actors || !actorCount || !input->world.identity || !input->world.revision)
        return report->status = rgnInvalid;
    const auto coverage =
        Aabb::fromCorners(vector(input->coverage.minimum), vector(input->coverage.maximum));
    if (!coverage)
        return report->status = rgnInvalid;
    constexpr auto controlBytes = sizeof(RgnAvoidanceSnapshot);
    if (input->maximumBytes < controlBytes || input->maximumBytes > SIZE_MAX
        || actorCount > input->maximumActors
        || actorCount > (input->maximumBytes - controlBytes) / sizeof(NeighborObservation)
        || actorCount > static_cast<uint64_t>(PTRDIFF_MAX) / sizeof(RgnAvoidanceSnapshotActor))
        return report->status = rgnMemoryLimit;
    WorkBudget work(input->work);
    if (!work.consume(actorCount))
        return report->status = rgnWorkLimit;

    const CallGuard guard;
    try {
        // Charge the fixed owner and allocate the O(A) conversion and index
        // through its one quota. The conversion vector dies before publication.
        const auto bytes = input->maximumBytes - controlBytes;
        auto snapshot = std::make_unique<RgnAvoidanceSnapshot>(revision(input->world), bytes);
        auto& memory = snapshot->memory;
        WorkContext context{work, memory};
        RgnStatus status{};
        try {
            status = buildPopulation({snapshot->world,
                                      {revision(input->population),
                                       revision(input->frame),
                                       input->sampledAt,
                                       input->validUntil,
                                       *coverage},
                                      {input->maximumActors, input->maximumLeafActors, bytes},
                                      {input->horizon,
                                       input->maximumActorSpeed,
                                       input->maximumActorRadius,
                                       input->clearance,
                                       vector(input->sideAxis),
                                       input->perpendicularTolerance,
                                       input->normalInset,
                                       input->maximumViolation}},
                                     {actors, actorCount},
                                     context,
                                     snapshot->population);
        } catch (const std::bad_alloc&) {
            status = rgnAllocationFailure;
        }
        if (work.exhausted())
            status = rgnWorkLimit;
        else if (memory.exhausted())
            status = rgnMemoryLimit;
        else if (memory.allocationFailed())
            status = rgnAllocationFailure;
        *report = {work.used(),
                   status == rgnReady ? controlBytes + memory.resident() : 0,
                   controlBytes + memory.peak(),
                   status,
                   0};
        if (status == rgnReady)
            *handle = snapshot.release();
        return status;
    } catch (const std::bad_alloc&) {
        return report->status = rgnAllocationFailure;
    } catch (...) {
        return report->status = rgnNativeFailure;
    }
}

extern "C" RgnStatus rgnAvoidanceSnapshotDestroy(RgnAvoidanceSnapshot* snapshot) {
    const rgn::AvoidancePopulation* population{};
    if (const auto status = rgn_java::borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    delete snapshot;
    return rgnReady;
}
