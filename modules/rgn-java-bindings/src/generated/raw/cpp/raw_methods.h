// Generated callback descriptors; do not edit.
#pragma once
#include "jni/support/callback_dispatch.h"
namespace rgn_java::jni::navigation::raw::values {
inline constexpr char callbackClass[] = "rgn/internal/jni/navigation/search/RawCallbacks";
struct MethodIds {
    MethodIds(JNIEnv& env, const CallbackDispatch& dispatch) {
        spaceRevision = dispatch.method(
            env, "spaceRevision", "(Lrgn/navigation/search/SearchSpace;)Lrgn/support/Revision;");
        graphRevision =
            dispatch.method(env,
                            "graphRevision",
                            "(Lrgn/navigation/search/RevisableSearchGraph;)Lrgn/support/Revision;");
        spaceExhaustion = dispatch.method(
            env,
            "spaceExhaustion",
            "(Lrgn/navigation/search/SearchSpace;)Lrgn/navigation/search/SearchSpace$Availability;");
        graphExhaustion = dispatch.method(
            env,
            "graphExhaustion",
            "(Lrgn/navigation/search/RevisableSearchGraph;)Lrgn/navigation/search/SearchSpace$Availability;");
        evaluate = dispatch.method(
            env,
            "evaluate",
            "(Lrgn/navigation/search/SearchSpace;JJ)Lrgn/navigation/search/SearchSpace$Evaluation;");
        expand = dispatch.method(
            env,
            "expand",
            "(Lrgn/navigation/search/SearchSpace;JJ)Lrgn/navigation/search/SearchSpace$Availability;");
        presence = dispatch.method(
            env,
            "presence",
            "(Lrgn/navigation/search/RevisableSearchGraph;JJ)Lrgn/navigation/search/RevisableSearchGraph$Presence;");
        estimate = dispatch.method(
            env,
            "estimate",
            "(Lrgn/navigation/search/RevisableSearchGraph;JJJ)Lrgn/navigation/search/RevisableSearchGraph$Bound;");
        arcs = dispatch.method(
            env,
            "arcs",
            "(Lrgn/navigation/search/RevisableSearchGraph;JLrgn/navigation/search/RevisableSearchGraph$Adjacency;J)Lrgn/navigation/search/SearchSpace$Availability;");
    }
    jmethodID spaceRevision{};
    jmethodID graphRevision{};
    jmethodID spaceExhaustion{};
    jmethodID graphExhaustion{};
    jmethodID evaluate{};
    jmethodID expand{};
    jmethodID presence{};
    jmethodID estimate{};
    jmethodID arcs{};
};
}
