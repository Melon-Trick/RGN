// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "action_values.h"
#include "action_delivery.h"
#include "declarations.h"
#include "payload.h"
#include "rgn_internal_jni_mission_NativeActionPlan.h"
#include "rgn_internal_jni_mission_NativeActionPlanBuilder.h"
#include "rgn_internal_jni_mission_NativeActionRun.h"

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using Status = rgn::DecisionStatus;

rgn::MissionActionPlanLimits planLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("maximumNodes")),
            size(input.wide("maximumDepth")),
            size(input.wide("maximumActions")),
            size(input.wide("maximumClaims")),
            size(input.wide("maximumBytes"))};
}

class ActionSetup {
public:
    ActionSetup(rgn::MissionActionPlanLimits limits,
                std::uint64_t work,
                std::size_t maximumInputBytes)
        : maximumClaims_(limits.maximumClaims), input_(work, maximumInputBytes),
          builder_(limits, input_.context()) {}

    bool ready() const noexcept {
        return input_.status() == Status::ready && builder_.acceptingDeclarations();
    }

    rgn::MissionActionBuilder& builder() noexcept {
        return builder_;
    }

    void action(JNIEnv& env, jobject declaration, jobjectArray resources) {
        const auto staged = input_.read<rgn::MissionResourceId>(
            env, resources, maximumClaims_, [](JNIEnv& env, jobject value) {
                return rgn::MissionResourceId{readId(env, value)};
            });
        if (!staged)
            return;
        Record schema(env, declaration);
        constexpr char kindSignature[] = "Lrgn/mission/MissionValue$Kind;";
        builder_.action({{readId(env, schema.object("action", "Lrgn/mission/MissionAction$Id;"))},
                         readKind(env, schema.object("input", kindSignature)),
                         readKind(env, schema.object("output", kindSignature)),
                         *staged,
                         schema.flag("resumable")});
    }

    rgn::MissionActionBuild build() noexcept {
        if (input_.status() != Status::ready)
            return {input_.status(), {}};
        return builder_.build();
    }

private:
    const std::size_t maximumClaims_;
    DeclarationInput input_;
    rgn::MissionActionBuilder builder_;
};

class ActionRun {
public:
    explicit ActionRun(rgn::MissionActionRun run) : run_(std::move(run)) {}

    jobject next(JNIEnv& env, rgn::WorkBudget& work) {
        return delivery_.next([&] { return run_.next(work); },
                              [&](const auto& value) { return actionPoll(env, value); });
    }

    bool awaitingDelivery() const noexcept {
        return delivery_.awaitingOrder();
    }

