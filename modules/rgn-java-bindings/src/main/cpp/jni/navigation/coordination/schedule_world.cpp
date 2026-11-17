// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "schedule_world.h"
#include "../values.h"
#include "../../movement/values.h"
#include "../../support/query_context.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>

namespace rgn_java::jni::navigation::coordination {
namespace {
using Availability = rgn::SearchSourceStatus;
}

jobject slotValue(JNIEnv& env, const rgn::CoordinationSlot& slot) {
    const auto count = static_cast<jsize>(slot.progress.size());
    const auto progress = checked(env, env.NewLongArray(count));
    const auto moving = checked(env, env.NewBooleanArray(count));
    // For N members, O(N) projection into two detached JVM arrays. Fixed
    // blocking keeps bridge stack O(1); there is no native allocation or
    // retained slot payload. Caller charges the member projection first.
    std::array<jlong, 32> steps;
    std::array<jboolean, steps.size()> motion;
    for (jsize start = 0; start < count;) {
        const auto length = std::min(static_cast<jsize>(steps.size()), count - start);
        for (jsize offset = 0; offset < length; ++offset) {
            const auto member = static_cast<std::size_t>(start + offset);
            steps[offset] = std::bit_cast<jlong>(slot.progress[member]);
            motion[offset] = slot.moves(member) ? JNI_TRUE : JNI_FALSE;
        }
        env.SetLongArrayRegion(progress, start, length, steps.data());
        pending(env);
        env.SetBooleanArrayRegion(moving, start, length, motion.data());
        pending(env);
        start += length;
    }
    return construct(env,
                     "rgn/coordination/CoordinationSchedule$Slot",
                     "(JDD[J[Z)V",
                     std::bit_cast<jlong>(slot.index),
                     slot.begin,
                     slot.end,
                     progress,
                     moving);
}

ScheduleWorld::ScheduleWorld(JNIEnv& env, jobject world, std::size_t maximumCallbackBytes)
    : dispatch_(
          env, world, "rgn/internal/jni/coordination/NativeCoordinationSchedule$Callbacks", 48),
      maximumCallbackBytes_(maximumCallbackBytes),
      revision_(dispatch_.method(
          env,
          "revision",
          "(Lrgn/coordination/CoordinationSchedule$World;)Lrgn/support/Revision;")),
      exhaustion_(dispatch_.method(
          env,
          "exhaustion",
          "(Lrgn/coordination/CoordinationSchedule$World;)Lrgn/navigation/search/SearchSpace$Availability;")),
      check_(dispatch_.method(
          env,
          "check",
          "(Lrgn/coordination/CoordinationSchedule$World;Lrgn/coordination/CoordinationSchedule$Slot;J)Lrgn/coordination/CoordinationSchedule$Check;")) {
}

rgn::SourceRevision ScheduleWorld::revision() const noexcept {
    return dispatch_.call(rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject world) {
        return movement::readRevision(
            env, checked(env, env.CallStaticObjectMethod(type, revision_, world)));
    });
}

Availability ScheduleWorld::exhaustionStatus() const noexcept {
    return dispatch_.call(
        Availability::callbackFailure, [&](JNIEnv& env, jclass type, jobject world) {
            return readAvailability(
                env, checked(env, env.CallStaticObjectMethod(type, exhaustion_, world)));
        });
}

rgn::CoordinationSlotCheck ScheduleWorld::check(const rgn::CoordinationSlot& slot,
                                                rgn::WorkContext& parent) {
    const auto members = slot.progress.size();
    if (!parent.work.consume(1 + members))
        return {Availability::workLimit, false};
    constexpr auto fixed = sizeof(slot.index) + sizeof(slot.begin) + sizeof(slot.end)
                           + sizeof(rgn::CoordinationSlotCheck);
    constexpr auto element = sizeof(jlong) + sizeof(jboolean);
    if (maximumCallbackBytes_ < fixed || members > (maximumCallbackBytes_ - fixed) / element)
        return {Availability::memoryLimit, false};
    rgn::QuotaResource memory(maximumCallbackBytes_ - fixed - members * element, parent.memory);
    rgn::WorkContext child{parent.work, memory};
    QueryScope scope(child);
    const auto result = dispatch_.call(
        rgn::CoordinationSlotCheck{Availability::callbackFailure, false},
        [&](JNIEnv& env, jclass type, jobject world) {
            const auto value = env.CallStaticObjectMethod(
                type, check_, world, slotValue(env, slot), scope.token());
            pending(env);
            if (scope.failure() != ResourceFailure::none)
                return rgn::CoordinationSlotCheck{Availability::callbackFailure, false};
            Record reply(env, value);
            const auto status = readAvailability(
                env, reply.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
            const auto admissible = reply.flag("admissible");
            return status != Availability::ready && admissible
                       ? rgn::CoordinationSlotCheck{Availability::invalid, false}
                       : rgn::CoordinationSlotCheck{status, admissible};
        });
    if (parent.work.exhausted())
        return {Availability::workLimit, false};
    if (scope.failure() == ResourceFailure::allocationFailure)
        return {Availability::allocationFailure, false};
    if (scope.failure() == ResourceFailure::memoryLimit)
        return {Availability::memoryLimit, false};
    return result;
}
}
