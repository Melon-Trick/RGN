// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "avoidance_snapshot.h"
#include "plan.h"
#include <rgn/motion/coordination.h>
#include <rgn/support/quota_resource.h>
#include <cmath>

namespace rgn_java {
RgnStatus buildGroupPopulation(const RgnGroupStartInput&,
                               std::span<const RgnGroupStartActor>,
                               const rgn::Aabb&,
                               rgn::WorkContext&,
                               std::optional<rgn::AvoidancePopulation>&);

template <class Input>
rgn::CoordinationLimits groupLimits(const Input& input) noexcept {
    return {
        input.maximumMembers, input.maximumNeighbors, input.maximumBytes, input.maximumSubdivision};
}

template <class Member>
RgnStatus verifyGroupProof(const auto& input,
                           double sampledAt,
                           uint64_t actorCount,
                           uint64_t decodeWork,
                           std::span<const Member> members,
                           RgnGroupStartReport& output,
                           auto checkMember,
                           auto prove,
                           auto withPopulation) {
    rgn::WorkBudget work(input.work);
    rgn::QuotaResource memory(input.maximumBytes, *std::pmr::new_delete_resource());
    const auto finish = [&](RgnStatus status) {
        if (work.exhausted())
            status = rgnWorkLimit;
        else if (memory.exhausted())
            status = rgnMemoryLimit;
        else if (memory.allocationFailed())
            status = rgnAllocationFailure;
        output = {work.used(), memory.peak(), status, 0};
        return status;
    };
    if (!work.consume(decodeWork) || !work.consume(members.size()))
        return finish(rgnWorkLimit);
    const auto world = revision(input.world);
    std::optional<uint64_t> previous;
    for (const auto& member : members) {
        if (member.actorIndex >= actorCount || (previous && member.actorIndex <= *previous)
            || !std::isfinite(member.trackingError) || member.trackingError < 0)
            return finish(rgnInvalid);
        if (const auto status = checkMember(member, world, sampledAt); status != rgnReady)
            return finish(status);
        previous = member.actorIndex;
    }

    const CallGuard call;
    rgn::WorkContext context{work, memory};
    try {
        return finish(withPopulation(context, [&](const rgn::AvoidancePopulation& population) {
            return prove(groupLimits(input), members, population, context);
        }));
    } catch (const std::bad_alloc&) {
        return finish(rgnAllocationFailure);
    } catch (...) {
        return finish(rgnNativeFailure);
    }
}

template <std::size_t minimumMembers = 2, class Member>
RgnStatus verifyPopulationProof(const RgnGroupStartInput* input,
                                const RgnGroupStartActor* actors,
                                uint64_t actorCount,
                                const Member* members,
                                uint64_t memberCount,
                                RgnGroupStartReport* output,
                                auto checkMember,
                                auto prove) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (!input || input->reserved || !actors || !members || memberCount < minimumMembers
        || actorCount < memberCount || !input->world.identity || !input->world.revision)
        return output->status = rgnInvalid;
    if (actorCount > input->maximumActors || memberCount > input->maximumMembers
        || input->maximumBytes > SIZE_MAX
        || actorCount > input->maximumBytes / sizeof(rgn::NeighborObservation)
        || actorCount > input->maximumBytes / sizeof(RgnGroupStartActor)
        || memberCount
               > (input->maximumBytes - actorCount * sizeof(RgnGroupStartActor)) / sizeof(Member))
        return output->status = rgnMemoryLimit;
    const auto coverage =
        rgn::Aabb::fromCorners(vector(input->coverage.minimum), vector(input->coverage.maximum));
    if (!coverage)
        return output->status = rgnInvalid;

    return verifyGroupProof(*input,
                            input->sampledAt,
                            actorCount,
                            actorCount,
                            std::span(members, memberCount),
                            *output,
                            checkMember,
                            prove,
                            [&](rgn::WorkContext& context, auto run) {
                                std::optional<rgn::AvoidancePopulation> population;
                                const auto status = buildGroupPopulation(
                                    *input, {actors, actorCount}, *coverage, context, population);
                                return status == rgnReady ? run(*population) : status;
                            });
}

template <std::size_t minimumMembers = 2, class Member>
RgnStatus verifySnapshotProof(const RgnGroupProofInput* input,
                              const RgnAvoidanceSnapshot* snapshot,
                              const Member* members,
                              uint64_t memberCount,
                              RgnGroupStartReport* output,
                              auto checkMember,
                              auto prove) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const auto validRevision = [](RgnRevision value) { return value.identity && value.revision; };
    if (!input || input->reserved || !members || memberCount < minimumMembers
        || !validRevision(input->world) || !validRevision(input->population)
        || !validRevision(input->frame))
        return output->status = rgnInvalid;

    // Fixed metadata and an indexed observation view cost O(1). The
    // attempt only allocates member views and sweep scratch. The owner
    // still holds the O(A) observations and index for A actors.
    const rgn::AvoidancePopulation* population{};
    rgn::SourceRevision world{};
    if (const auto status = borrowPopulation(snapshot, population, &world); status != rgnReady)
        return output->status = status;
    const auto& source = *population->source();
    const auto& description = source.description();
    if (world != revision(input->world) || description.revision != revision(input->population)
        || description.frame != revision(input->frame))
        return output->status = rgnStale;
    const auto actorCount = source.observations().size();
    if (actorCount < memberCount)
        return output->status = rgnInvalid;
    if (memberCount > input->maximumMembers || input->maximumBytes > SIZE_MAX
        || memberCount > input->maximumBytes / sizeof(Member))
        return output->status = rgnMemoryLimit;

    return verifyGroupProof(*input,
                            description.sampledAt,
                            actorCount,
                            0,
                            std::span(members, memberCount),
                            *output,
                            checkMember,
                            prove,
                            [&](rgn::WorkContext&, auto run) { return run(*population); });
}
} // namespace rgn_java
