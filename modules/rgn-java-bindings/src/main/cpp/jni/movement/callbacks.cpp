// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "callbacks.h"
#include "context.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/global_reference.h"
#include "../support/objects.h"
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include <bit>

namespace rgn_java::jni::movement {
namespace {
using rgn::MovementStatus;
GlobalReference dispatchClass(JNIEnv& env) {
    const auto type =
        checked(env, env.FindClass("rgn/internal/jni/movement/NativeMovementCallbacks"));
    GlobalReference result(env, type);
    env.DeleteLocalRef(type);
    return result;
}
GlobalReference currentJavaThread(JNIEnv& env, jobject type) {
    const auto method = checked(
        env,
        env.GetStaticMethodID(static_cast<jclass>(type), "currentThread", "()Ljava/lang/Thread;"));
    const auto thread = checked(env, env.CallStaticObjectMethod(static_cast<jclass>(type), method));
    GlobalReference result(env, thread);
    env.DeleteLocalRef(thread);
    return result;
}
// Fixed two candidates and one result fit 96 local slots (including conversion
// intermediates). O(1) native stack/references per dispatch; no retained inputs,
// root map or JNIEnv. Host/VM/allocator work and B scratch blocks are excluded;
// QueryScope's O(B) metadata/cleanup is charged to the borrowed scratch resource.
class Dispatch {
public:
    Dispatch(JNIEnv& env, jobject callback)
        : type_(dispatchClass(env)), callback_(env, callback),
          thread_(currentJavaThread(env, type_.get())) {
        ownerCheck_ = method(env, "requireOwner", "(Ljava/lang/Thread;)V");
    }
    jmethodID method(JNIEnv& env, const char* name, const char* signature) const {
        return checked(env,
                       env.GetStaticMethodID(static_cast<jclass>(type_.get()), name, signature));
    }
    template <class Result, class Operation>
    Result call(Result failure, Operation&& operation) const noexcept {
        auto* owner = Call::current();
        if (!owner || owner->failed())
            return failure;
        auto& env = owner->environment();
        LocalFrame frame(env, 96);
        if (!frame.valid()) {
            owner->capture(frame);
            return failure;
        }
        auto result = invokeValue<Result>(env, [&] {
            // Java Thread identity survives carrier changes between calls.
            // A native thread ID would reject a valid virtual-thread owner.
            env.CallStaticVoidMethod(static_cast<jclass>(type_.get()), ownerCheck_, thread_.get());
            pending(env);
            return operation(env, static_cast<jclass>(type_.get()), callback_.get());
        });
        owner->capture(frame);
        return owner->failed() ? failure : result;
    }
    template <class Result, class Operation>
    Result scoped(rgn::WorkContext& context,
                  rgn::MovementWorld* world,
                  const rgn::MovementCandidate* candidate,
                  Result failure,
                  Operation&& operation) const noexcept {
        try {
            ModelScope scope(context, world, candidate);
            auto result = call(failure, [&](JNIEnv& env, jclass type, jobject callback) {
                return operation(env, type, callback, scope.query().token());
            });
            const auto status = scope.outcome(result.status);
            if (status != result.status) {
                failure.status = status;
                return failure;
            }
            return result;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure.status = MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure.status = MovementStatus::allocationFailure;
        } catch (const std::overflow_error&) {
            failure.status = MovementStatus::numericRange;
        } catch (...) {
            failure.status = MovementStatus::callbackFailure;
        }
        return failure;
    }

private:
    GlobalReference type_, callback_, thread_;
    jmethodID ownerCheck_{};
};
class PoseSampler final : public rgn::MovementPoseSampler {
public:
    PoseSampler(JNIEnv& env, jobject callback) : dispatch_(env, callback) {
        sample_ = dispatch_.method(
            env,
            "pose",
            "(Lrgn/movement/MovementPoseSampler;Lrgn/support/Revision;Lrgn/movement/MovementModel$Request;DJ)Lrgn/movement/MovementPoseSampler$Sample;");
    }
    rgn::MovementPoseSample sample(rgn::SourceRevision model,
                                   const rgn::MovementRequest& input,
                                   double elapsed,
                                   rgn::WorkContext& context) const override {
        return dispatch_.scoped(
            context,
            nullptr,
            nullptr,
            rgn::MovementPoseSample{MovementStatus::callbackFailure, {}},
            [&](JNIEnv& env, jclass type, jobject callback, jlong token) {
                const auto result = checked(env,
                                            env.CallStaticObjectMethod(type,
                                                                       sample_,
                                                                       callback,
                                                                       revision(env, model),
                                                                       request(env, input),
                                                                       elapsed,
                                                                       token));
                Record output(env, result);
                return rgn::MovementPoseSample{
                    movementStatus(env, output.object("status", "Lrgn/movement/MovementStatus;")),
                    std::bit_cast<std::uint64_t>(output.wide("hostState"))};
            });
    }

private:
    Dispatch dispatch_;
    jmethodID sample_{};
};
class HostModel final : public rgn::MovementModel {
public:
    HostModel(JNIEnv& env,
              rgn::SourceRevision revision,
              bool passive,
              jobject callback,
              jobject capabilities)
        : dispatch_(env, callback), capabilities_(env, capabilities), revision_(revision),
          passive_(passive) {
        predict_ = dispatch_.method(
            env,
            "predict",
            "(Lrgn/movement/HostMovementModel$Callbacks;Lrgn/movement/MovementModel$Request;Lrgn/geometry/Vec3;J)Lrgn/movement/HostMovementModel$Result;");
        sample_ = dispatch_.method(
            env,
            "sample",
            "(Lrgn/movement/HostMovementModel$Callbacks;Lrgn/movement/MovementModel$Candidate;DJZ)Lrgn/movement/HostMovementModel$Result;");
        bounds_ = dispatch_.method(
            env,
            "bounds",
            "(Lrgn/movement/HostMovementModel$Callbacks;Lrgn/movement/MovementModel$Candidate;DDJ)Lrgn/movement/HostMovementModel$Result;");
        advance_ =
            dispatch_.method(env, "advance", "(Lrgn/movement/HostMovementModel$Callbacks;DD)Z");
        cubic_ = dispatch_.method(
            env,
            "cubic",
            "(Lrgn/movement/HostMovementModel$Capabilities;Lrgn/movement/MovementModel$Candidate;)Lrgn/movement/HostMovementModel$CubicReference;");
        retarget_ = dispatch_.method(
            env,
            "retarget",
            "(Lrgn/movement/HostMovementModel$Capabilities;Lrgn/movement/MovementModel$Candidate;DLrgn/movement/MovementModel$Candidate;)Z");
    }
    rgn::SourceRevision revision() const noexcept override {
        return revision_;
    }
    bool passiveTranslation() const noexcept override {
        return passive_;
    }
    bool supportsAdvance(double begin, double end) const noexcept override {
        return dispatch_.call(false, [&](JNIEnv& env, jclass type, jobject callback) {
            const auto result = env.CallStaticBooleanMethod(type, advance_, callback, begin, end);
            pending(env);
            return result == JNI_TRUE;
        });
    }
    std::optional<rgn::MovementCubicReference>
    cubicReference(const rgn::MovementCandidate& value) const noexcept override {
        return dispatch_.call(std::optional<rgn::MovementCubicReference>{},
                              [&](JNIEnv& env, jclass type, jobject) {
                                  const auto result = env.CallStaticObjectMethod(
                                      type, cubic_, capabilities_.get(), candidate(env, value));
                                  pending(env);
                                  return reference(env, result, value);
                              });
    }
    bool permitsRetarget(const rgn::MovementCandidate& active,
                         double elapsed,
                         const rgn::MovementCandidate& replacement) const noexcept override {
        return dispatch_.call(false, [&](JNIEnv& env, jclass type, jobject) {
            const auto result = env.CallStaticBooleanMethod(type,
                                                            retarget_,
                                                            capabilities_.get(),
                                                            candidate(env, active),
                                                            elapsed,
                                                            candidate(env, replacement));
            pending(env);
            return result == JNI_TRUE;
        });
    }
    rgn::MovementPrediction predict(const rgn::MovementRequest& input,
                                    rgn::Vec3 gravity,
                                    rgn::WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, {}};
        return dispatch_.scoped(
            context,
            nullptr,
            nullptr,
            rgn::MovementPrediction{MovementStatus::callbackFailure, {}, {}},
            [&](JNIEnv& env, jclass type, jobject callback, jlong token)
                -> rgn::MovementPrediction {
                const auto result =
                    checked(env,
                            env.CallStaticObjectMethod(type,
                                                       predict_,
                                                       callback,
                                                       request(env, input),
                                                       geometry::vector(env, gravity),
                                                       token));
                Record output(env, result);
                const auto status =
                    callbackStatus(env, output.object("status", "Lrgn/support/Status;"));
                if (status.status != MovementStatus::ready)
                    return {status.status, status.refusal, {}};
                const auto configured = program(env, output.object("value", "Ljava/lang/Object;"));
                if (passive_
                    && (configured.initialVelocityChange != rgn::Vec3{}
                        || configured.terminalVelocityChange != rgn::Vec3{}))
                    return {MovementStatus::callbackFailure, {}, {}};
                return {MovementStatus::ready, {}, configured};
            });
    }
    rgn::MovementSampleResult sample(const rgn::MovementCandidate& value,
                                     double elapsed,
                                     rgn::WorkContext& context) const override {
        return evaluate(value, elapsed, context, nullptr);
    }
    rgn::MovementSampleResult sampleInWorld(const rgn::MovementCandidate& value,
                                            double elapsed,
                                            rgn::MovementWorld& world,
                                            rgn::WorkContext& context) const override {
        return evaluate(value, elapsed, context, &world);
    }
    rgn::MovementBoundsResult bounds(const rgn::MovementCandidate& value,
                                     double begin,
                                     double end,
                                     rgn::WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        return dispatch_.scoped(
            context,
            nullptr,
            &value,
            rgn::MovementBoundsResult{MovementStatus::callbackFailure, {}},
            [&](JNIEnv& env, jclass type, jobject callback, jlong token)
                -> rgn::MovementBoundsResult {
                const auto result =
                    checked(env,
                            env.CallStaticObjectMethod(
                                type, bounds_, callback, candidate(env, value), begin, end, token));
                Record output(env, result);
                const auto status =
                    callbackStatus(env, output.object("status", "Lrgn/support/Status;")).status;
                if (status != MovementStatus::ready)
                    return {status, {}};
                const auto resultBounds =
                    geometry::bounds(env, output.object("value", "Ljava/lang/Object;"));
                return resultBounds
                           ? rgn::MovementBoundsResult{MovementStatus::ready, resultBounds}
                           : rgn::MovementBoundsResult{MovementStatus::callbackFailure, {}};
            });
    }

private:
    rgn::MovementSampleResult evaluate(const rgn::MovementCandidate& value,
                                       double elapsed,
                                       rgn::WorkContext& context,
                                       rgn::MovementWorld* world) const {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        return dispatch_.scoped(
            context,
            world,
            &value,
            rgn::MovementSampleResult{MovementStatus::callbackFailure, {}},
            [&](JNIEnv& env, jclass type, jobject callback, jlong token)
                -> rgn::MovementSampleResult {
                const auto result =
                    checked(env,
                            env.CallStaticObjectMethod(type,
                                                       sample_,
                                                       callback,
                                                       candidate(env, value),
                                                       elapsed,
                                                       token,
                                                       static_cast<jboolean>(world != nullptr)));
                Record output(env, result);
                const auto status =
                    callbackStatus(env, output.object("status", "Lrgn/support/Status;")).status;
                if (status != MovementStatus::ready)
                    return {status, {}};
                const auto sampled =
                    movement::sample(env, output.object("value", "Ljava/lang/Object;"));
                return sampled ? rgn::MovementSampleResult{MovementStatus::ready, *sampled}
                               : rgn::MovementSampleResult{MovementStatus::callbackFailure, {}};
            });
    }
    Dispatch dispatch_;
    GlobalReference capabilities_;
    rgn::SourceRevision revision_;
    bool passive_;
    jmethodID predict_{}, sample_{}, bounds_{}, advance_{}, cubic_{}, retarget_{};
};
}
std::shared_ptr<const rgn::MovementPoseSampler> makePoseSampler(
    JNIEnv& env, jobject callback, const std::shared_ptr<std::pmr::memory_resource>& memory) {
    required(env, callback);
    if (!memory)
        throw std::invalid_argument("Missing movement allocation resource");
    return std::allocate_shared<PoseSampler>(
        rgn::SharedResourceAllocator<PoseSampler>(memory), env, callback);
}
std::shared_ptr<const rgn::MovementModel>
makeHostModel(JNIEnv& env,
              rgn::SourceRevision revision,
              bool passive,
              jobject callback,
              jobject capabilities,
              const std::shared_ptr<std::pmr::memory_resource>& memory) {
    required(env, callback);
    required(env, capabilities);
    if (!memory)
        throw std::invalid_argument("Missing movement allocation resource");
    return std::allocate_shared<HostModel>(rgn::SharedResourceAllocator<HostModel>(memory),
                                           env,
                                           revision,
                                           passive,
                                           callback,
                                           capabilities);
}
}
