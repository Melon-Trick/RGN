// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rgn_jni_Foundation.h"
#include <jni/support/call.h>
#include <jni/support/global_reference.h>
#include <jni/support/query_context.h>
#include <rgn/movement/movement_builder.h>
#include <algorithm>
#include <atomic>
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <thread>

namespace rgn_java::jni_proof {
using namespace rgn;
using namespace rgn_java::jni;

MovementStatus resourceStatus(ResourceFailure failure) noexcept {
    switch (failure) {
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
std::atomic<jint> callbacks{};
class Pose final : public MovementPoseSampler {
public:
    Pose(JNIEnv& env, jclass type, jobject callback) : type_(env, type), callback_(env, callback) {
        dispatch_ = env.GetStaticMethodID(
            static_cast<jclass>(type_.get()), "dispatch", "(Lrgn/jni/Foundation$Pose;JJJDDJ)J");
        if (!dispatch_)
            throw std::runtime_error("Pose dispatch signature");
        ++callbacks;
    }
    ~Pose() override {
        --callbacks;
    }
    MovementPoseSample sample(SourceRevision model,
                              const MovementRequest& request,
                              double elapsed,
                              WorkContext& context) const override {
        auto* call = Call::current();
        if (!call || call->failed())
            return {MovementStatus::callbackFailure, {}};
        QueryScope loan(context);
        auto& env = call->environment();
        // At most the return/exception and refusal-class references are local.
        LocalFrame frame(env, 3);
        if (!frame.valid()) {
            call->capture(frame);
            return {MovementStatus::callbackFailure, {}};
        }
        const auto result =
            env.CallStaticLongMethod(static_cast<jclass>(type_.get()),
                                     dispatch_,
                                     callback_.get(),
                                     std::bit_cast<jlong>(model.revision),
                                     std::bit_cast<jlong>(request.initial.hostState),
                                     std::bit_cast<jlong>(request.terminal.hostState),
                                     elapsed,
                                     request.duration,
                                     loan.token());
        call->capture(frame);
        if (call->failed())
            return {MovementStatus::callbackFailure, {}};
        return {resourceStatus(loan.failure()), std::bit_cast<std::uint64_t>(result)};
    }

private:
    GlobalReference type_, callback_;
    jmethodID dispatch_{};
};
struct Model {
    std::shared_ptr<const MovementModel> value;
};
// Fixture handle addresses are private, owner-guarded Java state, never public IDs.
// Arbitrary reflection/forged native pointers are outside this internal test.
Model& model(jlong value) {
    return *reinterpret_cast<Model*>(static_cast<std::uintptr_t>(value));
}
jlong handle(Model* value) {
    return static_cast<jlong>(reinterpret_cast<std::uintptr_t>(value));
}
class FixtureWorld final : public MovementWorld {
public:
    SourceRevision revision() const noexcept override {
        return {7, 1};
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck
    validate(const MovementCandidate&, MovementTrajectory&, WorkContext&) override {
        // This computational fixture declares empty space; NOT a body/contact
        // adapter or evidence of Minecraft/Studio physical execution.
        return {MovementStatus::ready,
                MovementRefusal::none,
                MovementCoverage::wholeMovement,
                revision()};
    }
};
jobject outcome(JNIEnv& env,
                MovementStatus status,
                const MovementSample& sample,
                std::uint64_t work,
                std::size_t peak) {
    if (Call::current()->failed())
        return nullptr;
    const auto type = env.FindClass("rgn/jni/Foundation$Outcome");
    if (!type)
        return nullptr;
    const auto constructor = env.GetMethodID(type, "<init>", "(IDDJJJ)V");
    if (!constructor) {
        env.DeleteLocalRef(type);
        return nullptr;
    }
    const auto result = env.NewObject(type,
                                      constructor,
                                      static_cast<jint>(status),
                                      sample.position.x,
                                      sample.velocity.x,
                                      std::bit_cast<jlong>(sample.hostState),
                                      static_cast<jlong>(work),
                                      static_cast<jlong>(peak));
    env.DeleteLocalRef(type);
    return result;
}
} // namespace rgn_java::jni_proof
using namespace rgn_java::jni_proof;

JNIEXPORT jint JNICALL Java_rgn_jni_Foundation_liveCallbacks(JNIEnv*, jclass) {
    return callbacks.load();
}
JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_createModel(JNIEnv* env,
                                                            jclass type,
                                                            jobject callback) {
    return invoke<jlong>(*env, [&] {
        if (!callback) {
            raise(*env, "java/lang/NullPointerException", "Missing pose callback");
            return jlong{};
        }
        // Explicit fixture data; no production movement/default is introduced.
        rgn::MovementBuilder builder;
        builder.kinematics({10, 20, 10, 10}, rgn::MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(rgn::MovementContact::endpointSupport, rgn::EndpointSupport::any)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(std::nullopt);
        const auto built = builder.build({5, 3}, std::make_shared<Pose>(*env, type, callback));
        if (built.status != rgn::MovementStatus::ready)
            throw std::runtime_error("Native declaration refused");
        return handle(new Model{built.model});
    });
}
JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_shareModel(JNIEnv* env, jclass, jlong value) {
    return invoke<jlong>(*env, [&] { return handle(new Model{model(value).value}); });
}
JNIEXPORT void JNICALL Java_rgn_jni_Foundation_destroyModel(JNIEnv* env, jclass, jlong value) {
    invoke<jint>(*env, [&] {
        delete &model(value);
        return jint{};
    });
}
JNIEXPORT jobject JNICALL Java_rgn_jni_Foundation_evaluateModel(
    JNIEnv* env, jclass, jlong value, jdouble elapsed, jlong credits, jlong bytes) {
    return invoke<jobject>(*env, [&] {
        if (credits < 0 || bytes < 0
            || static_cast<std::uint64_t>(bytes) > std::numeric_limits<std::size_t>::max())
            throw std::invalid_argument("Invalid native limits");
        const auto& configured = *model(value).value;
        FixtureWorld world;
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        const rgn::MovementRequest request{
            {{0, 0, 0}, {}, {}, 11}, {{4, 0, 0}, {}, {}, 22}, {9}, 2};
        const auto prepared = rgn::prepareMovement(configured,
                                                   request,
                                                   world,
                                                   {static_cast<std::size_t>(bytes), 0, 0},
                                                   work,
                                                   *std::pmr::new_delete_resource());
        if (!prepared.candidate)
            return outcome(*env, prepared.status, {}, work.used(), prepared.statistics.peakBytes);
        const auto sampled = rgn::sampleMovement(configured,
                                                 *prepared.candidate,
                                                 elapsed,
                                                 world,
                                                 static_cast<std::size_t>(bytes),
                                                 work,
                                                 *std::pmr::new_delete_resource());
        return outcome(*env,
                       sampled.status,
                       sampled.sample,
                       work.used(),
                       std::max(prepared.statistics.peakBytes, sampled.statistics.peakBytes));
    });
}

JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_currentTokenForProbe(JNIEnv*, jclass) {
    const auto* scope = rgn_java::jni::QueryScope::current();
    return scope ? scope->token() : 0;
}
JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_echoValue(JNIEnv* env, jclass, jlong value) {
    return rgn_java::jni::invokeValue<jlong>(*env, [&] {
        if (!value)
            throw std::invalid_argument("Fixture value refused");
        return value;
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_jni_Foundation_reenterForProbe(JNIEnv* env, jclass) {
    return rgn_java::jni::invoke<jboolean>(*env, [] { return true; });
}
JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_probeRemaining(JNIEnv* env, jclass, jlong token) {
    auto* scope = rgn_java::jni::QueryScope::find(*env, token);
    return scope ? static_cast<jlong>(scope->context().work.limit() - scope->context().work.used())
                 : 0;
}
JNIEXPORT jboolean JNICALL Java_rgn_jni_Foundation_verifyWorkerRelease(JNIEnv* env, jclass type) {
    return rgn_java::jni::invoke<jboolean>(*env, [&] {
        const auto before = rgn_java::jni::GlobalReference::liveCount();
        {
            rgn_java::jni::GlobalReference reference(*env, type);
            std::thread retirement([reference = std::move(reference)] {});
            retirement.join();
        }
        return rgn_java::jni::GlobalReference::liveCount() == before;
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_jni_Foundation_verifyLocalFrames(JNIEnv* env,
                                                                     jclass,
                                                                     jint iterations) {
    return rgn_java::jni::invoke<jboolean>(*env, [&] {
        // N strings: O(N) VM calls/allocations, O(1) retained local references.
        // VM heap/GC residence is excluded; each native local frame is released.
        constexpr char marker[] = "frame";
        for (jint i = 0; i < iterations; ++i) {
            rgn_java::jni::LocalFrame frame(*env, 2);
            if (!frame.valid()) {
                rgn_java::jni::Call::current()->capture(frame);
                return false;
            }
            const auto value = env->NewStringUTF(marker);
            if (!value) {
                rgn_java::jni::Call::current()->capture(frame);
                return false;
            }
            const auto length = env->GetStringLength(value);
            rgn_java::jni::Call::current()->capture(frame);
            if (length != sizeof(marker) - 1)
                return false;
        }
        return true;
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_jni_Foundation_verifyNestedScopes(JNIEnv* env, jclass) {
    return rgn_java::jni::invoke<jboolean>(*env, [&] {
        rgn::WorkBudget work(10);
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        rgn_java::jni::QueryScope parent(context);
        {
            rgn_java::jni::SuspendedQueryScope suspended(parent);
            if (rgn_java::jni::QueryScope::current())
                return false;
            {
                rgn_java::jni::QueryScope child(context);
                if (child.token() == parent.token() || !child.context().work.consume(2))
                    return false;
            }
            if (rgn_java::jni::QueryScope::current())
                return false;
        }
        return rgn_java::jni::QueryScope::current() == &parent && work.used() == 2;
    });
}
