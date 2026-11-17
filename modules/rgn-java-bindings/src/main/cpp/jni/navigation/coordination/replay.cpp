// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "schedule.h"
#include "../execution/access.h"
#include "../../movement/values.h"
#include "../../support/list_cursor.h"
#include "../../support/sequence.h"
#include "rgn_internal_jni_coordination_NativeCoordinationReplay.h"
#include <algorithm>
#include <array>
#include <bit>

namespace rgn_java::jni::navigation::coordination {
namespace {
using Status = rgn::CoordinationReplayStatus;

std::pmr::vector<rgn::CoordinationReplayRoute> routeViews(std::pmr::memory_resource& memory,
                                                          std::span<const Route> source) {
    // A views, O(A) setup and retained storage. All spans borrow the
    // calendar's original route arrays. No route states or models are copied.
    std::pmr::vector<rgn::CoordinationReplayRoute> result(&memory);
    result.reserve(source.size());
    for (const auto& route : source)
        result.push_back({route.body, route.states, route.legModels, route.holdModels});
    return result;
}

const rgn::MovementExecution* authority(JNIEnv& env, jobject value) {
    const auto facade =
        checked(env, env.FindClass("rgn/internal/jni/navigation/execution/BoundExecution"));
    const auto unwrap = checked(
        env,
        env.GetStaticMethodID(
            facade,
            "nativeOwner",
            "(Lrgn/navigation/execution/MovementExecution;)Lrgn/internal/jni/navigation/execution/NativeExecution$Owner;"));
    const auto owner = checked(env, env.CallStaticObjectMethod(facade, unwrap, value));
    // The whole call excludes reentry. readOwner enforces Java thread, live
    // peer and actual type. The pointer is never retained by the cursor.
    const auto peer = execution::detail::readOwner(env, owner);
    const auto result = std::visit(
        [](auto* current) { return execution::detail::currentAuthority(*current); }, peer);
    env.DeleteLocalRef(owner);
    env.DeleteLocalRef(facade);
    return result;
}

struct Refusal {
    Status status;
};

template <class Value, class Read>
std::pmr::vector<Value> members(JNIEnv& env,
                                SchedulePeer& peer,
                                jobject list,
                                std::size_t expectedCount,
                                const char* valueType,
                                Read&& read) {
    Sequence listAccess(env);
    const auto size = listAccess.count(list);
    if (size < 0 || static_cast<std::size_t>(size) != expectedCount)
        throw Refusal{Status::invalid};
    if (!peer.work.consume(expectedCount))
        throw Refusal{Status::workLimit};
    // A members, O(A) conversion/time and temporary PMR storage. O(1)
    // local JVM references even for linked lists. No JNI reference or
    // authority pointer escapes the owner Call.
    std::pmr::vector<Value> result(&peer.storage);
    result.reserve(expectedCount);
    const auto type = checked(env, env.FindClass(valueType));
    ListCursor cursor(env, list);
    for (std::size_t member = 0; member < expectedCount; ++member) {
        if (!cursor.hasNext())
            throw Refusal{Status::invalid};
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        const auto value = cursor.next();
        requireInstance(env, value, type);
        result.push_back(read(value));
    }
    if (cursor.hasNext())
        throw Refusal{Status::invalid};
    env.DeleteLocalRef(type);
    return result;
}

jobject report(JNIEnv& env, const SchedulePeer& peer, const char* status) {
    const auto next = peer.replay ? peer.replay->cursor.nextSlot() : 0;
    return construct(env,
                     "rgn/coordination/CoordinationReplay$Report",
                     "(Lrgn/coordination/CoordinationReplay$Status;JJ)V",
                     enumValue(env,
                               "rgn/coordination/CoordinationReplay$Status",
                               status,
                               "Lrgn/coordination/CoordinationReplay$Status;"),
                     static_cast<jlong>(next),
                     static_cast<jlong>(peer.work.used()));
}

template <class Operation>
jobject run(JNIEnv& env, SchedulePeer& peer, Operation&& operation) {
    constexpr std::array names{"READY",
                               "AWAITING_BOUNDARY",
                               "AWAITING_RECEIPT",
                               "COMPLETED",
                               "STALE",
                               "INVALID",
                               "STATE_LIMIT",
                               "NUMERIC_RANGE",
                               "WORK_LIMIT",
                               "REFUSED"};
    Status result{};
    try {
        result = operation();
    } catch (const Refusal& refusal) {
        result = refusal.status;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return report(env, peer, "MEMORY_LIMIT");
    } catch (const std::bad_alloc&) {
        return report(env, peer, "ALLOCATION_FAILURE");
    }
    return report(env, peer, names.at(static_cast<std::size_t>(result)));
}

Status open(JNIEnv& env, SchedulePeer& peer, jobject values, jlongArray output) {
    if (peer.path.empty())
        return Status::invalid;
    const auto count = peer.path.size() == 1 ? std::size_t{0} : peer.routes.size();
    const auto next = peer.replay ? peer.replay->cursor.nextSlot() : 0;
    if (output && next < peer.path.size() - 1) {
        const auto capacity = env.GetArrayLength(output);
        pending(env);
        if (count > static_cast<std::size_t>(capacity))
            return Status::stateLimit;
        if (!peer.work.consume(count))
            return Status::workLimit;
    }
    const auto input = members<rgn::CoordinationReplayInput>(
        env, peer, values, count, "rgn/coordination/CoordinationReplay$Member", [&](jobject value) {
            Record input(env, value);
            return rgn::CoordinationReplayInput{
                authority(
                    env, input.object("execution", "Lrgn/navigation/execution/MovementExecution;")),
                movement::readObservation(
                    env, input.object("observation", "Lrgn/movement/Observation;"))};
        });
    if (!peer.replay) {
        if (!peer.work.consume(peer.routes.size()))
            return Status::workLimit;
        peer.replay.emplace(peer.storage, *peer.schedule, peer.selected, peer.path, peer.routes);
    }
    return peer.replay->cursor.open(input, peer.progress, peer.work);
}

void publishProgress(JNIEnv& env, jlongArray output, std::span<const std::uint64_t> progress) {
    // A routes: O(A) time and fixed stack, with no retained native or JVM
    // allocation for the array. Capacity and A copy credits were checked
    // before opening; copy only the admitted prefix of the existing scratch.
    std::array<jlong, 32> block;
    for (std::size_t begin = 0; begin < progress.size();) {
        const auto count = std::min(block.size(), progress.size() - begin);
        for (std::size_t index = 0; index < count; ++index)
            block[index] = std::bit_cast<jlong>(progress[begin + index]);
        env.SetLongArrayRegion(
            output, static_cast<jsize>(begin), static_cast<jsize>(count), block.data());
        pending(env);
        begin += count;
    }
}
}

ReplayState::ReplayState(std::pmr::memory_resource& memory,
                         const rgn::CoordinationSchedule& schedule,
                         const rgn::SearchReport& selected,
                         std::span<const rgn::SearchPathStep> path,
                         std::span<const Route> source)
    : routes(routeViews(memory, source)), members(source.size(), &memory),
      cursor(schedule, selected, path, routes, members) {}
}

