// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "population.h"
#include "../../movement/values.h"
#include <rgn/motion/coordination.h>
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::avoidance::proof {
struct Refusal {
    const char* status;
};
inline rgn::SourceRevision revision(JNIEnv& env, Record& value, const char* name) {
    const auto result = movement::readRevision(env, value.object(name, "Lrgn/support/Revision;"));
    if (!result.identity || !result.revision)
        throw Refusal{"INVALID"};
    return result;
}
struct Limits {
    std::uint64_t work;
    std::size_t bytes, members, neighbors;
    unsigned subdivision;
    explicit Limits(JNIEnv& env, jobject value) {
        Record input(env, value);
        work = amount(input.wide("work"));
        bytes = amount(input.wide("maximumBytes"));
        members = amount(input.wide("maximumMembers"));
        neighbors = amount(input.wide("maximumNeighbors"));
        const auto depth = input.integer("maximumSubdivision");
        if (depth < 0)
            throw Refusal{"INVALID"};
        subdivision = static_cast<unsigned>(depth);
    }
    rgn::CoordinationLimits native() const noexcept {
        return {members, neighbors, bytes, subdivision};
    }
};
jobject publish(JNIEnv&, jobject report);

template <bool captureCause = false, class Function>
jobject run(JNIEnv& env, jobject bounded, Function&& operation) {
    const Limits limits(env, bounded);
    rgn::WorkBudget work(limits.work);
    rgn::QuotaResource memory(limits.bytes, *std::pmr::new_delete_resource());
    rgn::WorkContext context{work, memory};
    const auto finish = [&](jobject outcome) {
        if (work.exhausted())
            outcome = status(env, "WORK_LIMIT");
        else if (memory.exhausted())
            outcome = status(env, "MEMORY_LIMIT");
        else if (memory.allocationFailed())
            outcome = status(env, "ALLOCATION_FAILURE");
        const auto report = construct(env,
                                      "rgn/motion/avoidance/SeparationProof$Report",
                                      "(Lrgn/support/Status;JJ)V",
                                      outcome,
                                      static_cast<jlong>(work.used()),
                                      static_cast<jlong>(memory.peak()));
        if constexpr (captureCause)
            return publish(env, report);
        return report;
    };
    try {
        const auto result = operation(limits, context);
        pending(env);
        return finish(movement::publicStatus(env, result));
    } catch (const Refusal& failed) {
        return finish(status(env, failed.status));
    } catch (rgn::MovementStatus failed) {
        return finish(movement::publicStatus(env, failed));
    } catch (const avoidance::Refusal& failed) {
        return finish(avoidance::publicStatus(env, failed.status));
    } catch (const std::bad_alloc&) {
        return finish(status(env, "ALLOCATION_FAILURE"));
    }
}

const PopulationPeer& capture(JNIEnv&, jobject snapshot, jobject epoch);
rgn::AvoidancePopulation buildPopulation(JNIEnv&,
                                         jobject actors,
                                         jobject separation,
                                         std::size_t actorCount,
                                         const rgn::NeighborDescription&,
                                         rgn::SourceRevision,
                                         const rgn::NeighborLimits&,
                                         rgn::WorkContext&);
}
