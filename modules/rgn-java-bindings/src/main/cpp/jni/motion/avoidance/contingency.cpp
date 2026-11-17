// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "contingency.h"
#include "../../geometry/values.h"
#include "../../movement/context.h"
#include "../../movement/values.h"
#include "../../support/query_context.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::avoidance {
namespace {
rgn::MovementContingencyDescription description(JNIEnv& env, jobject value) {
    Record input(env, value);
    Record metadata(env,
                    input.object("description", "Lrgn/motion/avoidance/Contingency$Description;"));
    return {movement::readRevision(env, metadata.object("revision", "Lrgn/support/Revision;")),
            movement::readObservation(env,
                                      metadata.object("observation", "Lrgn/movement/Observation;")),
            std::bit_cast<std::uint64_t>(metadata.wide("receiptSequence")),
            metadata.number("switchOffset"),
            metadata.number("coverage")};
}
jobject source(JNIEnv& env, jobject value) {
    Record input(env, value);
    return input.object("source", "Lrgn/motion/avoidance/Contingency$Source;");
}
}
Branch::Branch(JNIEnv& env, jobject value, std::size_t maximumCallbackBytes)
    : description_(avoidance::description(env, value)),
      dispatch_(env,
                source(env, value),
                "rgn/internal/jni/motion/avoidance/NativeContingencyCallbacks",
                96),
      maximumCallbackBytes_(maximumCallbackBytes) {
    bounds_ = dispatch_.method(
        env,
        "bounds",
        "(Lrgn/motion/avoidance/Contingency$Source;DDJ)Lrgn/motion/avoidance/Contingency$Result;");
}
rgn::MovementBoundsResult Branch::bounds(double begin, double end, rgn::WorkContext& parent) const {
    using Kind = rgn::MovementStatus;
    const auto fail = [](Kind kind) { return rgn::MovementBoundsResult{kind, {}}; };
    // O(1) conversion/metadata per bounds query; host bounds work is excluded.
    // A callback can consume only this SAME native grant and capped scratch.
    // Payload/QueryScope allocation records are charged, VM/global-ref and
    // allocator metadata excluded. No sampling or geometric calculation here.
    constexpr auto payload = sizeof(double) * 2 + sizeof(rgn::MovementBoundsResult);
    if (maximumCallbackBytes_ < payload)
        return fail(Kind::memoryLimit);
    if (!parent.work.consume(1))
        return fail(Kind::workLimit);
    rgn::QuotaResource memory(maximumCallbackBytes_ - payload, parent.memory);
    rgn::WorkContext context{parent.work, memory};
    std::optional<SuspendedQueryScope> suspended;
    if (auto* previous = QueryScope::current())
        suspended.emplace(*previous);
    QueryScope scope(context);
    auto result = dispatch_.call(
        fail(Kind::callbackFailure), [&](JNIEnv& env, jclass type, jobject callback) {
            const auto response =
                env.CallStaticObjectMethod(type, bounds_, callback, begin, end, scope.token());
            pending(env);
            if (const auto failure = movement::resourceStatus(scope.failure());
                failure != Kind::ready)
                return fail(failure);
            Record output(env, response);
            const auto kind = movement::movementStatus(
                env, output.object("detail", "Lrgn/movement/MovementStatus;"));
            if (kind != Kind::ready)
                return fail(kind);
            const auto value = optionalValue(env, output.object("bounds", "Ljava/util/Optional;"));
            if (value) {
                const auto expected = checked(env, env.FindClass("rgn/geometry/Bounds"));
                requireInstance(env, value, expected);
                env.DeleteLocalRef(expected);
            }
            const auto bounds = value ? geometry::bounds(env, value) : std::nullopt;
            return bounds ? rgn::MovementBoundsResult{Kind::ready, bounds}
                          : fail(Kind::callbackFailure);
        });
    const auto failure = movement::resourceStatus(scope.failure());
    if (failure != Kind::ready)
        result = fail(failure);
    return result;
}
}
