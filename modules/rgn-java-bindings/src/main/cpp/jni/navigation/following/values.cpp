// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../movement/values.h"
#include <bit>
namespace rgn_java::jni::navigation::following {
jobject guide(JNIEnv& env,
              const rgn::NavigationConfiguration& configuration,
              const rgn::MovementSequence* sequence,
              std::uint64_t episode) {
    if (!configuration.values().following || !sequence)
        return optional(env, nullptr);
    // O(1) actual metadata; no path inspection, phase/model copy or new grant.
    // Java/VM construction is excluded from native work/payload counters.
    return optional(env,
                    construct(env,
                              "rgn/motion/following/PathFollowing$Guide",
                              "(Lrgn/support/Revision;JJ)V",
                              movement::revision(env, sequence->revision()),
                              static_cast<jlong>(sequence->phases().size()),
                              std::bit_cast<jlong>(episode)));
}
jobject report(JNIEnv& env,
               const execution::View& owner,
               const rgn::NavigationAdmission& result,
               std::uint64_t work,
               std::size_t conversion,
               std::size_t controls) {
    reserveLocals(env);
    const auto cause = Call::current()->cause();
    jobject following{};
    if (result.following) {
        const auto& value = *result.following;
        const auto& stats = value.statistics;
        following = construct(
            env,
            "rgn/internal/jni/navigation/following/NativeFollowing$Report",
            "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/movement/MovementStatus;JJJJ)V",
            movement::revision(env, value.input),
            movement::revision(env, value.policy),
            movement::revision(env, value.permissions),
            movement::revision(env, value.configuration),
            movement::movementStatus(env, value.status),
            static_cast<jlong>(stats.work),
            static_cast<jlong>(stats.residentBytes),
            static_cast<jlong>(stats.peakBytes),
            static_cast<jlong>(stats.quotaControlBytes));
    }
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/following/NativeFollowing$Result",
        "(Lrgn/internal/jni/navigation/execution/NativeExecution$Admission;Ljava/util/Optional;J)V",
        execution::admission(env, owner, result, work, controls, false),
        optional(env, following),
        static_cast<jlong>(conversion));
    Call::current()->resultOwnsCause(cause);
    return output;
}
}
