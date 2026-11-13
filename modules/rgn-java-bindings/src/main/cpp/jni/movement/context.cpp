// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_movement_NativeMovementCallbacks.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <utility>

namespace rgn_java::jni::movement {
using rgn::MovementStatus;
namespace {
thread_local ModelScope* activeModel{};
}
MovementStatus resourceStatus(ResourceFailure value) noexcept {
    switch (value) {
        case ResourceFailure::none:
            return MovementStatus::ready;
        case ResourceFailure::workLimit:
            return MovementStatus::workLimit;
        case ResourceFailure::memoryLimit:
            return MovementStatus::memoryLimit;
        case ResourceFailure::allocationFailure:
            return MovementStatus::allocationFailure;
    }
    return MovementStatus::callbackFailure;
}
ModelScope::ModelScope(rgn::WorkContext& context,
                       rgn::MovementWorld* world,
                       const rgn::MovementCandidate* candidate,
                       const rgn::MovementModel* model)
    : query_(context), world_(world), candidate_(candidate), model_(model),
      previous_(std::exchange(activeModel, this)) {}
ModelScope::~ModelScope() {
    activeModel = previous_;
}
ModelScope& ModelScope::find(JNIEnv& env, jlong token) {
    auto* scope = QueryScope::find(env, token);
    pending(env);
    if (!activeModel || &activeModel->query_ != scope) {
        raise(env, "java/lang/IllegalStateException", "Expired physical model view");
        throw JavaException{};
    }
    return *activeModel;
}
void ModelScope::latch(MovementStatus value) noexcept {
    if (failure_ == MovementStatus::ready && value != MovementStatus::ready
        && value != MovementStatus::refused && value != MovementStatus::unsupported)
        failure_ = value;
}
MovementStatus ModelScope::outcome(MovementStatus value) const noexcept {
    const auto resource = resourceStatus(query_.failure());
    return resource != MovementStatus::ready   ? resource
           : failure_ != MovementStatus::ready ? failure_
                                               : value;
}
MovementStatus ModelScope::inspect(rgn::SourceRevision& revision, rgn::Vec3& gravity) noexcept {
    auto status = outcome(MovementStatus::ready);
    if (status == MovementStatus::ready) {
        if (!world_ || !candidate_)
            status = MovementStatus::unsupported;
        else if (world_->revision() != candidate_->sourceRevision())
            status = MovementStatus::stale;
        else {
            gravity = world_->gravity();
            revision = candidate_->sourceRevision();
            status = !gravity.finite()                ? MovementStatus::invalidInput
                     : world_->revision() != revision ? MovementStatus::stale
                                                      : MovementStatus::ready;
        }
    }
    latch(status);
    if (status != MovementStatus::ready) {
        revision = {};
        gravity = {};
    }
    return outcome(status);
}
rgn::MovementPoseSample ModelScope::pose(double elapsed) noexcept {
    auto status = outcome(MovementStatus::ready);
    rgn::MovementPoseSample result{status, {}};
    if (status == MovementStatus::ready) {
        if (!world_ || !candidate_)
            status = MovementStatus::unsupported;
        else if (!std::isfinite(elapsed) || elapsed < 0 || elapsed > candidate_->request().duration)
            status = MovementStatus::invalidInput;
        else if (world_->revision() != candidate_->sourceRevision())
            status = MovementStatus::stale;
        else {
            try {
                // A nested physical query masks this borrow, retains its payload,
                // and shares the SAME native credits/scratch; no owner reentry.
                SuspendedQueryScope suspended(query_);
                result = world_->samplePose(
                    candidate_->modelRevision(), candidate_->request(), elapsed, query_.context());
                status = world_->revision() == candidate_->sourceRevision() ? result.status
                                                                            : MovementStatus::stale;
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                status = MovementStatus::memoryLimit;
            } catch (const std::bad_alloc&) {
                status = MovementStatus::allocationFailure;
            } catch (...) {
                status = MovementStatus::callbackFailure;
            }
        }
    }
    latch(status);
    status = outcome(status);
    return {status, status == MovementStatus::ready ? result.hostState : 0};
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativeMovementCallbacks_metadata(JNIEnv* env, jclass, jlong token) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = movement::ModelScope::find(*env, token);
        rgn::SourceRevision source;
        rgn::Vec3 gravity;
        if (scope.inspect(source, gravity) != rgn::MovementStatus::ready) {
            raise(*env, "java/lang/IllegalStateException", "Physical model metadata unavailable");
            throw JavaException{};
        }
        return construct(*env,
                         "rgn/movement/MovementWorld$Metadata",
                         "(Lrgn/support/Revision;Lrgn/geometry/Vec3;)V",
                         movement::revision(*env, source),
                         rgn_java::jni::geometry::vector(*env, gravity));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeMovementCallbacks_samplePose(
    JNIEnv* env, jclass, jlong token, jdouble elapsed) {
    return invokeValue<jobject>(*env, [&] {
        const auto result = movement::ModelScope::find(*env, token).pose(elapsed);
        if (auto* call = Call::current(); call && call->failed()) {
            call->rethrow();
            throw JavaException{};
        }
        return construct(
            *env,
            "rgn/movement/MovementWorld$PoseSample",
            "(Lrgn/support/Status;Lrgn/movement/MovementStatus;Ljava/util/OptionalLong;)V",
            movement::publicStatus(*env, result.status),
            movement::movementStatus(*env, result.status),
            movement::optionalLong(*env,
                                   result.status == rgn::MovementStatus::ready
                                       ? std::optional{result.hostState}
                                       : std::nullopt));
    });
}