using namespace rgn_java::jni;
namespace coordination = rgn_java::jni::navigation::coordination;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationReplay_openValue(
    JNIEnv* env, jclass, jlong handle, jobject members, jlongArray output) {
    return invoke<jobject>(*env, [&] {
        auto& peer = coordination::schedulePeer(handle);
        auto status = rgn::CoordinationReplayStatus::invalid;
        const auto result = coordination::run(*env, peer, [&] {
            status = coordination::open(*env, peer, members, output);
            return status;
        });
        if (output && status == rgn::CoordinationReplayStatus::ready && !Call::current()->failed())
            coordination::publishProgress(*env, output, peer.progress);
        return result;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationReplay_approveValue(
    JNIEnv* env, jclass, jlong handle, jint member, jobject execution, jobject fresh) {
    return invoke<jobject>(*env, [&] {
        using Status = rgn::CoordinationReplayStatus;
        auto& peer = coordination::schedulePeer(handle);
        return coordination::run(*env, peer, [&] {
            if (!peer.replay || member < 0
                || static_cast<std::size_t>(member) >= peer.routes.size())
                return Status::invalid;
            const auto* current = coordination::authority(*env, execution);
            if (!current)
                return Status::stale;
            return peer.replay->cursor.approve(static_cast<std::size_t>(member),
                                               *current,
                                               movement::readObservation(*env, fresh),
                                               peer.work);
        });
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationReplay_settleValue(
    JNIEnv* env, jclass, jlong handle, jobject executions) {
    return invoke<jobject>(*env, [&] {
        auto& peer = coordination::schedulePeer(handle);
        return coordination::run(*env, peer, [&] {
            if (!peer.replay)
                return rgn::CoordinationReplayStatus::invalid;
            const auto current = coordination::members<const rgn::MovementExecution*>(
                *env,
                peer,
                executions,
                peer.routes.size(),
                "rgn/navigation/execution/MovementExecution",
                [&](jobject value) { return coordination::authority(*env, value); });
            return peer.replay->cursor.settle(current, peer.work);
        });
    });
}

JNIEXPORT jlong JNICALL Java_rgn_internal_jni_coordination_NativeCoordinationReplay_nextValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jlong>(*env, [&] {
        const auto& peer = coordination::schedulePeer(handle);
        return static_cast<jlong>(peer.replay ? peer.replay->cursor.nextSlot() : 0);
    });
}
