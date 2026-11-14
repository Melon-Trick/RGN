// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "registry.h"
#include <jni.h>

namespace rgn_java::jni::navigation::factory {
// Technical projection for host algorithm callbacks. Native accounting replaces
// source/work/storage counters; the host owns only these reported search values.
struct AlgorithmInput {
    rgn::SourceRevision revision;
    std::uint64_t initial;
    rgn::SearchLimits limits;
};
struct AlgorithmSnapshot {
    rgn::SourceRevision revision;
    rgn::SearchStatus phase;
    std::size_t pathSize;
    double cost;
    std::size_t states, queued;
    std::uint64_t staleEntries;
};
struct RegistryLimits {
    std::size_t maximumStrategies, maximumKeyBytes;
    std::uint64_t work;
    std::size_t maximumWireBytes, maximumCallbackBytes;
    int maximumLiveQueries;
};
struct DelegationLimits {
    std::uint64_t maximumQueries, maximumDepth;
    std::size_t maximumKeyBytes;
};
enum class OperationStatus {
    ready,
    invalid,
    refused,
    workLimit,
    memoryLimit,
    allocationFailure,
    callbackFailure,
    unsupported,
    missingData,
    stale,
    cancelled,
    numericRange
};
struct RegistryReport {
    OperationStatus status;
    std::size_t strategies, keyBytes;
    std::uint64_t work;
    std::size_t controlBytes, liveQueries;
    std::uint64_t retirementFailures;
    std::size_t wireBytes{};
    bool captured{};
};
struct RegistryControls {
    std::size_t peerBytes, registryBytes, createWireBytes, reportWireBytes;
};
struct RegistryState;
struct RegistryBuild {
    OperationStatus status;
    std::size_t handleBytes, registryControlBytes;
    std::shared_ptr<RegistryState> state;
    std::uint64_t work{};
    std::size_t wireBytes{};
};
struct DelegateBuild {
    OperationStatus status;
    std::uint64_t id;
    AlgorithmSnapshot snapshot;
};
// JVM arguments are borrowed for the current call only. Their role is explicit
// in the backend; no jobject or raw address becomes a kernel contract.
struct CallbackInput {
    jobject value;
};
struct TextInput {
    jstring value;
};
struct RegistryHandle {
    RegistryPeer* value;
};
struct WorkspaceAddress {
    std::uintptr_t value;
};

RegistryBuild
create(RegistryLimits, DelegationLimits, CallbackInput lifecycle, std::size_t maximumHandleBytes);
RegistryControls controls() noexcept;
RegistryReport add(RegistryHandle, TextInput key, CallbackInput algorithm);
RegistryReport inspect(RegistryHandle);
std::unique_ptr<RegistryPeer> makeRegistryPeer(const std::shared_ptr<RegistryState>&);
jobject lifecycle(const std::shared_ptr<RegistryState>&) noexcept;

// Synchronous views. The token identifies the active QueryScope, not an address.
rgn::SearchEvaluation evaluate(std::uint64_t token, rgn::SearchState);
rgn::SearchSourceStatus expand(std::uint64_t token, rgn::SearchState, CallbackInput consumer);
rgn::SearchSourceStatus exhaustion(std::uint64_t token);
WorkspaceAddress workspace(std::uint64_t token, std::size_t bytes, std::size_t alignment);
OperationStatus failure(std::uint64_t token);
OperationStatus reject(std::uint64_t token);
bool offer(std::uint64_t token, rgn::SearchPathStep);
DelegateBuild delegate(std::uint64_t token, TextInput key, rgn::SearchLimits);
AlgorithmSnapshot readDelegate(std::uint64_t token, std::uint64_t id);
AlgorithmSnapshot advanceDelegate(std::uint64_t token, std::uint64_t id, std::uint64_t maximum);
AlgorithmSnapshot cancelDelegate(std::uint64_t token, std::uint64_t id);
OperationStatus copyDelegate(std::uint64_t token,
                             std::uint64_t id,
                             CallbackInput output,
                             std::uint64_t expectedSize);
void failedConversion(std::uint64_t token) noexcept;
}
