// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "trajectory.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_movement_NativeTrajectory.h"
#include <rgn/movement/anchor_boundary.h>
#include <rgn/support/quota_resource.h>
#include <cmath>

namespace rgn_java::jni::movement {
using rgn::MovementStatus;
thread_local TrajectoryScope* TrajectoryScope::active{};
TrajectoryScope::TrajectoryScope(rgn::MovementTrajectory& trajectory,
                                 const rgn::MovementCandidate& candidate,
                                 rgn::WorkContext& context)
    : query_(context), trajectory_(trajectory), source_(candidate.sourceRevision()),
      previous_(std::exchange(active, this)) {}
TrajectoryScope::~TrajectoryScope() {
    active = previous_;
}
TrajectoryScope& TrajectoryScope::find(JNIEnv& env, jlong token) {
    const auto query = QueryScope::find(env, token);
    pending(env);
    if (!active || &active->query_ != query) {
        raise(env, "java/lang/IllegalStateException", "Expired physical trajectory");
        throw JavaException{};
    }
    return *active;
}
void TrajectoryScope::latch(MovementStatus value) noexcept {
    if (failure_ == MovementStatus::ready && value != MovementStatus::ready
        && value != MovementStatus::refused && value != MovementStatus::unsupported)
        failure_ = value;
}
MovementStatus TrajectoryScope::outcome(MovementStatus value) const noexcept {
    const auto resource = resourceStatus(query_.failure());
    return resource != MovementStatus::ready   ? resource
           : failure_ != MovementStatus::ready ? failure_
                                               : value;
}
namespace {
template <class Result, class Operation>
Result guarded(TrajectoryScope& scope, Result failure, Operation&& operation) {
    // O(1) scoped borrow/guard; the existing kernel owns query work and scratch.
    // Expected refusals remain diagnostics; ignored resource/producer failures latch.
    return scope.run(failure, [&](auto& trajectory, auto& context) {
        try {
            return operation(trajectory, context);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure.status = MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure.status = MovementStatus::allocationFailure;
        } catch (...) {
            failure.status = MovementStatus::callbackFailure;
        }
        return failure;
    });
}
jobject result(JNIEnv& env, MovementStatus status, jobject value) {
    if (Call::current()->failed()) {
        Call::current()->rethrow();
        throw JavaException{};
    }
    return construct(env,
                     "rgn/movement/MovementTrajectory$Query",
                     "(Lrgn/support/Status;Lrgn/movement/MovementStatus;Ljava/util/Optional;)V",
                     publicStatus(env, status),
                     movementStatus(env, status),
                     optional(env, value));
}
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
using rgn::MovementStatus;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeTrajectory_sampleValue(
    JNIEnv* env, jclass, jlong token, jdouble elapsed) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = movement::TrajectoryScope::find(*env, token);
        const auto result = movement::guarded(
            scope,
            rgn::MovementSampleResult{MovementStatus::callbackFailure, {}},
            [&](auto& trajectory, auto&) {
                if (!std::isfinite(elapsed) || elapsed < 0 || elapsed > trajectory.duration())
                    return rgn::MovementSampleResult{MovementStatus::invalidInput, {}};
                auto value = trajectory.sample(elapsed);
                if (value.status == MovementStatus::ready
                    && (!value.sample.position.finite() || !value.sample.velocity.finite()
                        || !value.sample.acceleration.finite()))
                    value.status = MovementStatus::invalidInput;
                return value;
            });
        return movement::result(*env,
                                result.status,
                                result.status == MovementStatus::ready
                                    ? movement::sample(*env, result.sample)
                                    : nullptr);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeTrajectory_boundsValue(
    JNIEnv* env, jclass, jlong token, jdouble begin, jdouble end) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = movement::TrajectoryScope::find(*env, token);
        const auto result = movement::guarded(
            scope,
            rgn::MovementBoundsResult{MovementStatus::callbackFailure, {}},
            [&](auto& trajectory, auto&) {
                if (!std::isfinite(begin) || !std::isfinite(end) || begin < 0 || end < begin
                    || end > trajectory.duration())
                    return rgn::MovementBoundsResult{MovementStatus::invalidInput, {}};
                auto value = trajectory.bounds(begin, end);
                if (value.status == MovementStatus::ready && !value.bounds)
                    value.status = MovementStatus::invalidInput;
                return value;
            });
        return movement::result(*env,
                                result.status,
                                result.status == MovementStatus::ready
                                    ? rgn_java::jni::geometry::bounds(*env, *result.bounds)
                                    : nullptr);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeTrajectory_boundaryValue(
    JNIEnv* env, jclass, jlong token, jobject boundary) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = movement::TrajectoryScope::find(*env, token);
        Record input(*env, boundary);
        const auto maximum = input.wide("maximumSubdivision");
        if (maximum < 0)
            throw std::invalid_argument("Negative subdivision");
        const rgn::MovementAnchorBoundary check{
            rgn_java::jni::geometry::vector(*env, input.object("center", "Lrgn/geometry/Vec3;")),
            input.number("radius"),
            static_cast<std::size_t>(maximum),
            movement::readRevision(*env, input.object("source", "Lrgn/support/Revision;"))};
        const auto result = movement::guarded(
            scope,
            rgn::MovementBodyCheck{MovementStatus::callbackFailure, {}, {}, scope.source()},
            [&](auto& trajectory, auto& context) {
                return rgn::checkAnchorBoundary(check, scope.source(), trajectory, context);
            });
        const auto diagnostic = construct(
            *env,
            "rgn/movement/MovementTrajectory$Check",
            "(Lrgn/movement/MovementRefusal;Lrgn/movement/MovementCoverage;Lrgn/support/Revision;)V",
            movement::refusal(*env, result.refusal),
            enumValue(*env,
                      "rgn/movement/MovementCoverage",
                      result.coverage == rgn::MovementCoverage::wholeMovement ? "WHOLE_MOVEMENT"
                                                                              : "ENDPOINTS",
                      "Lrgn/movement/MovementCoverage;"),
            movement::revision(*env, result.source));
        return movement::result(*env, result.status, diagnostic);
    });
}
