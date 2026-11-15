// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "rgn_internal_jni_coordination_NativeGroupStart.h"
#include <rgn/navigation/coordination.h>

namespace rgn_java::jni::navigation::execution {
namespace {
auto captureStarts(JNIEnv& env,
                   jobject values,
                   std::size_t count,
                   std::size_t actors,
                   rgn::SourceRevision world,
                   rgn::WorkContext& context) {
    group::charge(context.work, count);
    std::pmr::vector<rgn::CoordinatedStart> result(&context.memory);
    result.reserve(count);
    group::readMembers(
        env,
        values,
        count,
        actors,
        "rgn/coordination/GroupStart$Member",
        "sequence",
        [&](Record&, auto& authority, const group::Member& member) {
            const auto view = detail::currentView(authority);
            if (!view.pending)
                throw group::Refusal{"ABSENT"};
            const auto& command = *view.pending;
            auto& worldView = group::liveWorld(authority);
            if (command.sequence() != member.sequence || command.execution() != member.execution
                || command.candidate().sourceRevision() != world || worldView.revision() != world)
                throw group::Refusal{"STALE"};
            if (!view.report || view.report->phase != rgn::ExecutionPhase::awaitingReceipt
                || view.report->interruptionRequested
                || view.report->problem.issue != rgn::ExecutionIssue::none)
                throw group::Refusal{"REFUSED"};
            const auto checked = rgn::checkCoordinatedStart(command);
            if (checked != rgn::MovementStatus::ready) {
                if (checked == rgn::MovementStatus::stale)
                    throw group::Refusal{"STALE"};
                if (checked == rgn::MovementStatus::unsupported)
                    throw group::Refusal{"UNSUPPORTED"};
                throw group::Refusal{"REFUSED"};
            }
            const auto* steering = dynamic_cast<rgn::SteeringMovementWorld*>(&worldView);
            result.push_back({member.index,
                              command,
                              member.error,
                              steering ? std::optional{steering->steeringFrame()} : std::nullopt});
        });
    return result;
}
rgn::MovementStatus verifyStarts(const rgn::AvoidancePopulation& population,
                                 std::span<const rgn::CoordinatedStart> members,
                                 const rgn::CoordinationLimits& limits,
                                 rgn::WorkContext& context) {
    return rgn::verifyCoordinatedStarts(population, members, limits, context).status;
}
auto starts(JNIEnv& env, jobject values) {
    return [&env, values](std::size_t count,
                          std::size_t actors,
                          rgn::SourceRevision world,
                          double,
                          rgn::WorkContext& context) {
        return captureStarts(env, values, count, actors, world, context);
    };
}
}
}

using namespace rgn_java::jni::navigation::execution;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeGroupStart_verifySharedValue(
    JNIEnv* env, jclass, jobject snapshot, jobject epoch, jobject values, jobject bounded) {
    return group::shared(*env,
                         snapshot,
                         epoch,
                         values,
                         bounded,
                         sizeof(rgn::CoordinatedStart),
                         starts(*env, values),
                         verifyStarts);
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_coordination_NativeGroupStart_verifyRawValue(JNIEnv* env,
                                                                   jclass,
                                                                   jobject metadata,
                                                                   jobject actors,
                                                                   jobject values,
                                                                   jobject separation,
                                                                   jobject bounded) {
    return group::raw(*env,
                      metadata,
                      actors,
                      values,
                      separation,
                      bounded,
                      sizeof(rgn::CoordinatedStart),
                      starts(*env, values),
                      verifyStarts);
}
