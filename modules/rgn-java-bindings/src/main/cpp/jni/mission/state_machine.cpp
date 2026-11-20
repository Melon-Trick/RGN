// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "action_values.h"
#include "declarations.h"
#include "instance_owner.h"
#include "payload.h"
#include "rgn_internal_jni_mission_NativeStateMachine.h"
#include "rgn_internal_jni_mission_NativeStateMachineBuilder.h"
#include <rgn/mission/submachine.h>

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using Status = rgn::DecisionStatus;
constexpr char stateIdSignature[] = "Lrgn/mission/StateMachine$StateId;";
constexpr char eventIdSignature[] = "Lrgn/mission/MissionEvent$Id;";
constexpr char factIdSignature[] = "Lrgn/mission/MissionFact$Id;";

rgn::StateMachineLimits definitionLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("maximumStates")),
            size(input.wide("maximumEvents")),
            size(input.wide("maximumFacts")),
            size(input.wide("maximumTransitions")),
            size(input.wide("maximumWrites")),
            size(input.wide("maximumBytes")),
            size(input.wide("maximumNesting")),
            size(input.wide("maximumTimers")),
            size(input.wide("maximumSubmachines")),
            size(input.wide("maximumPorts")),
            size(input.wide("maximumActionBindings")),
            size(input.wide("maximumActionOutputs"))};
}

rgn::MissionInstanceLimits instanceLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("maximumQueuedEvents")),
            size(input.wide("maximumBytes")),
            size(input.wide("maximumScratchBytes")),
            size(input.wide("maximumActiveTimers")),
            size(input.wide("maximumSubmachineDepth"))};
}

rgn::MissionHistory readHistory(JNIEnv& env, jobject value) {
    constexpr char type[] = "rgn/mission/StateMachine$History";
    constexpr char signature[] = "Lrgn/mission/StateMachine$History;";
    if (enumMatches(env, value, type, "NONE", signature))
        return rgn::MissionHistory::none;
    if (enumMatches(env, value, type, "SHALLOW", signature))
        return rgn::MissionHistory::shallow;
    if (enumMatches(env, value, type, "DEEP", signature))
        return rgn::MissionHistory::deep;
    throw std::invalid_argument("Unknown mission history mode");
}

rgn::MissionEntry readEntry(JNIEnv& env, jobject value) {
    constexpr char type[] = "rgn/mission/StateMachine$Entry";
    constexpr char signature[] = "Lrgn/mission/StateMachine$Entry;";
    if (enumMatches(env, value, type, "INITIAL", signature))
        return rgn::MissionEntry::initial;
    if (enumMatches(env, value, type, "HISTORY", signature))
        return rgn::MissionEntry::history;
    throw std::invalid_argument("Unknown mission entry mode");
}

std::optional<rgn::MissionValueMatch> readMatch(JNIEnv& env, jobject value) {
    if (!value)
        return {};
    Record input(env, value);
    const auto source = optionalValue(env, input.object("source", "Ljava/util/Optional;"));
    return rgn::MissionValueMatch{
        source ? std::optional{rgn::MissionFactId{readId(env, source)}} : std::nullopt,
        readPayload(env, input.object("expected", "Lrgn/mission/MissionValue;"))};
}

rgn::MissionTransition readTransition(JNIEnv& env, jobject value) {
    Record input(env, value);
    const auto guard = optionalValue(env, input.object("guard", "Ljava/util/Optional;"));
    return {{readId(env, input.object("from", stateIdSignature))},
            {readId(env, input.object("event", eventIdSignature))},
            {readId(env, input.object("to", stateIdSignature))},
            input.integer("priority"),
            readMatch(env, optionalValue(env, input.object("match", "Ljava/util/Optional;"))),
            guard ? std::optional{readPeer<rgn::Condition>(
                        env, guard, "rgn/internal/jni/mission/NativeCondition")}
                  : std::nullopt,
            readEntry(env, input.object("entry", "Lrgn/mission/StateMachine$Entry;"))};
}

rgn::MissionEventPort readEventPort(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {{readId(env, input.object("parent", eventIdSignature))},
            {readId(env, input.object("child", eventIdSignature))}};
}

rgn::MissionOutputPort readOutputPort(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {{readId(env, input.object("child", factIdSignature))},
            {readId(env, input.object("parent", factIdSignature))}};
}

rgn::MissionActionOutput readActionOutput(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("invocation")), {readId(env, input.object("fact", factIdSignature))}};
}

rgn::MissionSubmachineLimits submachineLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("maximumBytes")),
            size(input.wide("maximumScratchBytes")),
            size(input.wide("maximumActiveTimers"))};
}

