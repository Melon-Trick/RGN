// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <memory>
#include <optional>
#include <utility>

namespace rgn {
struct SearchArc {
    SearchState from, target;
    SearchAction action;
    double cost;
    int priority;
};
enum class SearchAdjacency {
    outgoing,
    incoming
};
struct SearchPresence {
    SearchSourceStatus status;
    bool present;
};
struct SearchBound {
    SearchSourceStatus status;
    double value;
};
class SearchArcSink {
public:
    virtual ~SearchArcSink() = default;
    // Synchronous borrowed data; false must stop enumeration immediately.
    virtual bool offer(const SearchArc&) = 0;
};
// Immutable snapshot with a stable semantic ID domain across compatible
// revisions. IDs (including zero) never change meaning or alias removed states.
// Frame/body/profile/generation/bound semantics must remain compatible; a new
// domain requires explicit restart. No inferred mapping of regenerated ordinals.
// Shared data does NOT authorize concurrent/reentrant callbacks: owner-thread.
// No IO, actuation or query traversal state belongs in this graph.
class RevisableSearchGraph {
public:
    virtual ~RevisableSearchGraph() = default;
    virtual SourceRevision revision() const noexcept = 0;
    // ready + false explicitly represents an absent/deleted state.
    virtual SearchPresence presence(SearchState, WorkContext&) const = 0;
    // Enumerate ALL incident directed arcs of a present state, with ORIGINAL
    // from/target orientation even for incoming. Distinct parallel actions are
    // allowed; (from,target,action) is unique. Costs finite/nonnegative, including
    // zero. Incoming arcs are never inverse physical programs. ready promises
    // complete enumeration; propagate failures and cooperate with work/scratch.
    virtual SearchSourceStatus
    arcs(SearchState, SearchAdjacency, SearchArcSink&, WorkContext&) const = 0;
    // Scalar lower bound in the SAME units as arc cost, finite/nonnegative,
    // zero from a state to itself. Consistent for each accepted graph version,
    // stable under its ID domain. D* Lite additionally requires the directed
    // triangle inequality h(a,c)<=h(a,b)+h(b,c) for starts a,b and every c;
    // its reversed search checks h(start,v)<=h(start,u)+cost(u,v) on visited
    // original arcs. Unvisited triples remain the provider's guarantee.
    // A supplied zero bound is valid, not a hidden
    // replacement for invalid data. Callbacks/allocations have their own cost.
    virtual SearchBound estimate(SearchState from, SearchState to, WorkContext&) const = 0;
    // Constant/nonthrowing completeness metadata; ready alone can authorize
    // noPath in the declared discrete model. This does not validate a body.
    virtual SearchSourceStatus exhaustionStatus() const noexcept = 0;
};

struct SearchChangeLimits {
    std::size_t maximumInputStates, maximumBytes;
};
enum class SearchChangeStatus {
    ready,
    invalidRevision,
    stateLimit,
    workLimit,
    memoryLimit,
    allocationFailure,
    resourceFailure
};
struct SearchChangeStatistics {
    std::uint64_t work{};
    std::size_t inputStates{}, changedStates{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
};
namespace search_detail {
struct ChangeStorage;
}
class SearchChangeSetBuilder;
// Owned immutable batch; copies share its directory, never a history of views.
// states() borrows this owner, sorted unique numeric IDs. All incident changes,
// including BOTH endpoints of deleted arcs/states, must be listed by the
// publisher. Construction cannot prove omissions without scanning the graph.
class SearchChangeSet {
public:
    SourceRevision from() const noexcept;
    SourceRevision to() const noexcept;
    std::span<const SearchState> states() const noexcept;
    SearchChangeStatistics statistics() const noexcept;

private:
    friend class SearchChangeSetBuilder;
    explicit SearchChangeSet(std::shared_ptr<const search_detail::ChangeStorage> data)
        : data_(std::move(data)) {}
    std::shared_ptr<const search_detail::ChangeStorage> data_;
};
struct SearchChangeBuild {
    SearchChangeStatus status;
    std::optional<SearchChangeSet> changes;
    SearchChangeStatistics statistics;
};
// Setup only; inputs borrowed coherently through build, result owns its IDs.
// The ORIGINAL input count is bounded before sorting/deduplication. Limits have
// no behavioral defaults. Resource/reclamation: owner-thread, upstream outlives
// every batch copy. Its quota control is separately upstream-owned/reported;
// payload, shared storage/control and construction scratch use maximumBytes.
// Common bounded upstream can cap all live batches; graph/agent storage is not
// included. No failed build publishes partial data or refunds work.
class SearchChangeSetBuilder {
public:
    SearchChangeSetBuilder& states(std::span<const SearchState> input) noexcept {
        states_ = input;
        return *this;
    }
    SearchChangeBuild build(SourceRevision from,
                            SourceRevision to,
                            SearchChangeLimits,
                            WorkBudget&,
                            std::pmr::memory_resource&) const;

private:
    std::span<const SearchState> states_;
};
} // namespace rgn
