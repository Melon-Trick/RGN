// Generated from C++ values; do not edit.
#pragma once
#include "jni/support/generated_values.h"
#include "jni/navigation/profile/profile.h"
namespace rgn_java::jni::generated {
template <>
struct Codec<rgn::NavigationCaptureStatistics> {
    static jobject copy(JNIEnv& env, const rgn::NavigationCaptureStatistics& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.work);
        auto field1 = countValue(value.keyBytes);
        auto field2 = countValue(value.passes);
        auto field3 = countValue(value.weights);
        auto field4 = countValue(value.movementItems);
        auto field5 = countValue(value.durations);
        auto field6 = countValue(value.residentBytes);
        auto field7 = countValue(value.peakBytes);
        auto field8 = countValue(value.quotaControlBytes);
        auto field9 = countValue(value.captureControlBytes);
        return frame.pop(construct(env,
                                   "rgn/navigation/profile/ProfileComposition$CaptureStatistics",
                                   "(JJJJJJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6,
                                   field7,
                                   field8,
                                   field9));
    }
};
template <>
struct Codec<rgn::NavigationCompositionStatistics> {
    static jobject copy(JNIEnv& env, const rgn::NavigationCompositionStatistics& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.work);
        auto field1 = countValue(value.keyBytes);
        auto field2 = countValue(value.passes);
        auto field3 = countValue(value.residentBytes);
        auto field4 = countValue(value.peakBytes);
        auto field5 = countValue(value.quotaControlBytes);
        auto field6 = countValue(value.followingWeights);
        return frame.pop(construct(env,
                                   "rgn/navigation/profile/ProfileComposition$StagingStatistics",
                                   "(JJJJJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3,
                                   field4,
                                   field5,
                                   field6));
    }
};
template <>
struct Codec<rgn::NavigationProfileMemory> {
    static jobject copy(JNIEnv& env, const rgn::NavigationProfileMemory& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.movementResidentBytes);
        auto field1 = countValue(value.movementPeakBytes);
        auto field2 = countValue(value.followingResidentBytes);
        auto field3 = countValue(value.followingPeakBytes);
        return frame.pop(construct(env,
                                   "rgn/navigation/profile/ProfileComposition$TableStatistics",
                                   "(JJJJ)V",
                                   field0,
                                   field1,
                                   field2,
                                   field3));
    }
};
template <>
struct Codec<rgn_java::jni::profile::Statistics> {
    static jobject copy(JNIEnv& env, const rgn_java::jni::profile::Statistics& value) {
        LocalFrame frame(env, 64);
        checked(env, frame.valid());
        auto field0 = countValue(value.work);
        auto field1 = countValue(value.conversionPeakBytes);
        auto field2 = countValue(value.handleBytes);
        auto field3 = copyValue(env, value.capture);
        auto field4 = copyValue(env, value.staging);
        auto field5 = copyValue(env, value.tables);
        return frame.pop(
            construct(env,
                      "rgn/internal/jni/navigation/profile/ProfileStatistics",
                      "(JJJLjava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
                      field0,
                      field1,
                      field2,
                      field3,
                      field4,
                      field5));
    }
};
}
