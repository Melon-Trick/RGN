// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>
#include <rgn/planning/search_registry.h>

namespace rgn {
// Built-in LPA*/D* Lite/D* order by exact sum of binary64 arc values, then transition count; no
// epsilon or quantization. Hop minimality is among EXACT-cost ties, not equal
// rounded display values. Keys/bounds share that additive domain. Public cost
// and path prefixes round once, nearest/even. Overflow of the finite output
// domain or the hop count is a refusal. No rounded-prefix completion scan.
struct IncrementalSearchRequest {
    SearchState initial, terminal;
    SourceRevision revision;
};
struct IncrementalSearchLimits {
    std::size_t maximumStates, maximumQueuedEntries, maximumRetainedBytes, maximumScratchBytes,
        maximumChangedStates;
};
struct IncrementalSearchReport {
    // revision is the explicit composite request revision, graph is separate.
    // Work/calls/expansions/generated are for this accepted episode; live states,
    // queue and retained peak cover the session. Counters settle at API boundaries.
    SearchReport search;
    SourceRevision graph;
    std::uint64_t episode{}, totalWork{};
    std::size_t peakScratchBytes{}, pendingChangedStates{};
};
enum class IncrementalUpdateStatus {
    accepted,
    busy,
    terminal,
    invalidUpdate,
    requiresRestart,
    refused
};
struct IncrementalSearchUpdate {
    IncrementalUpdateStatus status;
    SearchStatus problem;
    std::uint64_t work{};
    bool accepted() const noexcept {
        return status == IncrementalUpdateStatus::accepted;
    }
};
// Owner-thread, non-reentrant session, distinct from a one-attempt NavigationPlan.
// Owns its algorithm workspace; graph snapshots and change batches are shared
// immutable owners, NOT complete graph copies per agent. Supplied upstream lives
// until destruction; external graph/model/program storage has its own owners.
// Current episode's grant outlives its calls and copy, until accepted replacement.
// No IO/actuation or implicit replan/restart. Failure/cancellation is terminal.
class IncrementalSearchSession {
public:
    virtual ~IncrementalSearchSession() = default;
    virtual IncrementalSearchReport report() const noexcept = 0;
    // Slice counts dirty states and queue pops, not callback time or every arc.
    // Same explicit grant across slices; scratch byte cap remains applicable.
    virtual IncrementalSearchReport advance(std::uint64_t maximumSteps) = 0;
    // Only found/noPath can accept a new complete update and explicit grant.
    // LPA* requires fixed anchors/domain; incompatible changes require restart.
    // Preflight refusal keeps old DATA (not validity in the new physical world).
    // Accepted update invalidates old publication; later failure is terminal.
    virtual IncrementalSearchUpdate update(std::shared_ptr<const RevisableSearchGraph>,
                                           const SearchChangeSet&,
                                           IncrementalSearchRequest,
                                           WorkBudget&) = 0;
    // Same immutable graph, newer request revision and explicit episode grant.
    // D* Lite and original D* permit a different PRESENT canonical initial ID,
    // terminal fixed. Original D* uses historical h/k and NEW/OPEN/CLOSED tags;
    // it does not use heuristic keys/km, rhs or alias the D* Lite recurrence.
    // No ID mutation/physical actuation. No-op requests cannot buy new grants.
    // LPA* and extensions without this capability explicitly require restart.
    virtual IncrementalSearchUpdate reanchor(IncrementalSearchRequest, WorkBudget&) {
        return {IncrementalUpdateStatus::requiresRestart, SearchStatus::unsupported, 0};
    }
    // An explicit episode for the same endpoints and graph. Strategies may
    // reuse their search state with the supplied new request revision and grant.
    virtual IncrementalSearchUpdate refresh(IncrementalSearchRequest, WorkBudget&) {
        return {IncrementalUpdateStatus::requiresRestart, SearchStatus::unsupported, 0};
    }
    virtual void cancel() noexcept = 0;
    // Whole output or no writes. IDs retain their revision-scoped meaning.
    // A work refusal terminates this episode; no new copy/repair grant is hidden.
    virtual SearchCopyStatus copyPath(std::span<SearchPathStep>) noexcept = 0;
};
using IncrementalSearchFactory = std::function<std::unique_ptr<IncrementalSearchSession>(
    std::shared_ptr<const RevisableSearchGraph>,
    IncrementalSearchRequest,
    IncrementalSearchLimits,
    WorkBudget&,
    std::pmr::memory_resource&)>;
enum class IncrementalCreationStatus {
    ready,
    unknownStrategy,
    invalidInput,
    invalidFactory,
    allocationFailure,
    callbackFailure
};
struct IncrementalSearchCreation {
    IncrementalCreationStatus status;
    std::unique_ptr<IncrementalSearchSession> session;
};
// Composition only, serialized. Keys/factories/control are separately owned,
// outside session payload quotas. Queries own what they need after this registry
// dies. No registration of absent algorithms or replacement of an existing key.
class IncrementalSearchRegistry {
public:
    IncrementalSearchRegistry();
    bool add(std::string key, IncrementalSearchFactory);
    IncrementalSearchCreation create(std::string_view,
                                     std::shared_ptr<const RevisableSearchGraph>,
                                     IncrementalSearchRequest,
                                     IncrementalSearchLimits,
                                     WorkBudget&,
                                     std::pmr::memory_resource&) const noexcept;

private:
    std::unordered_map<std::string, IncrementalSearchFactory> factories_;
};
} // namespace rgn
