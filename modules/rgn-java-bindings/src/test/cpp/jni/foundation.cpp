// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "rgn_jni_Foundation.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <atomic>
#include <bit>
#include <cassert>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <stdexcept>
#include <vector>

namespace rgn_java::jni_proof {
using namespace rgn;

// This fixture deliberately permits only Java-owned, confined handles. Every last
// release occurs inside an Entry, on its Java owner thread. Native worker dispatch
// and JVM shutdown are NOT qualified by this proof; no JNIEnv survives an Entry.
class Entry;
thread_local Entry* currentEntry{};
class Entry {
public:
    explicit Entry(JNIEnv& env) : env_(env) {
        assert(!currentEntry);
        currentEntry = this;
    }
    ~Entry() {
        currentEntry = nullptr;
    }
    JNIEnv& environment() const noexcept {
        return env_;
    }
    void capture() noexcept {
        if (env_.ExceptionCheck()) {
            const auto error = env_.ExceptionOccurred();
            env_.ExceptionClear();
            if (!cause_)
                cause_ = error;
            else
                env_.DeleteLocalRef(error);
        }
    }
    bool failed() const noexcept {
        return cause_ != nullptr;
    }
    void rethrow() noexcept {
        if (cause_)
            env_.Throw(cause_);
    }

private:
    JNIEnv& env_;
    jthrowable cause_{};
};
void raise(JNIEnv& env, const char* type, const char* message) noexcept {
    if (env.ExceptionCheck())
        return;
    const auto klass = env.FindClass(type);
    if (klass) {
        env.ThrowNew(klass, message);
        env.DeleteLocalRef(klass);
    }
}
template <class Result, class Function>
Result invoke(JNIEnv& env, Function operation) noexcept {
    if (currentEntry) {
        raise(env, "java/lang/IllegalStateException", "Reentrant native owner operation");
        return {};
    }
    Entry entry(env);
    try {
        auto result = operation();
        entry.rethrow();
        return result;
    } catch (const std::bad_alloc&) {
        if (entry.failed())
            entry.rethrow();
        else
            raise(env, "java/lang/OutOfMemoryError", "Native allocation failed");
    } catch (const std::exception& error) {
        if (entry.failed())
            entry.rethrow();
        else
            raise(env, "java/lang/IllegalStateException", error.what());
    } catch (...) {
        if (entry.failed())
            entry.rethrow();
        else
            raise(env, "java/lang/IllegalStateException", "Unknown native failure");
    }
    return {};
}
class Reference {
public:
    explicit Reference(jobject source) : value_(currentEntry->environment().NewGlobalRef(source)) {
        if (!value_)
            throw std::bad_alloc();
    }
    ~Reference() {
        currentEntry->environment().DeleteGlobalRef(value_);
    }
    Reference(const Reference&) = delete;
    Reference& operator=(const Reference&) = delete;
    jobject get() const noexcept {
        return value_;
    }

private:
    jobject value_;
};

struct Block {
    void* pointer;
    std::size_t bytes, alignment;
};
class Scope;
thread_local Scope* currentScope{};
std::atomic<std::uint64_t> nextToken{1};
class Scope {
public:
    explicit Scope(WorkContext& context)
        : context_(context), blocks_(&context.memory), token_(nextToken.fetch_add(1)) {
        if (token_ > static_cast<std::uint64_t>(std::numeric_limits<jlong>::max()))
            throw std::overflow_error("Scope identity exhausted");
        assert(!currentScope);
        currentScope = this;
    }
    ~Scope() {
        // B allocations: O(B) cleanup, O(B) metadata and N payload bytes charged
        // to the caller's scratch. PMR/upstream and VM costs are excluded. Native
        // preparation's monotonic arena may retain released chunks until return.
        for (const auto& block : blocks_)
            context_.memory.deallocate(block.pointer, block.bytes, block.alignment);
        currentScope = nullptr;
    }
    jlong token() const noexcept {
        return static_cast<jlong>(token_);
    }
    WorkContext& context() noexcept {
        return context_;
    }
    MovementStatus memoryStatus() const noexcept {
        return memoryStatus_;
    }
    jint allocate(std::size_t bytes, std::size_t alignment) {
        try {
            auto* pointer = context_.memory.allocate(bytes, alignment);
            try {
                blocks_.push_back({pointer, bytes, alignment});
            } catch (...) {
                context_.memory.deallocate(pointer, bytes, alignment);
                throw;
            }
            if (blocks_.size() > static_cast<std::size_t>(std::numeric_limits<jint>::max()))
                throw std::bad_alloc();
            return static_cast<jint>(blocks_.size() - 1);
        } catch (const QuotaResource::LimitExceeded&) {
            memoryStatus_ = MovementStatus::memoryLimit;
            throw;
        } catch (const std::bad_alloc&) {
            memoryStatus_ = MovementStatus::allocationFailure;
            throw;
        }
    }
    std::byte& at(jint block, jint offset) {
        if (block < 0 || static_cast<std::size_t>(block) >= blocks_.size() || offset < 0
            || static_cast<std::size_t>(offset) >= blocks_[block].bytes)
            throw std::out_of_range("Scratch access");
        return static_cast<std::byte*>(blocks_[block].pointer)[offset];
    }

private:
    WorkContext& context_;
    std::pmr::vector<Block> blocks_;
    std::uint64_t token_;
    MovementStatus memoryStatus_{MovementStatus::ready};
};
Scope* scope(JNIEnv& env, jlong token) noexcept {
    if (!currentScope || currentScope->token() != token) {
        raise(env, "java/lang/IllegalStateException", "Expired or wrong-thread native scope");
        return nullptr;
    }
    return currentScope;
}
std::atomic<jint> callbacks{};
class Pose final : public MovementPoseSampler {
public:
    Pose(jclass type, jobject callback) : type_(type), callback_(callback) {
        dispatch_ = currentEntry->environment().GetStaticMethodID(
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
        if (currentEntry->failed())
            return {MovementStatus::callbackFailure, {}};
        Scope loan(context);
        auto& env = currentEntry->environment();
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
        currentEntry->capture();
        if (currentEntry->failed())
            return {MovementStatus::callbackFailure, {}};
        if (context.work.exhausted())
            return {MovementStatus::workLimit, {}};
        if (loan.memoryStatus() != MovementStatus::ready)
            return {loan.memoryStatus(), {}};
        return {MovementStatus::ready, std::bit_cast<std::uint64_t>(result)};
    }

private:
    Reference type_, callback_;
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
    if (currentEntry->failed())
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
        const auto built = builder.build({5, 3}, std::make_shared<Pose>(type, callback));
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
JNIEXPORT jlong JNICALL Java_rgn_jni_Foundation_remainingWork(JNIEnv* env, jclass, jlong token) {
    auto* loan = scope(*env, token);
    return loan ? static_cast<jlong>(loan->context().work.limit() - loan->context().work.used())
                : 0;
}
JNIEXPORT jboolean JNICALL Java_rgn_jni_Foundation_consumeWork(JNIEnv* env,
                                                               jclass,
                                                               jlong token,
                                                               jlong credits) {
    auto* loan = scope(*env, token);
    if (!loan)
        return JNI_FALSE;
    if (credits < 0) {
        raise(*env, "java/lang/IllegalArgumentException", "Negative work");
        return JNI_FALSE;
    }
    return loan->context().work.consume(static_cast<std::uint64_t>(credits));
}
JNIEXPORT jint JNICALL Java_rgn_jni_Foundation_allocateScratch(
    JNIEnv* env, jclass, jlong token, jint bytes, jint alignment) {
    auto* loan = scope(*env, token);
    if (!loan)
        return -1;
    if (bytes < 0 || alignment <= 0 || !std::has_single_bit(static_cast<unsigned>(alignment))) {
        raise(*env, "java/lang/IllegalArgumentException", "Invalid native scratch request");
        return -1;
    }
    try {
        return loan->allocate(static_cast<std::size_t>(bytes), static_cast<std::size_t>(alignment));
    } catch (const std::bad_alloc&) {
        // An explicit native quota/refusal is not an exception thrown by the
        // user's callback. Preserve its latched status even if null is ignored.
        return -1;
    } catch (...) {
        raise(*env, "java/lang/IllegalStateException", "Native scratch failure");
        return -1;
    }
}
JNIEXPORT jint JNICALL Java_rgn_jni_Foundation_accessScratch(
    JNIEnv* env, jclass, jlong token, jint block, jint offset, jboolean write, jbyte value) {
    auto* loan = scope(*env, token);
    if (!loan)
        return 0;
    try {
        auto& location = loan->at(block, offset);
        if (write)
            location = static_cast<std::byte>(static_cast<unsigned char>(value));
        return std::to_integer<jint>(location);
    } catch (...) {
        raise(*env, "java/lang/IndexOutOfBoundsException", "Invalid native scratch access");
        return 0;
    }
}
