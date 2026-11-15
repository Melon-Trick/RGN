// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "access.h"
#include "../../motion/avoidance/input.h"
#include "../../motion/steering/values.h"
#include "../../movement/values.h"
#include "rgn_internal_jni_navigation_execution_NativeExecution.h"

namespace rgn_java::jni::navigation::execution {
namespace {
jobject attempt(JNIEnv& env,
                const char* code,
                const View& owner,
                const avoidance::InputMetrics& metrics,
                const std::optional<rgn::ExecutionProposal>& proposal = {}) {
    const auto cause = Call::current()->cause();
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/execution/NativeExecution$Attempt",
        "(Lrgn/support/Status;Lrgn/internal/jni/navigation/execution/NativeExecution$Result;JJ)V",
        status(env, code),
        result(env,
               owner,
               proposal ? std::optional{proposal->update} : current(owner),
               proposal && proposal->command ? &*proposal->command : nullptr,
               false),
        static_cast<jlong>(metrics.work),
        static_cast<jlong>(metrics.peakBytes));
    // The enclosing Attempt, not its temporary nested Result, publishes the cause.
    Call::current()->resultOwnsCause(cause);
    return output;
}
template <class Owner>
jobject propose(JNIEnv& env,
                Owner& owner,
                jobject ownerObject,
                jobject observation,
                double step,
                jobject input,
                bool coordinated,
                jobject conversion) {
    owner.begin();
    avoidance::InputMetrics metrics;
    if (!detail::currentView(owner).report)
        return attempt(env, "ABSENT", detail::currentView(owner), metrics);
    const char* code = "READY";
    std::optional<rgn::ExecutionProposal> proposal;
    try {
        // Constant owner dispatch and borrowed population capture. For P peers
        // and B alternative branches, Input performs O(P+B) conversion work and
        // temporary PMR under the original grant/resource, or the caller's
        // explicit conversion grant/PMR when supplied. Kernel verification keeps
        // its ORIGINAL execution grant. No owner/index/model registry is added;
        // VM/control and callback/kernel work are separate from conversion.
        const auto observed = movement::readObservation(env, observation);
        const avoidance::PublicProposal publicProposal{ownerObject, observed};
        avoidance::Input avoidance(env,
                                   input,
                                   coordinated,
                                   detail::work(owner),
                                   owner.memory,
                                   conversion,
                                   &metrics,
                                   &publicProposal);
        proposal = detail::propose(owner, observed, step, avoidance.get());
        if (!proposal)
            code = "ABSENT";
    } catch (const steering::Refusal& refusal) {
        code = steering::statusName(refusal.status);
    } catch (const avoidance::Refusal& refusal) {
        code = refusal.status == avoidance::Kind::stale ? "STALE" : "INVALID";
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        code = "MEMORY_LIMIT";
    } catch (const std::bad_alloc&) {
        code = "ALLOCATION_FAILURE";
    }
    return attempt(env, code, detail::currentView(owner), metrics, proposal);
}
}
jobject propose(JNIEnv& env,
                jobject owner,
                jobject observation,
                double step,
                jobject input,
                bool coordinated,
                jobject conversion) {
    return detail::withOwner(env, owner, [&](auto& value) {
        return propose(env, value, owner, observation, step, input, coordinated, conversion);
    });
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
                                                                            jboolean coordinated,
                                                                            jobject conversion) {
    return invoke<jobject>(*env, [&] {
        return navigation::execution::propose(
            *env, owner, observation, step, input, coordinated != JNI_FALSE, conversion);
    });
}
