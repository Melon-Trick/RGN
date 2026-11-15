// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "bounds_trajectory.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/objects.h"

namespace rgn_java::jni::movement {
BoundsTrajectory::BoundsTrajectory(const rgn::MovementState& initial,
                                   rgn::MovementState terminal,
                                   double duration,
                                   rgn::WorkContext& context,
                                   jobject callback,
                                   jmethodID query) noexcept
    : EndpointTrajectory(initial, terminal, duration, context), callback_(callback), query_(query) {
}

jmethodID BoundsTrajectory::method(JNIEnv& env) {
    const auto type =
        checked(env, env.FindClass("rgn/motion/avoidance/SeparationProof$BoundsQuery"));
    const auto query =
        checked(env,
                env.GetMethodID(
                    type, "bounds", "(DDJ)Lrgn/motion/avoidance/SeparationProof$BoundsResult;"));
    env.DeleteLocalRef(type);
    return query;
}

rgn::MovementBoundsResult
BoundsTrajectory::enclose(double begin, double end, rgn::WorkContext& context) {
    using Status = rgn::MovementStatus;
    auto& call = *Call::current();
    auto& env = call.environment();
    if (call.failed())
        return {Status::callbackFailure, {}};
    // One bounded record per callback, O(1) local references and native stack.
    // Host work is debited on the exact grant used by the continuous proof.
    LocalFrame frame(env, 40);
    rgn::MovementBoundsResult result{Status::callbackFailure, {}};
    if (frame.valid()) {
        result = invokeValue<rgn::MovementBoundsResult>(env, [&]() -> rgn::MovementBoundsResult {
            const auto available = context.work.limit() - context.work.used();
            const auto output =
                env.CallObjectMethod(callback_, query_, begin, end, static_cast<jlong>(available));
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
            const auto decoded = callbackStatus(env, code);
            switch (decoded.status) {
                case Status::ready:
                    return {Status::ready,
                            geometry::bounds(env, value.object("bounds", "Lrgn/geometry/Bounds;"))};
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
}