class MachineSetup {
public:
    MachineSetup(std::uint64_t revision,
                 rgn::StateMachineLimits limits,
                 std::uint64_t work,
                 std::size_t maximumInputBytes)
        : maximumWrites_(limits.maximumWrites), maximumPorts_(limits.maximumPorts),
          maximumActionOutputs_(limits.maximumActionOutputs), input_(work, maximumInputBytes),
          builder_(revision, limits, input_.context()) {}

    bool ready() const noexcept {
        return input_.status() == Status::ready && builder_.acceptingDeclarations();
    }

    rgn::StateMachineBuilder& builder() noexcept {
        return builder_;
    }

    void transition(JNIEnv& env, jobject declaration, jobjectArray writes) {
        const auto staged =
            input_.read<rgn::MissionFactWrite>(env, writes, maximumWrites_, readWrite);
        if (staged)
            builder_.transition(readTransition(env, declaration), *staged);
    }

    void mount(JNIEnv& env, jobject declaration, jobjectArray inputs, jobjectArray outputs) {
        const auto incoming =
            input_.read<rgn::MissionEventPort>(env, inputs, maximumPorts_, readEventPort);
        if (!incoming)
            return;
        const auto outgoing = input_.read<rgn::MissionOutputPort>(
            env, outputs, maximumPorts_ - incoming->size(), readOutputPort);
        if (!outgoing)
            return;
        Record mount(env, declaration);
        const auto definition = mount.object("definition", "Lrgn/mission/StateMachine;");
        builder_.mount({{readId(env, mount.object("owner", stateIdSignature))},
                        readPeer<rgn::StateMachine>(
                            env, definition, "rgn/internal/jni/mission/NativeStateMachine"),
                        {readId(env, mount.object("completed", eventIdSignature))},
                        submachineLimits(
                            env, mount.object("limits", "Lrgn/mission/MissionSubmachine$Limits;")),
                        *incoming,
                        *outgoing});
    }

    void act(JNIEnv& env,
             jobject declaration,
             jobject binding,
             jobjectArray outputs,
             jobjectArray writes) {
        const auto outgoing = input_.read<rgn::MissionActionOutput>(
            env, outputs, maximumActionOutputs_, readActionOutput);
        if (!outgoing)
            return;
        const auto staged =
            input_.read<rgn::MissionFactWrite>(env, writes, maximumWrites_, readWrite);
        if (!staged)
            return;
        Record action(env, binding);
        const auto plan = action.object("plan", "Lrgn/mission/MissionActionPlan;");
        const rgn::MissionActionBinding bound{
            readPeer<rgn::MissionActionPlan>(
                env, plan, "rgn/internal/jni/mission/NativeActionPlan"),
            readActionRunLimits(env, action.object("limits", "Lrgn/mission/MissionAction$Limits;")),
            {readId(env, action.object("succeeded", eventIdSignature))},
            {readId(env, action.object("failed", eventIdSignature))},
            {readId(env, action.object("cancelled", eventIdSignature))},
            *outgoing};
        builder_.act(readTransition(env, declaration), bound, *staged);
    }

    rgn::StateMachineBuild build() noexcept {
        if (input_.status() != Status::ready)
            return {input_.status(), {}};
        return builder_.build();
    }

private:
    const std::size_t maximumWrites_, maximumPorts_, maximumActionOutputs_;
    DeclarationInput input_;
    rgn::StateMachineBuilder builder_;
};

template <class Append>
void declare(JNIEnv& env, jlong handle, Append&& append) {
    invoke<jboolean>(env, [&] {
        auto& setup = peer<MachineSetup>(handle);
        if (setup.ready())
            append(setup);
        return JNI_TRUE;
    });
}
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_createValue(
    JNIEnv* env, jclass, jlong revision, jobject limits, jlong work, jlong inputBytes) {
    return invoke<jobject>(*env, [&] {
        auto setup = std::make_unique<MachineSetup>(std::bit_cast<std::uint64_t>(revision),
                                                    definitionLimits(*env, limits),
                                                    static_cast<std::uint64_t>(work),
                                                    size(inputBytes));
        return publishPeer(*env, std::move(setup), [&](jlong handle) {
            return construct(
                *env, "rgn/internal/jni/mission/NativeStateMachineBuilder", "(J)V", handle);
        });
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_initialValue(
    JNIEnv* env, jclass, jlong handle, jlong state) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().initial({std::bit_cast<std::uint64_t>(state)});
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_stateValue(
    JNIEnv* env, jclass, jlong handle, jlong state, jboolean terminal) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().state({std::bit_cast<std::uint64_t>(state)}, terminal != JNI_FALSE);
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_childValue(
    JNIEnv* env, jclass, jlong handle, jlong parent, jlong state, jboolean terminal) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().child({std::bit_cast<std::uint64_t>(parent)},
                              {std::bit_cast<std::uint64_t>(state)},
                              terminal != JNI_FALSE);
    });
}

