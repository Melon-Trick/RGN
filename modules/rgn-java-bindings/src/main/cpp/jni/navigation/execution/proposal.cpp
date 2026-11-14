// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../plan/plan.h"
#include "../session/session.h"
#include "../steering/owner.h"
#include "../../motion/avoidance/input.h"
#include "../../motion/steering/values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_execution_NativeExecution.h"

namespace rgn_java::jni::navigation::execution {
namespace {
View currentView(const PlanPeer& owner) {
    return view(owner.execution);
}
View currentView(const SessionPeer& owner) {
    return owner.executionView();
}
View currentView(const steering_execution::Peer& owner) {
    return view(owner.value);
}
rgn::WorkBudget& work(PlanPeer& owner) {
    return owner.work;
}
rgn::WorkBudget& work(SessionPeer& owner) {
    if (!owner.executionWork)
        throw std::logic_error("Missing admitted execution grant");
    return *owner.executionWork;
}
rgn::WorkBudget& work(steering_execution::Peer& owner) {
    return owner.work;
}
std::optional<rgn::ExecutionProposal> propose(PlanPeer& owner,
                                              const rgn::MovementObservation& observation,
                                              double step,
                                              const rgn::AvoidancePhaseInput* input) {
    return owner.execution->propose(observation, step, input);
}
std::optional<rgn::ExecutionProposal> propose(SessionPeer& owner,
                                              const rgn::MovementObservation& observation,
                                              double step,
                                              const rgn::AvoidancePhaseInput* input) {
    const auto result = owner.value->propose(observation, step, input);
    owner.settled();
    return result;
}
std::optional<rgn::ExecutionProposal> propose(steering_execution::Peer& owner,
                                              const rgn::MovementObservation& observation,
                                              double step,
                                              const rgn::AvoidancePhaseInput* input) {
    return owner.value->propose(observation, step, input);
}
jobject attempt(JNIEnv& env,
                const char* code,
                const View& owner,
                const std::optional<rgn::ExecutionProposal>& proposal = {}) {
    const auto cause = Call::current()->cause();
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/execution/NativeExecution$Attempt",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/execution/NativeExecution$Result;)V",
        status(env, code),
        result(env,
               owner,
               proposal ? std::optional{proposal->update} : current(owner),
               proposal && proposal->command ? &*proposal->command : nullptr,
               false));
    // The enclosing Attempt, not its temporary nested Result, publishes the cause.
    Call::current()->resultOwnsCause(cause);
    return output;
}
template <class Owner>
jobject propose(
    JNIEnv& env, Owner& owner, jobject observation, double step, jobject input, bool coordinated) {
    owner.begin();
    if (!currentView(owner).report)
        return attempt(env, "ABSENT", currentView(owner));
    const char* code = "READY";
    std::optional<rgn::ExecutionProposal> proposal;
    try {
        // Constant owner dispatch and borrowed population capture. For P peers
        // and B alternative branches, Input performs O(P+B) conversion work and
        // temporary PMR under the ORIGINAL execution grant/resource. It retains
        // no new owner, index, model registry or grant after this call. Kernel
        // phase checks, callbacks, VM/control overhead are separate costs.
        avoidance::Input avoidance(env, input, coordinated, work(owner), owner.memory);
        proposal =
            propose(owner, movement::readObservation(env, observation), step, avoidance.get());
        if (!proposal)
            code = "ABSENT";
    } catch (const steering::Refusal& refusal) {
        code = steering::statusName(refusal.status);
    } catch (const avoidance::Refusal&) {
        code = "INVALID";
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        code = "MEMORY_LIMIT";
    } catch (const std::bad_alloc&) {
        code = "ALLOCATION_FAILURE";
    }
    return attempt(env, code, currentView(owner), proposal);
}
bool instance(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    const bool matches = env.IsInstanceOf(value, type);
    env.DeleteLocalRef(type);
    return matches;
}
}
jobject propose(
    JNIEnv& env, jobject owner, jobject observation, double step, jobject input, bool coordinated) {
    reserveLocals(env);
    required(env, owner);
    constexpr auto plan = "rgn/internal/jni/navigation/plan/NativePlan";
    constexpr auto session = "rgn/internal/jni/navigation/session/NativeSession";
    constexpr auto local = "rgn/internal/jni/navigation/steering/NativeSteeringExecution";
    // readPeer checks the actual class, creating Java thread and live peer under
    // the common Call guard. No raw token, second ownership table or retained loan.
    if (instance(env, owner, plan))
        return propose(
            env, readPeer<PlanPeer>(env, owner, plan), observation, step, input, coordinated);
    if (instance(env, owner, session))
        return propose(
            env, readPeer<SessionPeer>(env, owner, session), observation, step, input, coordinated);
    if (instance(env, owner, local))
        return propose(env,
                       readPeer<steering_execution::Peer>(env, owner, local),
                       observation,
                       step,
                       input,
                       coordinated);
    raise(env, "java/lang/IllegalArgumentException", "An RGN native execution owner is required");
    throw JavaException{};
}
}

using namespace rgn_java::jni;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_execution_NativeExecution_proposeWithInput(JNIEnv* env,
                                                                            jclass,
                                                                            jobject owner,
                                                                            jobject observation,
                                                                            jdouble step,
                                                                            jobject input,
                                                                            jboolean coordinated) {
    return invoke<jobject>(*env, [&] {
        return navigation::execution::propose(
            *env, owner, observation, step, input, coordinated != JNI_FALSE);
    });
}
