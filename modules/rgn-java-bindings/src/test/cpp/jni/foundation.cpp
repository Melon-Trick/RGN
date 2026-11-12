// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rgn_jni_Foundation.h"
#include <jni/support/call.h>
#include <jni/support/global_reference.h>
#include <jni/support/query_context.h>
#include <jni/support/objects.h>
#include <jni/movement/callbacks.h>
#include <rgn/support/quota_resource.h>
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

struct Model {
    std::shared_ptr<const MovementModel> value;
    std::shared_ptr<QuotaResource> memory;
    bool hosted{};
};
// Fixture handle addresses are private, owner-guarded Java state, never public IDs.
// Arbitrary reflection/forged native pointers are outside this internal test.
Model& model(jlong value) {
    return *reinterpret_cast<Model*>(static_cast<std::uintptr_t>(value));
}
jobject publish(JNIEnv& env, std::unique_ptr<Model> value) {
    return publishPeer(env, std::move(value), [&](jlong address) {
        return construct(env, "rgn/jni/Foundation$Model", "(J)V", address);
    });
}
MovementRequest input(const Model& value) {
    const Vec3 velocity = value.hosted ? Vec3{2, 0, 0} : Vec3{};
    return {{{0, 0, 0}, velocity, MovementSupport{0}, 11},
            {{4, 0, 0}, velocity, {}, 22},
            {std::uint64_t{1} << 63 | 9},
            2};
}
class FixtureWorld final : public MovementWorld {
public:
    explicit FixtureWorld(int mode = 0) : mode_(mode) {}
    SourceRevision revision() const noexcept override {
        return version_;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementPoseSample samplePose(SourceRevision,
                                  const MovementRequest& request,
                                  double elapsed,
                                  WorkContext& context) override {
        QueryScope nested(context);
        if (mode_ == 1)
            ++version_.revision;
        if (mode_ == 2)
            return {MovementStatus::missingData, {}};
        if (mode_ == 3)
            throw std::runtime_error("fixture physical producer failure");
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        return {MovementStatus::ready,
                elapsed == 0                  ? request.initial.hostState
                : elapsed == request.duration ? request.terminal.hostState
                                              : (std::uint64_t{1} << 63) + 13};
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

private:
    int mode_;
    SourceRevision version_{7, 1};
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

JNIEXPORT jint JNICALL Java_rgn_jni_Foundation_liveReferences(JNIEnv*, jclass) {
    return static_cast<jint>(GlobalReference::liveCount());
}
JNIEXPORT jobject JNICALL Java_rgn_jni_Foundation_createModel(JNIEnv* env,
                                                              jclass,
                                                              jobject callback,
                                                              jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        required(*env, callback);
        if (maximumBytes < 0)
            throw std::invalid_argument("Negative fixture quota");
        auto memory = std::make_shared<QuotaResource>(static_cast<std::size_t>(maximumBytes),
                                                      *std::pmr::new_delete_resource());
        MovementBuilder builder;
        builder.kinematics({10, 20, 10, 10}, MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(MovementContact::endpointSupport, EndpointSupport::any)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(std::nullopt);
        const auto built =
            builder.build({5, 3}, movement::makePoseSampler(*env, callback, memory), memory);
        if (built.status == MovementStatus::memoryLimit)
            throw QuotaResource::LimitExceeded();
        if (built.status == MovementStatus::allocationFailure)
            throw std::bad_alloc();
        if (!built.model)
            throw std::runtime_error("Native declaration refused");
        return publish(*env, std::make_unique<Model>(Model{built.model, memory, false}));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_jni_Foundation_createHost(
    JNIEnv* env, jclass, jobject callback, jobject capabilities, jlong maximumBytes) {
    return invoke<jobject>(*env, [&] {
        if (maximumBytes < 0)
            throw std::invalid_argument("Negative fixture quota");
        auto memory = std::make_shared<QuotaResource>(static_cast<std::size_t>(maximumBytes),
                                                      *std::pmr::new_delete_resource());
        auto configured =
            movement::makeHostModel(*env, {5, 3}, false, callback, capabilities, memory);
        return publish(*env, std::make_unique<Model>(Model{std::move(configured), memory, true}));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_jni_Foundation_shareModel(JNIEnv* env, jclass, jlong value) {
    return invoke<jobject>(*env,
                           [&] { return publish(*env, std::make_unique<Model>(model(value))); });
}
JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_modelBytes(JNIEnv* env, jclass, jlong value) {
    return invoke<jlong>(*env, [&] { return static_cast<jlong>(model(value).memory->resident()); });
}
JNIEXPORT jboolean JNICALL Java_rgn_jni_Foundation_modelCapabilities(JNIEnv* env,
                                                                     jclass,
                                                                     jlong value) {
    return invoke<jboolean>(*env, [&] {
        auto& configured = model(value);
        FixtureWorld world;
        WorkBudget work(1000);
        const auto prepared = prepareMovement(*configured.value,
                                              input(configured),
                                              world,
                                              {65536, 0, 0},
                                              work,
                                              *std::pmr::new_delete_resource());
        return prepared.candidate && configured.value->cubicReference(*prepared.candidate)
               && configured.value->supportsAdvance(0, 1)
               && !configured.value->supportsAdvance(0, .5)
               && configured.value->permitsRetarget(*prepared.candidate, 1, *prepared.candidate);
    });
}
JNIEXPORT void JNICALL Java_rgn_jni_Foundation_destroyModel(JNIEnv* env, jclass, jlong value) {
    invoke<jint>(*env, [&] {
        delete &model(value);
        return jint{};
    });
}
JNIEXPORT jobject JNICALL Java_rgn_jni_Foundation_evaluateModel(
    JNIEnv* env, jclass, jlong value, jdouble elapsed, jlong credits, jlong bytes, jint worldMode) {
    return invoke<jobject>(*env, [&] {
        if (credits < 0 || bytes < 0
            || static_cast<std::uint64_t>(bytes) > std::numeric_limits<std::size_t>::max())
            throw std::invalid_argument("Invalid native limits");
        const auto& peer = model(value);
        const auto& configured = *peer.value;
        FixtureWorld world(worldMode);
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        const auto request = input(peer);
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
