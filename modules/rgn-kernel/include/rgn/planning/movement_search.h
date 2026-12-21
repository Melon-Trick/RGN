// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>
#include <rgn/planning/search_shortcut.h>
#include <rgn/planning/movement_route.h>
#include <rgn/movement/movement.h>
#include <memory>

namespace rgn {
struct MovementNodeResult {
    SearchSourceStatus status;
    std::optional<MovementState> state;
};
struct MovementTransition {
    SearchState from, target;
    SearchAction action;
    std::shared_ptr<const MovementModel> model;
    MovementRequest request;
};
struct MovementLookup {
    SearchSourceStatus status;
    std::optional<MovementTransition> transition;
};
class MovementTransitionSink {
public:
    virtual ~MovementTransitionSink() = default;
    // False latches stop, including a failed downstream search emission.
    virtual bool offer(const MovementTransition&) = 0;
};
// Coherent, borrowed, owner-thread, non-reentrant finite discrete problem.
// States distinguish ALL transition-relevant velocity/support/host state.
// Every proposal uses the canonical from/target states. Models and referenced
// program data are immutable/alive for source use. describe reproduces the same
// proposal under the same revision; action IDs may be sparse. No IO/actuation.
// ready from expand promises COMPLETE enumeration of this declared model, not
// continuous-space completeness. Callbacks cooperate with cumulative credits.
class MovementSource {
public:
    virtual ~MovementSource() = default;
    virtual SourceRevision revision() const noexcept = 0;
    virtual MovementNodeResult state(SearchState, WorkContext&) = 0;
    virtual SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) = 0;
    virtual MovementLookup describe(SearchAction, WorkContext&) = 0;
    // Optional topology capabilities for native revisable views. Existing
    // advanced static sources remain valid; unsupported is never absence or
    // complete enumeration. Canonical source IDs remain fixed under revision.
    virtual SearchPresence presence(SearchState, WorkContext&) {
        return {SearchSourceStatus::unsupported, false};
    }
    // ALL proposals whose TARGET is the requested state, keeping ORIGINAL
    // from/target/action/request. No inverse physics or reverse model synthesis.
    virtual SearchSourceStatus incoming(SearchState, MovementTransitionSink&, WorkContext&) {
        return SearchSourceStatus::unsupported;
    }
    // Same constant/non-throwing completeness metadata as SearchSpace. Covered
    // by revision; no per-query traversal/progress belongs in a shared source.
    // A known route may succeed without calling this terminal-only control.
    virtual SearchSourceStatus exhaustionStatus() const noexcept {
        return SearchSourceStatus::ready;
    }
};
// Optional map of directed, on-demand proposals. Ordinary adjacency remains
// independent. describe() on the paired MovementSource reproduces each offer.
class MovementShortcutSource {
public:
    virtual ~MovementShortcutSource() = default;
    virtual bool supportsShortcuts() const noexcept = 0;
    virtual SearchSourceStatus
    shortcuts(SearchState from, SearchState target, MovementTransitionSink&, WorkContext&) = 0;
};
struct MovementSearchStatistics {
    std::uint64_t proposed{}, accepted{}, refused{};
    MovementRefusal lastRefusal{MovementRefusal::none};
};
class MovementLinkSink {
public:
    virtual ~MovementLinkSink() = default;
    // The proposal and its preparation are borrowed for this callback.
    // Receives ready and physically refused links. False stops inspection.
    virtual bool offer(const MovementTransition&, const MovementPreparation&) = 0;
};
struct MovementLinkVisit {
    SearchSourceStatus status;
    bool stopped{};
};
// One coherent attempt over a source/world view. h=0 is deliberate: no minimum
// cost/distance is assumed for host models, including free/cheap dash actions.
// No edge/candidate cache: search retains only its ordinary state/action IDs;
// chosen proposals can be described and prepared again before command admission.
struct MovementSearchCoverage {
    // Unavailable goals keep their request coordinates in the navigation owner
    // and have no goal predicate in the graph. The composer owns the evidence.
    enum class Goal {
        available,
        blocked,
        uncovered
    };
    Goal goal{Goal::available};
    bool skipIncompleteExpansions{};
};
class MovementSearchObserver {
public:
    virtual ~MovementSearchObserver() = default;
    // Borrowed for this callback. No reentry, effect or influence on admission.
    // Includes repeated offers and shortcuts. An absent score is a physical refusal.
    virtual void
    evaluated(const MovementTransition&, MovementRefusal, std::optional<double> score) noexcept = 0;
    // The chosen graph path before any optional guide transformation.
    virtual void selected(std::span<const SearchPathStep>) noexcept = 0;
};
// Source/world outlive this adapter; it outlives its query. No concurrent/reentrant
// calls, hidden retry or reuse after source/world changes. Checks configure each
// preparation scratch quota; it is nested inside the query callback's resource.
class MovementSearchSpace final : public SearchSpace, public SearchShortcutSource {
public:
    // Composition-owned revision covers source, goal and effective check policy.
    MovementSearchSpace(MovementSource&,
                        MovementWorld&,
                        SearchState goal,
                        MovementChecks,
                        SourceRevision,
                        std::optional<MovementRouteSelection> = {},
                        MovementSearchCoverage = {}) noexcept;
    SourceRevision revision() const noexcept override;
    SearchEvaluation evaluate(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, SearchTransitionSink&, WorkContext&) override;
    // Scope observation to one synchronous slice of this space's query.
    SearchReport advanceObserved(SearchQuery&, std::uint64_t, MovementSearchObserver&);
    bool supportsShortcuts() const noexcept override;
    SearchShortcutLookup shortcut(SearchState from, SearchState target, WorkContext&) override;
    // Same physical validator for both directions; incoming keeps the original
    // request. Source presence/incoming capabilities are optional, not inferred.
    SearchSourceStatus arcs(SearchState, SearchAdjacency, SearchArcSink&, WorkContext&);
    // Enumerate and validate outgoing model/duration offers under this view's
    // revision and the caller's cumulative grant. Earlier callbacks are prefix
    // observations if the visit stops or fails. No links or authority retained.
    [[nodiscard]] MovementLinkVisit
    inspectLinks(SearchState, MovementLinkSink&, WorkContext&) noexcept;
    SearchSourceStatus exhaustionStatus() const noexcept override;
    bool skipIncompleteExpansions() const noexcept override {
        return coverage_.skipIncompleteExpansions;
    }
    // Proposal only: callers must prepare/revalidate before applying commands.
    // Canonical endpoint consistency is checked without nested source callbacks.
    MovementLookup describe(SearchAction, WorkContext&);
    MovementSearchStatistics statistics() const noexcept {
        return statistics_;
    }

private:
    MovementLinkVisit inspect(SearchState, SearchAdjacency, MovementLinkSink&, WorkContext&);
    bool current() const noexcept;
    SearchSourceStatus health(const WorkContext&) const noexcept;
    MovementSource& source_;
    MovementShortcutSource* const shortcuts_;
    MovementWorld& world_;
    SearchState goal_;
    MovementChecks checks_;
    SourceRevision sourceRevision_, worldRevision_, attemptRevision_;
    std::optional<MovementRouteSelection> route_;
    MovementSearchCoverage coverage_;
    MovementSearchStatistics statistics_{};
    MovementSearchObserver* observer_{};
    mutable bool busy_{};
    mutable SearchSourceStatus fault_{SearchSourceStatus::ready};
};
} // namespace rgn
