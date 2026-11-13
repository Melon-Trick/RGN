// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_movement_NativeModelView.h"
#include <rgn/support/quota_resource.h>
#include <bit>

namespace rgn_java::jni::movement {
const rgn::MovementModel& ModelScope::selectedModel() const {
    if (!model_)
        throw std::logic_error("No selected model in this callback");
    return *model_;
}
rgn::MovementPrediction ModelScope::predict(const rgn::MovementRequest& request,
                                            rgn::Vec3 gravity) {
    auto result = rgn::MovementPrediction{outcome(rgn::MovementStatus::ready), {}, {}};
    if (result.status != rgn::MovementStatus::ready)
        return result;
    try {
        const auto& model = selectedModel();
        SuspendedQueryScope suspended(query_);
        result = model.predict(request, gravity, query_.context());
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        result.status = rgn::MovementStatus::memoryLimit;
    } catch (const std::bad_alloc&) {
        result.status = rgn::MovementStatus::allocationFailure;
    } catch (...) {
        result.status = rgn::MovementStatus::callbackFailure;
    }
    latch(result.status);
    result.status = outcome(result.status);
    return result;
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeModelView_infoValue(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong token) {
    return invokeValue<jobject>(*env, [&] {
        const auto& model = movement::ModelScope::find(*env, token).selectedModel();
        return construct(*env,
                         "rgn/internal/jni/movement/NativeModelView$Info",
                         "(Lrgn/support/Revision;Z)V",
                         movement::revision(*env, model.revision()),
                         jboolean(model.passiveTranslation()));
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_movement_NativeModelView_advanceValue(
    JNIEnv* env, jclass, jlong token, jdouble begin, jdouble end) {
    return invokeValue<jboolean>(*env, [&] {
        auto& scope = movement::ModelScope::find(*env, token);
        const auto& model = scope.selectedModel();
        // A pure host capability callback has no child grant. Mask the parent
        // throughout it, just as predict masks it during its scoped child query.
        // O(1) time/stack, no new credits or retained view; host cost excluded.
        SuspendedQueryScope suspended(scope.query());
        return model.supportsAdvance(begin, end);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeModelView_predictValue(
    JNIEnv* env, jclass, jlong token, jobject request, jobject gravity) {
    return invokeValue<jobject>(*env, [&] {
        auto& scope = movement::ModelScope::find(*env, token);
        const auto result =
            scope.predict(movement::readRequest(*env, request), geometry::vector(*env, gravity));
        const auto& p = result.program;
        // Fixed program snapshot: O(1) conversion, no candidate/model/authority
        // fabricated or retained. Native prediction uses the parent's real grant.
        const auto program =
            result.status == rgn::MovementStatus::ready
                ? construct(*env,
                            "rgn/movement/HostMovementModel$Program",
                            "(Lrgn/geometry/Vec3;Lrgn/geometry/Vec3;DILrgn/movement/Contact;J)V",
                            geometry::vector(*env, p.initialVelocityChange),
                            geometry::vector(*env, p.terminalVelocityChange),
                            p.cost,
                            jint(p.priority),
                            movement::contactValue(*env, p.contact),
                            std::bit_cast<jlong>(p.extension))
                : nullptr;
        return construct(
            *env,
            "rgn/internal/jni/movement/NativeModelView$Prediction",
            "(Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;Ljava/util/Optional;)V",
            movement::movementStatus(*env, result.status),
            movement::refusal(*env, result.refusal),
            optional(*env, program));
    });
}