JNIEXPORT void JNICALL
Java_rgn_internal_jni_mission_NativeStateMachineBuilder_compoundValue(JNIEnv* env,
                                                                      jclass,
                                                                      jlong handle,
                                                                      jlong state,
                                                                      jlong initial,
                                                                      jobject history,
                                                                      jobject parent) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().compound({std::bit_cast<std::uint64_t>(state)},
                                 {std::bit_cast<std::uint64_t>(initial)},
                                 readHistory(*env, history),
                                 parent ? std::optional{rgn::MissionStateId{readId(*env, parent)}}
                                        : std::nullopt);
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_eventValue(
    JNIEnv* env, jclass, jlong handle, jlong event, jobject kind) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().event({std::bit_cast<std::uint64_t>(event)}, readKind(*env, kind));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_afterValue(
    JNIEnv* env, jclass, jlong handle, jlong owner, jlong event, jlong delay) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().after({std::bit_cast<std::uint64_t>(owner)},
                              {std::bit_cast<std::uint64_t>(event)},
                              rgn::MissionTime{delay});
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_factValue(
    JNIEnv* env, jclass, jlong handle, jlong fact, jobject kind, jobject initial) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.builder().fact({std::bit_cast<std::uint64_t>(fact)},
                             readKind(*env, kind),
                             readOptionalPayload(*env, initial));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_transitionValue(
    JNIEnv* env, jclass, jlong handle, jobject declaration, jobjectArray writes) {
    declare(
        *env, handle, [&](MachineSetup& setup) { setup.transition(*env, declaration, writes); });
}

JNIEXPORT void JNICALL
Java_rgn_internal_jni_mission_NativeStateMachineBuilder_mountValue(JNIEnv* env,
                                                                   jclass,
                                                                   jlong handle,
                                                                   jobject declaration,
                                                                   jobjectArray inputs,
                                                                   jobjectArray outputs) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.mount(*env, declaration, inputs, outputs);
    });
}

JNIEXPORT void JNICALL
Java_rgn_internal_jni_mission_NativeStateMachineBuilder_actValue(JNIEnv* env,
                                                                 jclass,
                                                                 jlong handle,
                                                                 jobject declaration,
                                                                 jobject binding,
                                                                 jobjectArray outputs,
                                                                 jobjectArray writes) {
    declare(*env, handle, [&](MachineSetup& setup) {
        setup.act(*env, declaration, binding, outputs, writes);
    });
}

JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_buildValue(
    JNIEnv* env, jclass, jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto built = peer<MachineSetup>(handle).build();
        return buildResult(*env,
                           "rgn/mission/StateMachine$Build",
                           "rgn/internal/jni/mission/NativeStateMachine",
                           built.status,
                           std::move(built.machine));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachineBuilder_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<MachineSetup>(handle);
        return JNI_TRUE;
    });
}

JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_mission_NativeStateMachine_revisionValue(JNIEnv* env, jclass, jlong handle) {
    return invoke<jlong>(
        *env, [&] { return std::bit_cast<jlong>(peer<rgn::StateMachine>(handle).revision()); });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_mission_NativeStateMachine_openValue(JNIEnv* env,
                                                           jclass,
                                                           jlong handle,
                                                           jobject limits,
                                                           jlong credits,
                                                           jlong time,
                                                           jboolean hasActionOwner,
                                                           jlong actionOwner) {
    return invoke<jobject>(*env, [&] {
        rgn::WorkBudget work(static_cast<std::uint64_t>(credits));
        rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
        auto opened = peer<rgn::StateMachine>(handle).open(
            instanceLimits(*env, limits),
            context,
            rgn::MissionTime{time},
            hasActionOwner ? std::optional{std::bit_cast<std::uint64_t>(actionOwner)}
                           : std::nullopt);
        auto instance = opened.instance ? std::optional<InstanceOwner>(std::in_place,
                                                                       std::move(*opened.instance))
                                        : std::nullopt;
        return buildResult(*env,
                           "rgn/mission/StateMachine$Open",
                           "rgn/internal/jni/mission/NativeMissionInstance",
                           opened.status,
                           std::move(instance));
    });
}

JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeStateMachine_destroyValue(JNIEnv* env,
                                                                                     jclass,
                                                                                     jlong handle) {
    invoke<jboolean>(*env, [&] {
        delete &peer<rgn::StateMachine>(handle);
        return JNI_TRUE;
    });
}
