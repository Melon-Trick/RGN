// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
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

inline rgn::CoordinationLimits groupLimits(const RgnGroupStartInput& input) noexcept {
    return {
        input.maximumMembers, input.maximumNeighbors, input.maximumBytes, input.maximumSubdivision};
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
        || actorCount > input->maximumBytes / sizeof(rgn::NeighborObservation)
        || actorCount > input->maximumBytes / sizeof(RgnGroupStartActor)
        || memberCount
               > (input->maximumBytes - actorCount * sizeof(RgnGroupStartActor)) / sizeof(Member))
        return output->status = rgnMemoryLimit;

    const auto coverage =
        rgn::Aabb::fromCorners(vector(input->coverage.minimum), vector(input->coverage.maximum));
    if (!coverage)
        return output->status = rgnInvalid;

    rgn::WorkBudget work(input->work);
    rgn::QuotaResource memory(input->maximumBytes, *std::pmr::new_delete_resource());
    const auto finish = [&](RgnStatus status) {
        if (work.exhausted())
            status = rgnWorkLimit;
        else if (memory.exhausted())
            status = rgnMemoryLimit;
        else if (memory.allocationFailed())
            status = rgnAllocationFailure;
        *output = {work.used(), memory.peak(), status, 0};
        return status;
    };
    if (!work.consume(actorCount) || !work.consume(memberCount))
        return finish(rgnWorkLimit);
    const auto world = revision(input->world);
    const std::span group(members, memberCount);
    std::optional<uint64_t> previous;
    for (const auto& member : group) {
        if (member.actorIndex >= actorCount || (previous && member.actorIndex <= *previous)
            || !std::isfinite(member.trackingError) || member.trackingError < 0)
            return finish(rgnInvalid);
        if (const auto status = checkMember(member, world); status != rgnReady)
            return finish(status);
        previous = member.actorIndex;
    }

    const CallGuard call;
    rgn::WorkContext context{work, memory};
    try {
        std::optional<rgn::AvoidancePopulation> population;
        const auto status =
            buildGroupPopulation(*input, {actors, actorCount}, *coverage, context, population);
        if (status != rgnReady)
            return finish(status);
        return finish(prove(*input, group, *population, context));
    } catch (const std::bad_alloc&) {
        return finish(rgnAllocationFailure);
    } catch (...) {
        return finish(rgnNativeFailure);
    }
}
} // namespace rgn_java
