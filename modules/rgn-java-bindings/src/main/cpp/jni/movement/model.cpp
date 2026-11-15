// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "model.h"
#include "controls.h"
#include "model_controls.h"
#include "callbacks.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/objects.h"
#include "rgn_internal_jni_movement_NativeModel.h"
#include <rgn/movement/sampled_movement.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <bit>
#include <vector>
#include <limits>

namespace rgn_java::jni::movement {
namespace {
using rgn::MovementStatus;
struct Limits {
    std::size_t bytes, handleBytes, conversionBytes;
    std::uint64_t work;
};
std::size_t nonnegative(jlong value) {
    if (value < 0)
        throw std::invalid_argument("Negative native model size");
    return static_cast<std::size_t>(value);
}
Limits limits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {nonnegative(input.wide("maximumBytes")),
            nonnegative(input.wide("maximumHandleBytes")),
            nonnegative(input.wide("conversionBytes")),
            nonnegative(input.wide("work"))};
}
jobject facts(JNIEnv& env, const ModelFacts& value, std::size_t projectionBytes = 0) {
    return construct(env,
                     "rgn/movement/MovementModel$Info",
                     "(Lrgn/support/Revision;Lrgn/movement/MovementStatus;JJJJ)V",
                     revision(env, value.revision),
                     movementStatus(env, value.status),
                     static_cast<jlong>(value.work),
                     static_cast<jlong>(value.conversionPeak),
                     static_cast<jlong>(value.handleBytes),
                     static_cast<jlong>(projectionBytes));
}
}
std::shared_ptr<const rgn::MovementModel>
createDeclaredModel(JNIEnv& env,
                    const rgn::MovementDescription& description,
                    jobject sampler,
                    std::size_t maximumBytes,
                    ModelFacts& facts,
                    std::size_t fixedBytes) {
    if (maximumBytes < fixedBytes) {
        facts.status = rgn::MovementStatus::memoryLimit;
        return {};
    }
    auto memory = std::make_shared<rgn::QuotaResource>(maximumBytes - fixedBytes,
                                                       *std::pmr::new_delete_resource());
    const auto pose = sampler ? makePoseSampler(env, sampler, memory)
                              : std::shared_ptr<const rgn::MovementPoseSampler>{};
    const auto created = rgn::MovementBuilder(description).build(facts.revision, pose, memory);
    facts.status = created.status;
    facts.retainedBytes = fixedBytes + memory->resident();
    return created.model;
}
rgn::MovementCreation createSampledModel(JNIEnv& environment,
                                         rgn::SourceRevision world,
                                         rgn::MovementBody body,
                                         jobject trace,
                                         std::size_t maximumModelBytes,
                                         std::size_t maximumInputBytes,
                                         std::size_t maximumConversionBytes,
                                         rgn::WorkBudget& work,
                                         rgn::QuotaResource& scratch,
                                         std::size_t& inputBytes,
                                         SampledBudget budget) {
    JNIEnv* env = &environment;
    if (maximumInputBytes < sizeof(rgn::SampledMovementInput))
        return {MovementStatus::memoryLimit, {}};
    Record source(*env, trace);
    const auto model =
        movement::readRevision(*env, source.object("model", "Lrgn/support/Revision;"));
    const auto inputList = source.object("steps", "Ljava/util/List;");
    required(*env, inputList);
    const auto type = checked(*env, env->FindClass("java/util/List"));
    const auto countMethod = checked(*env, env->GetMethodID(type, "size", "()I"));
    const auto getMethod = checked(*env, env->GetMethodID(type, "get", "(I)Ljava/lang/Object;"));
    const auto count = env->CallIntMethod(inputList, countMethod);
    pending(*env);
    env->DeleteLocalRef(type);
    if (count <= 0)
        return {MovementStatus::invalidInput, {}};
    if (static_cast<std::size_t>(count) > maximumConversionBytes / sizeof(rgn::SampledMovementStep))
        return {MovementStatus::memoryLimit, {}};
    if (static_cast<std::size_t>(count) > (maximumInputBytes - sizeof(rgn::SampledMovementInput))
                                              / sizeof(rgn::SampledMovementStep))
        return {MovementStatus::memoryLimit, {}};
    const auto stepBytes = static_cast<std::size_t>(count) * sizeof(rgn::SampledMovementStep);
    inputBytes = sizeof(rgn::SampledMovementInput) + stepBytes;
    const auto requested = movement::nonnegative(source.wide("maximumBytes"));
    // The standalone physical budget admits the simultaneous decoded and
    // retained arrays. O(1) preflight before the first tick, no extra grant.
    if (budget == SampledBudget::combinedModel) {
        if (stepBytes > maximumModelBytes || requested > maximumModelBytes - stepBytes)
            return {MovementStatus::memoryLimit, {}};
        maximumModelBytes -= stepBytes;
    }
    if (!work.consume(static_cast<std::uint64_t>(count)))
        return {MovementStatus::workLimit, {}};
    std::pmr::vector<rgn::SampledMovementStep> steps(&scratch);
    steps.reserve(static_cast<std::size_t>(count));
    // N steps: O(N) conversion/work and O(N) scratch. One local frame per
    // element keeps JNI roots O(1). Model's trace copy has its own cap;
    // Java list/VM/allocator metadata and later body checks are excluded.
    bool invalidSweep = false;
    for (jint index = 0; index < count; ++index) {
        LocalFrame frame(*env, 32);
        if (!frame.valid()) {
            Call::current()->capture(frame);
            throw JavaException{};
        }
        try {
            const auto value = checked(*env, env->CallObjectMethod(inputList, getMethod, index));
            Record item(*env, value);
            const auto sweep = rgn_java::jni::geometry::bounds(
                *env, item.object("sweep", "Lrgn/geometry/Bounds;"));
            if (!sweep) {
                invalidSweep = true;
                break;
            }
            steps.push_back(
                {movement::readState(*env, item.object("terminal", "Lrgn/movement/State;")),
                 *sweep});
        } catch (...) {
            Call::current()->capture(frame);
            throw;
        }
    }
    if (invalidSweep)
        return {MovementStatus::invalidInput, {}};
    const auto finalCount = env->CallIntMethod(inputList, countMethod);
    pending(*env);
    if (finalCount != count)
        return {MovementStatus::invalidInput, {}};
    const rgn::SampledMovementInput input{
        world,
        model,
        body,
        movement::readState(*env, source.object("initial", "Lrgn/movement/State;")),
        steps,
        movement::readContact(*env, source.object("contact", "Lrgn/movement/Contact;")),
        source.number("cost"),
        source.integer("priority")};
    const auto modelLimit = std::min(requested, maximumModelBytes);
    const auto created =
        rgn::makeSampledMovement(input, modelLimit, work, *std::pmr::new_delete_resource());
    return created;
}
jobject buildModel(JNIEnv& env,
                   ModelFacts info,
                   std::shared_ptr<const rgn::MovementModel> model,
                   std::size_t projectionBytes) {
    const auto copied = facts(env, info, projectionBytes);
    const auto finish = [&](jobject owner) {
        return construct(
            env,
            "rgn/movement/MovementModel$Build",
            "(Lrgn/support/Status;Lrgn/movement/MovementModel$Info;Ljava/util/Optional;)V",
            publicStatus(env, info.status),
            copied,
            optional(env, owner));
    };
    if (!model)
        return finish(nullptr);
    return publishPeer(
        env, std::make_unique<ModelPeer>(ModelPeer{std::move(model), info}), [&](jlong handle) {
            return finish(construct(env,
                                    "rgn/internal/jni/movement/NativeModel",
                                    "(JLrgn/movement/MovementModel$Info;J)V",
                                    handle,
                                    copied,
                                    static_cast<jlong>(info.retainedBytes)));
        });
}
namespace {
void failure(JNIEnv& env, MovementStatus status) {
    const auto report = construct(env,
                                  "rgn/navigation/NavigationPlan$Report",
                                  "(Lrgn/support/Status;JJDD)V",
                                  publicStatus(env, status),
                                  jlong{0},
                                  jlong{0},
                                  jdouble{0},
                                  jdouble{0});
    const auto error = static_cast<jthrowable>(
        construct(env,
                  "rgn/navigation/NavigationPlan$PlanningException",
                  "(Lrgn/navigation/NavigationPlan$Report;Ljava/lang/Throwable;)V",
                  report,
                  static_cast<jobject>(nullptr)));
    env.Throw(error);
    throw JavaException{};
}
}
jobject modelFailure(JNIEnv& env,
                     const char* outcome,
                     rgn::SourceRevision model,
                     std::size_t conversionPeak,
                     std::size_t handleBytes,
                     std::size_t projectionBytes) {
    const auto unavailable = construct(
        env,
        "rgn/movement/MovementModel$Info",
        "(Lrgn/support/Revision;Lrgn/movement/MovementStatus;JJJJ)V",
        revision(env, model),
        enumValue(
            env, "rgn/movement/MovementStatus", "UNAVAILABLE", "Lrgn/movement/MovementStatus;"),
        jlong{0},
        static_cast<jlong>(conversionPeak),
        static_cast<jlong>(handleBytes),
        static_cast<jlong>(projectionBytes));
    return construct(env,
                     "rgn/movement/MovementModel$Build",
                     "(Lrgn/support/Status;Lrgn/movement/MovementModel$Info;Ljava/util/Optional;)V",
                     status(env, outcome),
                     unavailable,
                     optional(env, nullptr));
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
using rgn::MovementStatus;

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeModel_controlsValue(JNIEnv* env,
                                                                                   jclass) {
    return invokeValue<jobject>(*env, [&] {
        // O(1) native layout sizes; no trace/model traversal or payload copy.
        // JVM, allocator and shared_ptr controls are separate.
        const movement::Controls controls{sizeof(movement::ModelPeer),
                                          sizeof(rgn::SampledMovementInput)
                                              + sizeof(movement::ModelFacts)
                                              + sizeof(rgn::SourceRevision) + sizeof(std::uint64_t),
                                          sizeof(rgn::SampledMovementStep)};
        return generated::copyValue(*env, controls);
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_movement_NativeModel_capturedValue(JNIEnv* env,
                                                                                    jclass,
                                                                                    jlong handle) {
    return invoke<jboolean>(*env, [&] {
        // O(1) confined observation, no temporary shared_ptr/callback. Not a lock.
        const auto& peer =
            *reinterpret_cast<movement::ModelPeer*>(static_cast<std::uintptr_t>(handle));
        return static_cast<jboolean>(peer.model.use_count() > 1);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativeModel_declaredValue(JNIEnv* env,
                                                         jclass,
                                                         jobject revision,
                                                         jobject description,
                                                         jobject sampler,
                                                         jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto bounded = movement::limits(*env, configuredLimits);
        movement::ModelFacts info{movement::readRevision(*env, revision),
                                  MovementStatus::invalidInput,
                                  0,
                                  0,
                                  sizeof(movement::ModelPeer),
                                  0};
        if (!info.revision.identity || !info.revision.revision)
            return movement::buildModel(*env, info);
        if (bounded.handleBytes < sizeof(movement::ModelPeer)
            || bounded.bytes < sizeof(movement::ModelPeer)) {
            info.status = MovementStatus::memoryLimit;
            return movement::buildModel(*env, info);
        }
        rgn::WorkBudget work(bounded.work);
        if (!work.consume(1)) {
            info.status = MovementStatus::workLimit;
            return movement::buildModel(*env, info);
        }
        info.work = work.used();
        try {
            const auto declaration = movement::description(*env, description);
            const auto model =
                movement::createDeclaredModel(*env, declaration, sampler, bounded.bytes, info);
            return movement::buildModel(*env, info, model);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            info.status = MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(*env);
            info.status = MovementStatus::allocationFailure;
        }
        return movement::buildModel(*env, info);
    });
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativeModel_hostedValue(JNIEnv* env,
                                                       jclass,
                                                       jobject revision,
                                                       jboolean passive,
                                                       jlong maximumBytes,
                                                       jobject callbacks,
                                                       jobject capabilities) {
    return invoke<jobject>(*env, [&] {
        const auto version = movement::readRevision(*env, revision);
        if (!version.identity || !version.revision)
            movement::failure(*env, MovementStatus::invalidInput);
        const auto bytes = movement::nonnegative(maximumBytes);
        if (bytes < sizeof(movement::ModelPeer))
            movement::failure(*env, MovementStatus::memoryLimit);
        std::shared_ptr<const rgn::MovementModel> model;
        std::size_t retained{};
        auto status = MovementStatus::ready;
        try {
            auto memory = std::make_shared<rgn::QuotaResource>(bytes - sizeof(movement::ModelPeer),
                                                               *std::pmr::new_delete_resource());
            model = movement::makeHostModel(
                *env, version, passive != JNI_FALSE, callbacks, capabilities, memory);
            retained = sizeof(movement::ModelPeer) + memory->resident();
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            status = MovementStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(*env);
            status = MovementStatus::allocationFailure;
        }
        if (status != MovementStatus::ready)
            movement::failure(*env, status);
        const movement::ModelFacts info{
            version, status, 0, 0, sizeof(movement::ModelPeer), retained};
        const auto copied = movement::facts(*env, info);
        return publishPeer(
            *env,
            std::make_unique<movement::ModelPeer>(movement::ModelPeer{std::move(model), info}),
            [&](jlong handle) {
                return construct(*env,
                                 "rgn/internal/jni/movement/NativeModel$Hosted",
                                 "(JLrgn/movement/MovementModel$Info;J)V",
                                 handle,
                                 copied,
                                 static_cast<jlong>(retained));
            });
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeModel_sampledValue(
    JNIEnv* env, jclass, jobject world, jlong body, jobject trace, jobject configuredLimits) {
    return invoke<jobject>(*env, [&] {
        const auto bounded = movement::limits(*env, configuredLimits);
        Record source(*env, trace);
        movement::ModelFacts info{
            movement::readRevision(*env, source.object("model", "Lrgn/support/Revision;")),
            MovementStatus::invalidInput,
            0,
            0,
            sizeof(movement::ModelPeer),
            0};
        if (bounded.handleBytes < sizeof(movement::ModelPeer)
            || bounded.bytes < sizeof(movement::ModelPeer)) {
            info.status = MovementStatus::memoryLimit;
            return movement::buildModel(*env, info);
        }
        rgn::WorkBudget work(bounded.work);
        rgn::QuotaResource scratch(bounded.conversionBytes, *std::pmr::new_delete_resource());
        const auto finish = [&](MovementStatus status,
                                std::shared_ptr<const rgn::MovementModel> model = {}) {
            info.status = status;
            info.work = work.used();
            info.conversionPeak = scratch.peak();
            info.retainedBytes = sizeof(movement::ModelPeer);
            return movement::buildModel(*env, info, std::move(model));
        };
        try {
            std::size_t inputBytes{};
            const auto created =
                movement::createSampledModel(*env,
                                             movement::readRevision(*env, world),
                                             {std::bit_cast<std::uint64_t>(body)},
                                             trace,
                                             bounded.bytes - sizeof(movement::ModelPeer),
                                             std::numeric_limits<std::size_t>::max(),
                                             bounded.conversionBytes,
                                             work,
                                             scratch,
                                             inputBytes);
            return finish(created.status, created.model);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(MovementStatus::memoryLimit);
        } catch (const std::bad_alloc&) {
            pending(*env);
            return finish(MovementStatus::allocationFailure);
        }
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeModel_shareValue(
    JNIEnv* env, jclass, jlong handle, jlong maximumHandleBytes) {
    return invoke<jobject>(*env, [&] {
        const auto& source =
            *reinterpret_cast<movement::ModelPeer*>(static_cast<std::uintptr_t>(handle));
        auto info = source.facts;
        info.work = 0;
        info.conversionPeak = 0;
        info.retainedBytes = sizeof(movement::ModelPeer);
        if (movement::nonnegative(maximumHandleBytes) < sizeof(movement::ModelPeer)) {
            info.status = MovementStatus::memoryLimit;
            return movement::buildModel(*env, info);
        }
        return movement::buildModel(*env, info, source.model);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_movement_NativeModel_destroyValue(JNIEnv* env,
                                                                               jclass,
                                                                               jlong handle) {
    invoke<jint>(*env, [&] {
        delete reinterpret_cast<movement::ModelPeer*>(static_cast<std::uintptr_t>(handle));
        return jint{};
    });
}
