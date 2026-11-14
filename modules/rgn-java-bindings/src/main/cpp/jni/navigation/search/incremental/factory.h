// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../factory.h"

namespace rgn_java::jni::navigation::incremental {
struct Capabilities {
    bool movingStart, refresh;
};
struct AlgorithmInput {
    rgn::SourceRevision graph;
    rgn::IncrementalSearchRequest request;
    rgn::IncrementalSearchLimits limits;
};
struct AlgorithmSnapshot {
    rgn_java::jni::navigation::factory::AlgorithmSnapshot search;
    std::uint64_t ownSteps, ownExpansions;
    std::size_t ownPendingChangedStates;
};
enum class Operation {
    update,
    reanchor,
    refresh
};
struct AlgorithmChange {
    Operation operation;
    rgn::SourceRevision graph;
    rgn::IncrementalSearchRequest request;
    std::size_t changedStates;
};
struct AlgorithmMutation {
    rgn::IncrementalUpdateStatus disposition;
    rgn::SearchStatus problem;
    rgn_java::jni::navigation::incremental::AlgorithmSnapshot snapshot;
};
struct DelegateReport {
    rgn_java::jni::navigation::factory::OperationStatus status;
    std::uint64_t id;
    rgn::IncrementalSearchReport report;
    std::uint64_t grantWork;
};
struct DelegateMutation {
    rgn_java::jni::navigation::factory::OperationStatus status;
    rgn::IncrementalUpdateStatus disposition;
    rgn::SearchStatus problem;
    std::uint64_t work;
    rgn::IncrementalSearchReport current;
    std::uint64_t grantWork;
};
// These are synchronous JVM borrows and typed native values, never C25 handles.
rgn_java::jni::navigation::factory::RegistryReport
    add(rgn_java::jni::navigation::factory::RegistryHandle,
        rgn_java::jni::navigation::factory::TextInput,
        rgn_java::jni::navigation::factory::CallbackInput,
        Capabilities);
rgn::SearchPresence presence(std::uint64_t token, rgn::SearchState);
rgn::SearchBound estimate(std::uint64_t token, rgn::SearchState from, rgn::SearchState to);
rgn::SearchSourceStatus arcs(std::uint64_t token,
                             rgn::SearchState,
                             rgn::SearchAdjacency,
                             rgn_java::jni::navigation::factory::CallbackInput);
rgn::SearchSourceStatus exhaustion(std::uint64_t token);
rgn_java::jni::navigation::factory::WorkspaceAddress
workspace(std::uint64_t token, std::size_t bytes, std::size_t alignment);
rgn_java::jni::navigation::factory::OperationStatus failure(std::uint64_t token);
rgn::SearchState changedState(std::uint64_t token, std::size_t index);
std::uint64_t remainingSteps(std::uint64_t token);
bool offer(std::uint64_t token, rgn::SearchPathStep);
DelegateReport delegate(std::uint64_t token,
                        rgn_java::jni::navigation::factory::TextInput,
                        rgn::IncrementalSearchLimits);
DelegateReport readDelegate(std::uint64_t token, std::uint64_t id);
DelegateReport advanceDelegate(std::uint64_t token, std::uint64_t id, std::uint64_t maximumSteps);
DelegateReport cancelDelegate(std::uint64_t token, std::uint64_t id);
DelegateMutation mutateDelegate(std::uint64_t token, std::uint64_t id);
rgn_java::jni::navigation::factory::OperationStatus releaseDelegate(std::uint64_t token,
                                                                    std::uint64_t id);
rgn_java::jni::navigation::factory::OperationStatus
copyDelegate(std::uint64_t token,
             std::uint64_t id,
             rgn_java::jni::navigation::factory::CallbackInput,
             std::uint64_t expectedSize);
void failedConversion(std::uint64_t token) noexcept;
rgn_java::jni::navigation::factory::OperationStatus reject(std::uint64_t token);
}
