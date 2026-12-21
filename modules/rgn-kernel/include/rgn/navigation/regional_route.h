// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/navigation.h>
#include <rgn/planning/regional_route.h>

namespace rgn {
struct RegionalRouteEdge {
    SearchState from, target;
    SearchAction action;
};

struct RegionalRefinementLimits {
    std::size_t maximumLookupBytes, maximumLoadBytes;
};

struct RegionalStopOrigin {
    const MovementExecution& previous;
    MovementObservation observation;
    std::optional<NavigationStopConnector> connector;
};

// Borrow the interrupted execution only for refinement creation. The caller
// supplies the anchor and the original abstract destination in the current
// topology, plus an authorized movement if the stop is off the anchor. An
// explicit connector at an identical anchor is a validated stationary phase.
// After a world edit, use a fresh observation of the same free body and
// exact stopped state, and an explicit connector validated in the new world.
struct RegionalStoppedDeparture {
    const MovementExecution& previous;
    MovementObservation observation;
    SearchState anchor, destination;
    std::optional<NavigationStopConnector> connector;
};

// Query-local view. The topology, world, grant and caller-owned exclusion
// storage outlive this view and its refinements. Do not touch the storage
// while borrowed. Use a fresh query identity; exclusion increments its
// revision and stales existing searches and untransferred refinements. A
// change to the base topology or world stales the view. An explicit refresh
// can adopt a newer version of the same topology under the same world.
// Owner-thread, non-reentrant; uses the same cumulative work grant.
class RegionalRouteRepair final : public RegionalRouteTopology {
public:
    RegionalRouteRepair(RegionalRouteTopology&,
                        MovementWorld&,
                        MovementBody,
                        const NavigationConfiguration&,
                        SourceRevision queryRevision,
                        std::span<RegionalRouteEdge> exclusionStorage,
                        WorkBudget&) noexcept;
    RegionalRouteRepair(const RegionalRouteRepair&) = delete;
    RegionalRouteRepair& operator=(const RegionalRouteRepair&) = delete;

    SourceRevision revision() const noexcept override;
    SearchSourceStatus exhaustionStatus() const noexcept override;
    SearchEvaluation evaluate(SearchState, WorkContext&) override;
    SearchSourceStatus expand(SearchState, SearchTransitionSink&, WorkContext&) override;
    RegionalRouteAnchor anchor(SearchState, WorkContext&) override;
    RegionalRouteLink link(SearchState, SearchState, SearchAction, WorkContext&) override;

    // Only a complete noPath from this view's own refinement qualifies.
    // No automatic retry. A failed exclusion leaves the view unchanged.
    [[nodiscard]] SearchSourceStatus exclude(const RegionalRouteRefinement&) noexcept;

    // Adopt a newer, already published topology revision. Existing searches
    // and refinements become stale and old exclusions are discarded. No
    // query, provider load or retry is started. The caller can then search
    // from the confirmed stop and refine with RegionalStoppedDeparture.
    [[nodiscard]] SearchSourceStatus refreshTopology(SourceRevision published) noexcept;

private:
    friend class NavigationBuilder;
    SearchSourceStatus status(const WorkContext&) const noexcept;
    std::span<const RegionalRouteEdge> exclusions() const noexcept;

    RegionalRouteTopology& topology_;
    MovementWorld& world_;
    MovementBody body_;
    SourceRevision topologyRevision_, worldRevision_, revision_;
    NavigationConfiguration configuration_;
    std::span<RegionalRouteEdge> storage_;
    WorkBudget& work_;
    std::size_t count_{};
};

// One existing physical plan plus the evidence identifying its abstract edge.
// The owning view must stay alive. Transfer still uses NavigationPlan's
// admission and MovementExecution's exact observed frontier/permit checks.
class RegionalRouteRefinement {
public:
    RegionalRouteRefinement(RegionalRouteRefinement&&) noexcept = default;
    RegionalRouteRefinement& operator=(RegionalRouteRefinement&&) = delete;

    NavigationReport report() const noexcept;
    NavigationReport advance(std::uint64_t maximumExpansions);
    [[nodiscard]] NavigationFrameReport advanceFrame(NavigationFrameLimits);
    // Work charged while resolving the selected step, included in the shared grant.
    std::uint64_t lookupWork() const noexcept {
        return lookupWork_;
    }
    // Retained window payload while the refinement owns its plan.
    std::size_t regionalResidentBytes() const noexcept;
    // A failed acquisition under the still-current selection. This identifies
    // the requested detail, independent of any movement permission or coverage.
    [[nodiscard]] std::optional<SourceRevision> missingRegion() const noexcept;
    [[nodiscard]] std::unique_ptr<NavigationPlan> takePlan() noexcept;

private:
    friend class NavigationBuilder;
    friend class RegionalRouteRepair;
    RegionalRouteRefinement(RegionalRouteRepair&,
                            SourceRevision,
                            std::optional<RegionalRouteEdge>,
                            NavigationBuild,
                            std::uint64_t lookupWork,
                            std::optional<SourceRevision> missingRegion = {}) noexcept;

    void retireStale() noexcept;
    RegionalRouteRepair& repair_;
    SourceRevision revision_;
    std::optional<RegionalRouteEdge> edge_;
    NavigationBuild build_;
    std::uint64_t lookupWork_;
    std::optional<SourceRevision> missingRegion_;
};
} // namespace rgn
