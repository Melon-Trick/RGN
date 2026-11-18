// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/work_budget.h>
#include <rgn/support/work_context.h>
#include <rgn/support/source_revision.h>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <optional>
#include <span>

namespace rgn {
struct SearchState {
    std::uint64_t value{};
    friend bool operator==(SearchState, SearchState) = default;
};
struct SearchAction {
    std::uint64_t value{};
    friend bool operator==(SearchAction, SearchAction) = default;
};
// Explicit callback refusals preserve nested feature quotas/validity. These are
// terminal for this query; in particular incomplete enumeration is not noPath.
enum class SearchSourceStatus {
    ready,
    missingData,
    unsupported,
    invalid,
    workLimit,
    memoryLimit,
    stateLimit,
    stale,
    allocationFailure,
    callbackFailure,
    numericRange
};
struct SearchEvaluation {
    SearchSourceStatus status;
    bool goal;
    double heuristic;
};
// priority orders equal-f frontier entries (larger first), not a path-wide
// objective. Equal-cost arrivals at the same state retain the first parent;
// mandatory preferences belong in state/cost semantics, not this queue hint.
struct SearchTransition {
    SearchState target;
    SearchAction action;
    double cost;
    int priority;
};
class SearchTransitionSink {
public:
    virtual ~SearchTransitionSink() = default;
    // False means stop immediately. Accepted emissions consume work credits.
    virtual bool offer(const SearchTransition&) = 0;
};
// Borrowed, owner-thread, non-reentrant. revision() is constant-time metadata.
// evaluate/expand are never nested. Callbacks cooperate with work limits, do not
// mutate the problem, and do not retain context/sink. ready from expand promises
// COMPLETE enumeration for the declared discrete model, not a truncated list.
// Costs/heuristics are finite and nonnegative, goal h=0. The source guarantees
// state identity (position alone may be insufficient).
// Admissibility is required by A* and other heuristic-guided strategies.
// Objective is the EXACT sum of supplied binary64 arc values. Finite sums above
// max binary64 refuse numericRange. Keys use the same exact arithmetic, not a
// direction-dependent rounded prefix/suffix sum or a quantized replacement.
// Reports/path prefixes round once, nearest/even; equal displayed doubles need
// not mean equal internal costs. These summaries never become search keys.
// Dijkstra orders by accumulated cost only and still validates numeric heuristic
// metadata. Goal h=0 stays common. Default searches propagate callback refusals.
// Its source revision includes geometry, goal, profile, models and cost semantics.
class SearchSpace {
public:
    virtual ~SearchSpace() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual SearchEvaluation evaluate(SearchState, WorkContext&) = 0;
    virtual SearchSourceStatus expand(SearchState, SearchTransitionSink&, WorkContext&) = 0;
    // Constant, non-throwing problem metadata, called only when the known graph
    // is exhausted. ready authorizes noPath IN THE DECLARED DISCRETE MODEL;
    // missingData/other refusal prevents that conclusion for a partial source.
    // A known solution does not require global completeness. Covered by the
    // source revision, with no per-query progression stored in a shared world.
    virtual SearchSourceStatus exhaustionStatus() const noexcept {
        return SearchSourceStatus::ready;
    }
    // Opt in to static traversal of complete expansions in a partly known
    // graph. A missingData expansion contributes no arcs, even if it offered
    // some before refusing. A new successor with unavailable state is omitted.
    // The origin and all other refusals retain their ordinary meaning.
    virtual bool skipIncompleteExpansions() const noexcept {
        return false;
    }
};
struct SearchLimits {
    // All capacities are explicit; zero disables the corresponding resource.
    constexpr SearchLimits(std::size_t states,
                           std::size_t queuedEntries,
                           std::size_t bytes) noexcept
        : maximumStates(states), maximumQueuedEntries(queuedEntries), maximumBytes(bytes) {}
    std::size_t maximumStates, maximumQueuedEntries, maximumBytes;
};
enum class SearchStatus {
    inProgress,
    found,
    noPath,
    workLimit,
    memoryLimit,
    stateLimit,
    frontierLimit,
    missingData,
    stale,
    unsupported,
    invalidSource,
    cancelled,
    allocationFailure,
    callbackFailure,
    numericRange
};
struct SearchStatistics {
    std::uint64_t work{}, sourceCalls{}, expansions{}, generated{}, staleEntries{};
    std::size_t states{}, queued{}, residentBytes{}, peakBytes{}, controlBytes{};
};
struct SearchReport {
    SourceRevision revision;
    SearchStatus status{SearchStatus::inProgress};
    std::size_t pathSize{};
    double cost{}; // correctly rounded exact objective, not a reusable label
    SearchStatistics statistics;
    // True when an expansion or a new successor was unavailable in the
    // explored graph. A found route then uses the available subset.
    bool incompleteCoverage{};
};
// action enters this state; absent at root. cost rounds the exact prefix ONCE;
// summing these displayed values is not the objective or an exact tie test.
struct SearchPathStep {
    SearchState state;
    std::optional<SearchAction> action;
    double cost;
};
enum class SearchCopyStatus {
    copied,
    notReady,
    bufferTooSmall,
    workLimit,
    stale
};
struct SearchPrefixScore {
    SearchSourceStatus status;
    std::optional<double> remaining; // Finite and nonnegative. Empty rejects this endpoint.
};
struct SearchPrefixAdmission {
    SearchSourceStatus status;
    bool accepted;
};
// Read-only endpoint policy. A smaller remaining score is preferred, then
// exact path cost and state ID. admit() runs only for a state which could win.
// Callbacks cooperate with the given work/scratch and cannot reenter the query.
class SearchPrefixSelector {
public:
    virtual ~SearchPrefixSelector() = default;
    virtual SearchPrefixScore score(SearchState, WorkContext&) = 0;
    virtual SearchPrefixAdmission admit(SearchState, WorkContext&) = 0;
};
struct SearchPrefixPath {
    SearchSourceStatus status{SearchSourceStatus::unsupported};
    std::optional<SearchState> terminal;
    std::size_t pathSize{};
    double cost{};
};
// Source, work budget and upstream resource outlive the query. No concurrent
// calls. maxExpansions slices static search, not incremental world repair and
// not a wall-time bound on a callback. Credits persist across calls and output.
class SearchQuery {
public:
    SearchQuery() = default;
    SearchQuery(const SearchQuery&) = delete;
    SearchQuery& operator=(const SearchQuery&) = delete;
    virtual ~SearchQuery() = default;
    virtual SearchReport advance(std::uint64_t maxExpansions) = 0;
    virtual SearchReport report() const noexcept = 0;
    virtual void cancel() noexcept = 0;
    // Complete output or no writes. Copies to caller storage survive query
    // destruction; semantic ID lifetime still belongs to the source revision.
    // Charges one credit per output step before writing. No implicit new grant.
    virtual SearchCopyStatus copyPath(std::span<SearchPathStep>) noexcept = 0;
    // Optional backend capability. On exhausted known topology, select from
    // reached states using their existing parents. Result and grant are separate
    // from exact goal status. Earlier interruptions do not establish exhaustion.
    virtual SearchPrefixPath selectPrefix(SearchPrefixSelector&) {
        return {};
    }
    // Copies the last successful selection, under the same work/revision rules.
    virtual SearchCopyStatus copyPrefix(std::span<SearchPathStep>) noexcept {
        return SearchCopyStatus::notReady;
    }
};
} // namespace rgn
