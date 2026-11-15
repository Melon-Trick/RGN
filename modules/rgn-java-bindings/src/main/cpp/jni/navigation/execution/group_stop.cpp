// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "rgn_internal_jni_coordination_NativeGroupStop.h"
#include "../../movement/bounds_trajectory.h"
#include <limits>

namespace rgn_java::jni::navigation::execution {
namespace {
struct StopMember {
    group::Member key;
    rgn::MovementEngagement engagement;
    rgn::MovementState terminal;
    GlobalReference bounds;
};

constexpr auto memberBytes =
    sizeof(StopMember) + sizeof(movement::BoundsTrajectory) + sizeof(rgn::CoordinatedContinuation);

auto stops(JNIEnv& env, jobject values, double duration) {
    return [&env, values, duration](std::size_t count,
                                    std::size_t actors,
                                    rgn::SourceRevision world,
                                    double sampledAt,
                                    rgn::WorkContext& context) {
        group::charge(context.work, count);
        std::pmr::vector<StopMember> members(&context.memory);
        members.reserve(count);
        group::readMembers(
            env,
            values,
            count,
            actors,
            "rgn/coordination/GroupStop$Member",
            "receiptSequence",
            [&](Record& input, auto& authority, const group::Member& member) {
                if (member.sequence == std::numeric_limits<std::uint64_t>::max())
                    throw group::Refusal{"NUMERIC_RANGE"};
                const auto bounds =
                    input.object("trace", "Lrgn/motion/avoidance/SeparationProof$BoundsQuery;");
                const auto terminal = input.object("terminal", "Lrgn/movement/State;");
                if (!bounds || !terminal)
                    throw group::Refusal{"INVALID"};
                auto& live = group::liveWorld(authority);
                if (dynamic_cast<rgn::SteeringMovementWorld*>(&live))
                    throw group::Refusal{"UNSUPPORTED"};
                if (!detail::currentView(authority).report)
                    throw group::Refusal{"ABSENT"};
                if (live.revision() != world)
                    throw group::Refusal{"STALE"};
                if constexpr (std::is_same_v<std::decay_t<decltype(authority)>, PlanPeer>) {
                    const auto& slot = detail::slot(authority);
                    if (slot && slot->executionRevision() != member.execution)
                        throw group::Refusal{"STALE"};
                }
                auto engagement = detail::engagement(authority);
                if (!engagement)
                    throw group::Refusal{"REFUSED"};
                if (engagement->receiptSequence() != member.sequence
                    || engagement->observation().source != world
                    || engagement->observation().owner != member.execution)
                    throw group::Refusal{"STALE"};
                const auto endpoint = movement::readState(env, terminal);
                const auto checked =
                    rgn::checkCoordinatedStop(*engagement, endpoint, sampledAt, duration);
                if (checked != rgn::MovementStatus::ready)
                    throw checked;
                members.push_back(
                    {member, std::move(*engagement), endpoint, GlobalReference(env, bounds)});
            });
        return members;
    };
}

auto verifyStops(JNIEnv& env, double duration) {
    return [&env, duration](const rgn::AvoidancePopulation& population,
                            const std::pmr::vector<StopMember>& members,
                            const rgn::CoordinationLimits& limits,
                            rgn::WorkContext& context) {
        const auto query = movement::BoundsTrajectory::method(env);
        // O(G) native views and temporary callback roots during one invocation.
        // Vectors reserve once, keeping references stable for the sweep. Per
        // bounds query uses O(1) local references/stack, excluding host work.
        std::pmr::vector<movement::BoundsTrajectory> traces(&context.memory);
        std::pmr::vector<rgn::CoordinatedContinuation> continuations(&context.memory);
        traces.reserve(members.size());
        continuations.reserve(members.size());
        for (const auto& member : members) {
            auto& trace = traces.emplace_back(member.engagement.observation().state,
                                              member.terminal,
                                              duration,
                                              context,
                                              member.bounds.get(),
                                              query);
            continuations.push_back({member.key.index, member.engagement, trace, member.key.error});
        }
        return rgn::verifyCoordinatedContinuations(population, continuations, limits, context)
            .status;
    };
}
}
}

using namespace rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativeGroupStop_verifySharedValue(JNIEnv* env,
                                                                     jclass,
                                                                     jobject snapshot,
                                                                     jobject epoch,
                                                                     jobject values,
                                                                     jdouble duration,
                                                                     jobject bounded) {
    return group::shared<true>(*env,
                               snapshot,
                               epoch,
                               values,
                               bounded,
                               memberBytes,
                               stops(*env, values, duration),
                               verifyStops(*env, duration));
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativeGroupStop_verifyRawValue(JNIEnv* env,
                                                                  jclass,
                                                                  jobject metadata,
                                                                  jobject actors,
                                                                  jobject values,
                                                                  jdouble duration,
                                                                  jobject separation,
                                                                  jobject bounded) {
    return group::raw<true>(*env,
                            metadata,
                            actors,
                            values,
                            separation,
                            bounded,
                            memberBytes,
                            stops(*env, values, duration),
                            verifyStops(*env, duration));
}
