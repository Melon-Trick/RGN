// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../factory.h"
#include "../changes.h"
#include "../incremental/factory.h"
namespace rgn_java::jni::navigation::raw {
struct Limits {
    std::uint64_t work;
    std::size_t maximumKeyBytes, maximumOutputBytes, maximumCallbackBytes, maximumWireBytes,
        maximumControlBytes;
    int maximumPathSteps;
};
struct Controls {
    std::size_t peerBytes, staticSourceBytes, graphBytes, grantBytes;
};
Controls controls() noexcept;
bool ownerCallActive() noexcept;
struct Metrics {
    std::uint64_t grantWork;
    std::size_t outputPeakBytes, controlBytes, wireBytes;
};
struct StaticReport {
    rgn_java::jni::navigation::factory::OperationStatus status;
    rgn::SearchReport search;
    Metrics metrics;
    jobject failure;
};
struct IncrementalReport {
    rgn_java::jni::navigation::factory::OperationStatus status;
    rgn::IncrementalSearchReport search;
    Metrics metrics;
    jobject failure;
};
enum class Operation {
    read,
    advance,
    cancel
};
class Peer;
struct Handle {
    Peer* value;
};
// Result/owner publication is JNI-specific. Field codecs derive from the records
// above; these methods construct the complete Java result under the same Call.
jobject openStatic(JNIEnv*,
                   rgn_java::jni::navigation::factory::CallbackInput registries,
                   rgn_java::jni::navigation::factory::CallbackInput source,
                   rgn_java::jni::navigation::factory::TextInput key,
                   rgn::SearchState initial,
                   rgn::SearchLimits,
                   Limits);
jobject openIncremental(JNIEnv*,
                        rgn_java::jni::navigation::factory::CallbackInput registries,
                        rgn_java::jni::navigation::factory::CallbackInput graph,
                        rgn_java::jni::navigation::factory::TextInput key,
                        rgn::IncrementalSearchRequest,
                        rgn::IncrementalSearchLimits,
                        Limits);
jobject staticQuery(JNIEnv*, Handle, Operation, std::uint64_t maximum);
jobject incrementalQuery(JNIEnv*, Handle, Operation, std::uint64_t maximum);
jobject copyStatic(JNIEnv*, Handle);
jobject copyIncremental(JNIEnv*, Handle);
jobject mutate(JNIEnv*,
               Handle,
               rgn_java::jni::navigation::incremental::Operation,
               rgn_java::jni::navigation::factory::CallbackInput graph,
               rgn_java::jni::navigation::factory::CallbackInput changes,
               rgn::IncrementalSearchRequest,
               std::uint64_t work);
jobject failure(JNIEnv*, Handle);
void destroy(JNIEnv*, Handle);
bool offerTransition(std::uint64_t token, rgn::SearchTransition);
bool offerArc(std::uint64_t token, rgn::SearchArc);
void failedConversion(std::uint64_t token) noexcept;
}