    rgn::MissionActionRun& run() noexcept {
        return run_;
    }

private:
    rgn::MissionActionRun run_;
    ActionDelivery<rgn::MissionActionPoll> delivery_;
};
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionPlanBuilder_createValue(
    JNIEnv* env, jclass, jobject limits, jlong work, jlong inputBytes) {
    return invoke<jobject>(*env, [&] {
        auto setup = std::make_unique<ActionSetup>(
            planLimits(*env, limits), static_cast<std::uint64_t>(work), size(inputBytes));
        return publishPeer(*env, std::move(setup), [&](jlong handle) {
            return construct(
                *env, "rgn/internal/jni/mission/NativeActionPlanBuilder", "(J)V", handle);
        });
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeActionPlanBuilder_actionValue(
    JNIEnv* env, jclass, jlong handle, jobject schema, jobjectArray resources) {
    invoke<jboolean>(*env, [&] {
        auto& setup = peer<ActionSetup>(handle);
        if (setup.ready())
            setup.action(*env, schema, resources);
        return JNI_TRUE;
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeActionPlanBuilder_appendValue(
    JNIEnv* env, jclass, jlong handle, jint operation, jlong id, jobject input) {
    invoke<jboolean>(*env, [&] {
        auto& setup = peer<ActionSetup>(handle);
        if (!setup.ready())
            return JNI_TRUE;
        auto& builder = setup.builder();
        switch (operation) {
            case rgn_internal_jni_mission_NativeActionPlanBuilder_SEQUENCE:
                builder.sequence();
                break;
            case rgn_internal_jni_mission_NativeActionPlanBuilder_PARALLEL:
                builder.parallel();
                break;
            case rgn_internal_jni_mission_NativeActionPlanBuilder_INVOKE:
                builder.invoke({std::bit_cast<std::uint64_t>(id)}, readPayload(*env, input));
                break;
            case rgn_internal_jni_mission_NativeActionPlanBuilder_END:
                builder.end();
                break;
            default:
                throw std::invalid_argument("Unknown mission action builder operation");
        }
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionPlanBuilder_buildValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto built = peer<ActionSetup>(handle).build();
        return buildResult(*env,
                           "rgn/mission/MissionActionPlan$Build",
                           "rgn/internal/jni/mission/NativeActionPlan",
                           built.status,
                           std::move(built.plan));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeActionPlanBuilder_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<ActionSetup>(handle);
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionPlan_openValue(
    JNIEnv* env, jclass, jlong handle, jobject scope, jobject limits, jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        auto opened = peer<rgn::MissionActionPlan>(handle).open(
            readActionScope(*env, scope), readActionRunLimits(*env, limits), context);
        auto run = opened.run ? std::optional<ActionRun>(std::in_place, std::move(*opened.run))
                              : std::nullopt;
        return buildResult(*env,
                           "rgn/mission/MissionActionPlan$Open",
                           "rgn/internal/jni/mission/NativeActionRun",
                           opened.status,
                           std::move(run));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeActionPlan_destroyValue(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<rgn::MissionActionPlan>(handle);
        return JNI_TRUE;
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionRun_nextValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jlong handle,
                                                                                  jlong credits) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        return peer<ActionRun>(handle).next(*env, work);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionRun_changeValue(
    JNIEnv* env, jclass, jlong handle, jint operation, jobject receipt, jlong credits) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<ActionRun>(handle);
        if (owner.awaitingDelivery())
            return status(*env, Status::refused);
        auto& run = owner.run();
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        switch (operation) {
            case rgn_internal_jni_mission_NativeActionRun_RECEIVE:
                return status(*env, run.receive(readActionReceipt(*env, receipt), work));
            case rgn_internal_jni_mission_NativeActionRun_CANCEL:
                return status(*env, run.cancel(work));
            case rgn_internal_jni_mission_NativeActionRun_RESUME:
                return status(*env, run.resume(work));
        }
        throw std::invalid_argument("Unknown mission action run operation");
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionRun_phaseValue(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong handle) {
    return invoke<jobject>(
        *env, [&] { return actionPhase(*env, peer<ActionRun>(handle).run().phase()); });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeActionRun_statisticsValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto report = peer<ActionRun>(handle).run().statistics();
        return construct(*env,
                         "rgn/mission/MissionAction$Statistics",
                         "(JJJJ)V",
                         static_cast<jlong>(report.active),
                         static_cast<jlong>(report.succeeded),
                         static_cast<jlong>(report.residentBytes),
                         static_cast<jlong>(report.peakBytes));
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeActionRun_resultValue(
    JNIEnv* env, jclass, jlong handle, jlong invocation) {
    return invoke<jobject>(*env, [&] {
        const auto result = peer<ActionRun>(handle).run().result(size(invocation));
        return optional(*env, result ? payload(*env, *result) : nullptr);
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeActionRun_destroyValue(JNIEnv* env,
                                                                                  jclass,
                                                                                  jlong handle) {
    invoke<jboolean>(*env, [&] {
        auto& owner = peer<ActionRun>(handle);
        if (owner.run().statistics().active != 0)
            throw std::logic_error("Mission action receipts are still outstanding");
        delete &owner;
        return JNI_TRUE;
    });
}
