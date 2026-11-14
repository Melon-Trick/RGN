// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "values.h"
#include "../plan/plan.h"
#include "../session/session.h"
#include "../steering/owner.h"
#include <type_traits>
#include <variant>

namespace rgn_java::jni::navigation::execution {
namespace detail {
inline auto& slot(PlanPeer& owner) {
    return owner.execution;
}
inline const auto& slot(const PlanPeer& owner) {
    return owner.execution;
}
inline auto& slot(steering_execution::Peer& owner) {
    return owner.value;
}
inline const auto& slot(const steering_execution::Peer& owner) {
    return owner.value;
}
template <class Owner>
View currentView(const Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>)
        return owner.executionView();
    else
        return view(slot(owner));
}
template <class Owner>
rgn::WorkBudget& work(Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>) {
        if (!owner.executionWork)
            throw std::logic_error("Missing admitted execution grant");
        return *owner.executionWork;
    } else
        return owner.work;
}
template <class Owner>
rgn::MovementWorld& world(Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>)
        return owner.live->value();
    else
        return owner.world->value();
}
template <class Owner>
std::optional<rgn::ExecutionProposal> propose(Owner& owner,
                                              const rgn::MovementObservation& observation,
                                              double step,
                                              const rgn::AvoidancePhaseInput* input = nullptr) {
    if constexpr (std::is_same_v<Owner, SessionPeer>) {
        const auto result = owner.value->propose(observation, step, input);
        owner.settled();
        return result;
    } else {
        auto& execution = slot(owner);
        return execution ? std::optional{execution->propose(observation, step, input)}
                         : std::nullopt;
    }
}
template <class Owner>
std::optional<rgn::ExecutionUpdate> acknowledge(Owner& owner,
                                                const rgn::ExecutionReceipt& receipt) {
    if constexpr (std::is_same_v<Owner, SessionPeer>) {
        const auto result = owner.value->acknowledge(receipt);
        owner.settled();
        return result;
    } else {
        auto& execution = slot(owner);
        return execution ? std::optional{execution->acknowledge(receipt)} : std::nullopt;
    }
}
template <class Owner>
std::optional<rgn::ExecutionUpdate> interrupt(Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>)
        return owner.value->requestInterruption();
    else {
        auto& execution = slot(owner);
        return execution ? std::optional{execution->requestInterruption()} : std::nullopt;
    }
}
template <class Owner>
std::optional<rgn::MovementEngagement> engagement(const Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>)
        return owner.value->engagement();
    else {
        const auto& execution = slot(owner);
        return execution ? execution->engagement() : std::nullopt;
    }
}
template <class Owner>
std::optional<rgn::NavigationStop> stopped(const Owner& owner) {
    if constexpr (std::is_same_v<Owner, SessionPeer>)
        return owner.value->stopped();
    else {
        const auto& execution = slot(owner);
        return execution ? rgn::NavigationStop::capture(*execution) : std::nullopt;
    }
}
inline bool instance(JNIEnv& env, jobject value, const char* name) {
    const auto type = checked(env, env.FindClass(name));
    const bool matches = env.IsInstanceOf(value, type);
    env.DeleteLocalRef(type);
    return matches;
}
using Owner = std::variant<PlanPeer*, SessionPeer*, steering_execution::Peer*>;
inline Owner readOwner(JNIEnv& env, jobject owner) {
    required(env, owner);
    constexpr auto plan = "rgn/internal/jni/navigation/plan/NativePlan";
    constexpr auto session = "rgn/internal/jni/navigation/session/NativeSession";
    constexpr auto local = "rgn/internal/jni/navigation/steering/NativeSteeringExecution";
    // Three fixed types: O(1) dispatch/time/stack, no allocation, retained owner,
    // handle directory or new grant. JNI lookup/VM and the kernel call are
    // separate costs. Call excludes reentrance; readPeer checks live Java thread
    // and handle before any typed access. The borrowed variant dies on return.
    if (instance(env, owner, plan))
        return &readPeer<PlanPeer>(env, owner, plan);
    if (instance(env, owner, session))
        return &readPeer<SessionPeer>(env, owner, session);
    if (instance(env, owner, local))
        return &readPeer<steering_execution::Peer>(env, owner, local);
    raise(env, "java/lang/IllegalArgumentException", "An RGN native execution owner is required");
    throw JavaException{};
}
// Adapt the existing Java enter/leave protocol, without another owner flag or
// persistent loan. Resolve both methods before enter, so lookup failure cannot
// leave the original owner engaged. Cleanup preserves any pending Java error.
class OwnerScope final {
public:
    OwnerScope(JNIEnv& env, jobject owner) : env_(env), owner_(owner) {
        type_ = checked(env_, env_.FindClass("rgn/internal/jni/support/NativeOwner"));
        const auto enter = checked(env_, env_.GetMethodID(type_, "enter", "()J"));
        leave_ = checked(env_, env_.GetMethodID(type_, "leave", "()V"));
        env_.CallNonvirtualLongMethod(owner_, type_, enter);
        pending(env_);
    }
    ~OwnerScope() {
        const auto earlier = env_.ExceptionOccurred();
        if (earlier)
            env_.ExceptionClear();
        env_.CallNonvirtualVoidMethod(owner_, type_, leave_);
        const bool cleanupFailed = env_.ExceptionCheck();
        if (earlier) {
            if (cleanupFailed)
                env_.ExceptionClear();
            env_.Throw(earlier);
            env_.DeleteLocalRef(earlier);
        }
        env_.DeleteLocalRef(type_);
    }
    OwnerScope(const OwnerScope&) = delete;
    OwnerScope& operator=(const OwnerScope&) = delete;

private:
    JNIEnv& env_;
    jobject owner_;
    jclass type_{};
    jmethodID leave_{};
};
template <class Function>
decltype(auto) withOwner(JNIEnv& env, jobject owner, Function&& operation) {
    reserveLocals(env);
    const auto captured = readOwner(env, owner);
    OwnerScope scope(env, owner);
    return std::visit([&](auto* peer) -> decltype(auto) { return operation(*peer); }, captured);
}
}
}
