// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "group_proof.h"
#include "rgn_internal_jni_coordination_NativeGroupStop.h"
#include <rgn/movement/endpoint_trajectory.h>
#include <limits>

namespace rgn_java::jni::navigation::execution {
namespace {
struct StopMember {
    group::Member key;
    rgn::MovementEngagement engagement;
    rgn::MovementState terminal;
    GlobalReference bounds;
};

class StopTrajectory final : public rgn::EndpointTrajectory {
public:
    StopTrajectory(const StopMember& member,
                   double duration,
                   jmethodID query,
                   rgn::WorkContext& context) noexcept
        : EndpointTrajectory(
              member.engagement.observation().state, member.terminal, duration, context),
          callback_(member.bounds.get()), query_(query) {}

private:
    rgn::MovementBoundsResult
    enclose(double begin, double end, rgn::WorkContext& context) override {
        using Status = rgn::MovementStatus;
        auto& call = *Call::current();
        auto& env = call.environment();
        if (call.failed())
            return {Status::callbackFailure, {}};
        LocalFrame frame(env, 40);
        rgn::MovementBoundsResult result{Status::callbackFailure, {}};
        if (frame.valid()) {
            result =
                invokeValue<rgn::MovementBoundsResult>(env, [&]() -> rgn::MovementBoundsResult {
                    const auto available = context.work.limit() - context.work.used();
                    const auto output = env.CallObjectMethod(
                        callback_, query_, begin, end, static_cast<jlong>(available));
                    pending(env);
                    if (!output)
                        return {Status::callbackFailure, {}};
                    Record value(env, output);
                    const auto spent = value.wide("work");
                    if (spent < 0 || static_cast<std::uint64_t>(spent) > available)
                        return {Status::workLimit, {}};
                    if (!context.work.consume(static_cast<std::uint64_t>(spent)))
                        return {Status::workLimit, {}};
                    const auto code = value.object("status", "Lrgn/support/Status;");
                    if (!code)
                        return {Status::callbackFailure, {}};
                    const auto decoded = movement::callbackStatus(env, code);
                    switch (decoded.status) {
                        case Status::ready:
                            return {Status::ready,
                                    geometry::bounds(
                                        env, value.object("bounds", "Lrgn/geometry/Bounds;"))};
                        case Status::stale:
                        case Status::workLimit:
                        case Status::missingData:
                        case Status::unsupported:
                            return {decoded.status, {}};
                        case Status::refused:
                            if (decoded.refusal != rgn::MovementRefusal::collision)
                                return {decoded.status, {}};
                            [[fallthrough]];
                        default:
                            return {Status::callbackFailure, {}};
                    }
                });
        }
        call.capture(frame);
        return call.failed() ? rgn::MovementBoundsResult{Status::callbackFailure, {}} : result;
    }

    const jobject callback_;
    const jmethodID query_;
};

constexpr auto memberBytes =
    sizeof(StopMember) + sizeof(StopTrajectory) + sizeof(rgn::CoordinatedContinuation);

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
        const auto type =
            checked(env, env.FindClass("rgn/motion/avoidance/SeparationProof$BoundsQuery"));
        const auto query = checked(
            env,
            env.GetMethodID(
                type, "bounds", "(DDJ)Lrgn/motion/avoidance/SeparationProof$BoundsResult;"));
        env.DeleteLocalRef(type);
        // O(G) native views and temporary callback roots during one invocation.
        // Vectors reserve once, keeping references stable for the sweep. Per
        // bounds query uses O(1) local references/stack, excluding host work.
        std::pmr::vector<StopTrajectory> traces(&context.memory);
        std::pmr::vector<rgn::CoordinatedContinuation> continuations(&context.memory);
        traces.reserve(members.size());
        continuations.reserve(members.size());
        for (const auto& member : members) {
            auto& trace = traces.emplace_back(member, duration, query, context);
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
    return group::shared(*env,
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
    return group::raw(*env,
                      metadata,
                      actors,
                      values,
                      separation,
                      bounded,
                      memberBytes,
                      stops(*env, values, duration),
                      verifyStops(*env, duration));
}
