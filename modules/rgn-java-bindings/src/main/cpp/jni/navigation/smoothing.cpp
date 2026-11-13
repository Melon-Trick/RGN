// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan/plan.h"
#include "session/session.h"
#include "../motion/smoothing/registry.h"
#include "../movement/values.h"
#include "../support/sequence.h"
#include "rgn_internal_jni_navigation_plan_NativePlan.h"
#include "rgn_internal_jni_navigation_session_NativeSession.h"

namespace rgn_java::jni::navigation {
namespace {
jobject
smoothingReport(JNIEnv& env, const rgn::NavigationSmoothing& result, std::size_t conversion) {
    const auto& value = result.report;
    const auto& statistics = value.statistics;
    const auto facts =
        construct(env,
                  "rgn/internal/jni/motion/smoothing/NativeSmoothing$Statistics",
                  "(JJJJZJJJLrgn/internal/jni/navigation/plan/NativePlan$SequenceStatistics;)V",
                  static_cast<jlong>(statistics.work),
                  static_cast<jlong>(statistics.attempts),
                  static_cast<jlong>(statistics.shortcuts),
                  static_cast<jlong>(statistics.peakScratchBytes),
                  jboolean(statistics.attemptLimited),
                  static_cast<jlong>(statistics.completedPasses),
                  static_cast<jlong>(statistics.reshapes),
                  static_cast<jlong>(statistics.rejectedReshapes),
                  sequenceStatistics(env, statistics.sequence));
    const auto cause = Call::current()->cause();
    const auto output = construct(
        env,
        "rgn/internal/jni/motion/smoothing/NativeSmoothing$Report",
        "(Lrgn/support/Status;Lrgn/movement/MovementStatus;Lrgn/movement/MovementRefusal;ZLrgn/internal/jni/navigation/NavigationValues$Problem;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Ljava/util/Optional;DDZJJLrgn/internal/jni/motion/smoothing/NativeSmoothing$Statistics;Ljava/util/Optional;)V",
        statusValue(env, result.problem),
        movement::movementStatus(env, value.status),
        movement::refusal(env, value.refusal),
        jboolean(result.committed),
        problem(env, result.problem),
        movement::revision(env, value.input),
        movement::revision(env, value.output),
        movement::revision(env, value.permissions),
        optional(env,
                 value.configuration ? movement::revision(env, *value.configuration) : nullptr),
        value.inputCost,
        value.outputCost,
        jboolean(value.changed),
        static_cast<jlong>(result.work),
        static_cast<jlong>(conversion),
        facts,
        optional(env, cause));
    Call::current()->resultOwnsCause(cause);
    return output;
}
template <class Owner>
jobject smooth(JNIEnv& env, Owner& owner, jobject registry, jobject input) {
    reserveLocals(env);
    auto& passes = readPeer<smoothing::RegistryPeer>(
        env, registry, "rgn/internal/jni/motion/smoothing/NativeSmoothingRegistry");
    Record values(env, input);
    rgn::WorkBudget work(size(values.wide("work")));
    rgn::QuotaResource memory(size(values.wide("maximumInputBytes")),
                              *std::pmr::new_delete_resource());
    rgn::NavigationSmoothing result;
    const auto fail = [&](rgn::NavigationIssue issue, rgn::MovementStatus detail) {
        result.problem.issue = issue;
        result.problem.movement = detail;
        result.report.status = detail;
    };
    try {
        const auto* sequence = owner.value->prepared();
        const auto& settings = owner.value->configuration().values().smoothing;
        if (!settings)
            fail(rgn::NavigationIssue::unsupported, rgn::MovementStatus::unsupported);
        else if (!sequence)
            fail(rgn::NavigationIssue::invalidInput, rgn::MovementStatus::invalidInput);
        else {
            const auto modelsInput = values.object("modelPhases", "Ljava/util/List;");
            const auto fixedInput = values.object("fixedJunctions", "Ljava/util/List;");
            Sequence list(env);
            const auto modelsCount = list.count(modelsInput), fixedCount = list.count(fixedInput);
            if (modelsCount < 0 || fixedCount < 0)
                fail(rgn::NavigationIssue::invalidInput, rgn::MovementStatus::invalidInput);
            else if (static_cast<std::size_t>(modelsCount) > settings->maximumModels
                     || static_cast<std::size_t>(fixedCount) > settings->maximumFixedJunctions)
                fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
            else if (!work.consume(static_cast<std::uint64_t>(modelsCount) + fixedCount))
                fail(rgn::NavigationIssue::workLimit, rgn::MovementStatus::workLimit);
            else {
                // M selected models/F boundaries: O(M+F) conversion, exact
                // temporary PMR payload; no graph/trajectory or Java roots copied.
                // Tree/host/VM/allocator costs are outside this explicit input cap.
                std::pmr::vector<std::shared_ptr<const rgn::MovementModel>> models(&memory);
                std::pmr::vector<std::size_t> fixed(&memory);
                models.reserve(modelsCount);
                fixed.reserve(fixedCount);
                const auto type = checked(env, env.FindClass("java/lang/Long"));
                const auto unbox = checked(env, env.GetMethodID(type, "longValue", "()J"));
                bool valid = true;
                const auto index = [&](jobject source, jint i) {
                    LocalFrame frame(env, 16);
                    if (!frame.valid())
                        throw JavaException{};
                    const auto item = list.at(source, i);
                    requireInstance(env, item, type);
                    const auto value = env.CallLongMethod(item, unbox);
                    pending(env);
                    return size(value);
                };
                for (jint i = 0; i < modelsCount; ++i) {
                    const auto position = index(modelsInput, i);
                    if (position >= sequence->phases().size()) {
                        valid = false;
                        break;
                    }
                    models.push_back(sequence->phases()[position].model);
                }
                for (jint i = 0; i < fixedCount; ++i)
                    fixed.push_back(index(fixedInput, i));
                env.DeleteLocalRef(type);
                if (!valid)
                    fail(rgn::NavigationIssue::invalidInput, rgn::MovementStatus::invalidInput);
                else
                    result = owner.value->smooth(
                        passes.value,
                        {movement::readRevision(
                             env, values.object("permissions", "Lrgn/support/Revision;")),
                         models,
                         fixed,
                         movement::readRevision(
                             env, values.object("sequence", "Lrgn/support/Revision;")),
                         values.flag("allowReshape")},
                        movement::readRevision(env,
                                               values.object("output", "Lrgn/support/Revision;")),
                        work);
            }
        }
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        fail(rgn::NavigationIssue::memoryLimit, rgn::MovementStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        fail(rgn::NavigationIssue::allocationFailure, rgn::MovementStatus::allocationFailure);
    }
    // A nested compiler may only observe bad_alloc from its upstream. Preserve
    // the actual owner quota's refusal, without treating heap failure as a cap.
    if (result.report.status == rgn::MovementStatus::allocationFailure) {
        bool quotaRefused;
        if constexpr (requires { owner.memory.failure(); })
            quotaRefused = owner.memory.failure() == rgn::NavigationIssue::memoryLimit;
        else
            quotaRefused = owner.memory.exhausted();
        if (quotaRefused) {
            result.report.status = rgn::MovementStatus::memoryLimit;
            result.problem.issue = rgn::NavigationIssue::memoryLimit;
            result.problem.movement = rgn::MovementStatus::memoryLimit;
        }
    }
    if constexpr (requires { owner.settled(); })
        owner.settled();
    result.work = work.used();
    return smoothingReport(env, result, memory.peak());
}
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_plan_NativePlan_smoothValue(
    JNIEnv* env, jclass, jlong handle, jobject registry, jobject input) {
    return invoke<jobject>(*env, [&] {
        auto& owner = *reinterpret_cast<navigation::PlanPeer*>(static_cast<std::uintptr_t>(handle));
        if (owner.world)
            owner.world->reset();
        return navigation::smooth(*env, owner, registry, input);
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_session_NativeSession_smoothValue(
    JNIEnv* env, jclass, jlong handle, jobject registry, jobject input) {
    return invoke<jobject>(*env, [&] {
        auto& owner = navigation::sessionPeer(handle);
        owner.begin();
        return navigation::smooth(*env, owner, registry, input);
    });
}
