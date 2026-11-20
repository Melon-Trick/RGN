// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "payload.h"
#include "values.h"
#include "rgn_internal_jni_mission_NativeStateMachine.h"
#include "rgn_internal_jni_mission_NativeStateMachineBuilder.h"
#include <rgn/support/quota_resource.h>
#include <vector>

namespace {
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
using Status = rgn::DecisionStatus;
constexpr char stateIdSignature[] = "Lrgn/mission/StateMachine$StateId;";
constexpr char eventIdSignature[] = "Lrgn/mission/MissionEvent$Id;";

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

class MachineSetup {
public:
    MachineSetup(std::uint64_t revision,
                 rgn::StateMachineLimits limits,
                 std::uint64_t work,
                 std::size_t maximumInputBytes)
        : maximumWrites_(limits.maximumWrites), work_(work),
          input_(maximumInputBytes, *std::pmr::new_delete_resource()),
          context_{work_, *std::pmr::new_delete_resource()}, builder_(revision, limits, context_) {}

    bool ready() const noexcept {
        return inputStatus_ == Status::ready && builder_.acceptingDeclarations();
    }

    rgn::StateMachineBuilder& builder() noexcept {
        return builder_;
    }

    void transition(JNIEnv& env, jobject declaration, jobjectArray writes) {
        required(env, writes);
        const auto count = env.GetArrayLength(writes);
        pending(env);
        if (static_cast<std::size_t>(count) > maximumWrites_) {
            inputStatus_ = Status::nodeLimit;
            return;
        }
        if (!work_.consume(static_cast<std::uint64_t>(count))) {
            inputStatus_ = Status::workLimit;
            return;
        }
        try {
            // W writes: O(W) JNI reads and PMR scratch with a fixed local frame.
            // Charge each translation and cap staging before reading an element.
            // Only the native builder retains the declaration; VM costs excluded.
            std::pmr::vector<rgn::MissionFactWrite> staged(&input_);
            staged.reserve(static_cast<std::size_t>(count));
            for (jsize i{}; i < count; ++i) {
                LocalFrame frame(env, 16);
                if (!frame.valid())
                    throw JavaException{};
                const auto write = env.GetObjectArrayElement(writes, i);
                pending(env);
                staged.push_back(readWrite(env, write));
            }
            builder_.transition(readTransition(env, declaration), staged);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            inputStatus_ = Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(env);
            inputStatus_ = Status::allocationFailure;
        }
    }

    rgn::StateMachineBuild build() noexcept {
        if (inputStatus_ != Status::ready)
            return {inputStatus_, {}};
        return builder_.build();
    }

private:
    const std::size_t maximumWrites_;
    rgn::WorkBudget work_;
    rgn::QuotaResource input_;
    rgn::WorkContext context_;
    rgn::StateMachineBuilder builder_;
    Status inputStatus_{Status::ready};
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
        return buildResult(*env,
                           "rgn/mission/StateMachine$Open",
                           "rgn/internal/jni/mission/NativeMissionInstance",
                           opened.status,
                           std::move(opened.instance));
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
