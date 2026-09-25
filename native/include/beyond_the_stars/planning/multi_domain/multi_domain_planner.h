#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>      // IWYU pragma: export
#include <beyond_the_stars/planning/core/navigation_domain_transition.h> // IWYU pragma: export

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct NavigationTransitionGenerationReport;
struct NavigationTransitionGenerationSettings;
class RetainedMemoryBudget;
class NavigationDomainRoutes;

/// Budgets and capability constraints for high-level provider search.
struct MultiDomainSettings {
    /// Shared by all search fronts and any initial feasible-route probe. A complete incumbent
    /// may be returned at the limit; its cost is not then certified globally minimal.
    std::size_t maximumHighLevelExpansions{1'024};
    std::size_t maximumTransitions{4'096};
    NavigationDomainSet allowedDomains{NavigationDomainSet::all()};
    NavigationActionSet actions{NavigationActionSet::all()};
    /// For overlapping providers of one space, compare point-to-itself estimates before search
    /// and reject projections farther than another provider's uncertainty interval. This prevents
    /// route cost from choosing a demonstrably farther surface. Default keeps independent domains.
    bool nearestEndpointProjection{};

    /// Optional retained LPA*/D* Lite/flow routing. Complete routes only; partial queries refuse.
    std::shared_ptr<NavigationDomainRoutes> retained;
    MultiDomainSettings& incremental(std::shared_ptr<NavigationDomainRoutes> value) {
        retained = std::move(value);
        return *this;
    }

    [[nodiscard]] bool valid() const noexcept {
        return maximumHighLevelExpansions > 0 && maximumTransitions > 0 && !allowedDomains.empty();
    }
};

/// Plans through a graph of heterogeneous navigation providers.
///
/// The planner owns registrations and transition metadata, while providers retain their own
/// immutable/query-safe data. Mutations are serialized internally; const queries may run together.
///
/// @par Strategy and invariants
/// A high-level search chooses provider segments and explicit transitions, then delegates each
/// segment to its owning provider. Composition preserves segment order, transition actions and
/// provider-local corridors. A geometric proximity never changes locomotion domain implicitly.
/// Complete queries with a generic traversal-cost policy use directed bidirectional Dijkstra;
/// large graphs first seek a feasible route within a bounded part of the same expansion quota.
/// Geometric guidance is used only for that initial route, never as a claimed cost lower bound.
/// Partial queries retain their forward frontier search. Provider-local algorithms are unchanged.
///
/// @par Publication and budgets
/// GraphTransaction batches mutations into one reader snapshot. MultiDomainSettings bounds the
/// coarse search and transition graph; exhaustion returns an observable partial/failure result and
/// cannot expose half of a provider replacement.
/// Standalone mutations use the same transaction and publish once after automatic reconciliation.
/// An exception restores registrations, generated-link ownership and policy before returning to
/// the caller. Inside an explicit batch, the batch owner must abandon its scope after an exception.
/// Checkpoints retain O(providers + transitions) metadata, sharing provider and rail payloads.
class MultiDomainPlanner final {
public:
    /// Thread-bound writer scope. commit() publishes; destruction without commit rolls back.
    /// Nested scopes join the outer transaction, and abandoning one makes the whole update abort.
    /// Scopes must close in reverse nesting order; no scope may outlive or move its planner.
    class GraphTransaction final {
    public:
        GraphTransaction(const GraphTransaction&) = delete;
        GraphTransaction& operator=(const GraphTransaction&) = delete;
        GraphTransaction(GraphTransaction&& other) noexcept;
        GraphTransaction& operator=(GraphTransaction&& other) noexcept;
        ~GraphTransaction();
        /// Publishes once at the outermost scope. Preparation failures throw and leave the
        /// scope armed for allocation-free rollback. Provider IDs from an aborted scope retire.
        void commit();

    private:
        friend class MultiDomainPlanner;
        explicit GraphTransaction(MultiDomainPlanner* planner);
        MultiDomainPlanner* planner_{};
    };

    /// Constructs an empty provider graph with seamless same-domain auto-connections enabled.
    MultiDomainPlanner();
    /// Constructs an empty provider graph using the supplied automatic connection policy.
    /// Optional shared ledger admits query metadata before allocation and may reclaim optional
    /// caches. Propagates admission to participating Surface/SVO search containers; does not yet
    /// admit all provider-internal work or nested Path buffers. Registry, snapshot indexes,
    /// orientations, adjacency arrays, generated-ID sets and checkpoint containers are admitted
    /// at their actual allocation sizes, including overlapping old/new capacities. Registered
    /// transition payloads (including rail capacity) are admitted once and shared by snapshots and
    /// transaction checkpoints; the last reader releases their charge. Admission refuses before
    /// publishing a new link and never reclaims while holding the registration lock. Owner objects,
    /// shared-pointer control blocks, generation-report buffers, writer export temporaries, caller
    /// inputs and returned copies remain separate. Empty-container storage is platform-dependent
    /// and admitted too; a ceiling too low for it can throw std::bad_alloc during construction.
    explicit MultiDomainPlanner(const NavigationTransitionGenerationSettings& automaticTransitions,
                                std::shared_ptr<RetainedMemoryBudget> queryMemoryBudget = {});
    ~MultiDomainPlanner();
    MultiDomainPlanner(const MultiDomainPlanner&) = delete;
    MultiDomainPlanner& operator=(const MultiDomainPlanner&) = delete;
    MultiDomainPlanner(MultiDomainPlanner&&) noexcept;
    MultiDomainPlanner& operator=(MultiDomainPlanner&&) noexcept;

    /// Serializes writers; readers retain the previous immutable graph until explicit commit.
    /// An outer scope retains O(providers + transitions) rollback metadata, not mesh copies.
    [[nodiscard]] GraphTransaction beginGraphTransaction();

    [[nodiscard]] std::optional<NavProviderId>
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    /// Atomically publishes a rebuilt provider under the same graph identity.
    bool replaceProvider(NavProviderId id, std::shared_ptr<const INavigationProvider> provider);
    bool unregisterProvider(NavProviderId id);
    [[nodiscard]] std::shared_ptr<const INavigationProvider> provider(NavProviderId id) const;
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;

    /// Replaces the automatic connection policy and reconciles framework-owned transitions.
    bool enableAutomaticTransitions(const NavigationTransitionGenerationSettings& settings);
    /// Removes framework-owned transitions. Explicit application transitions are preserved.
    void disableAutomaticTransitions();
    [[nodiscard]] bool automaticTransitionsEnabled() const;
    /// Discovers connections missing from the current provider graph.
    [[nodiscard]] NavigationTransitionGenerationReport
    refreshAutomaticTransitions(const QueryOptions& validationOptions = {});
    [[nodiscard]] NavigationTransitionGenerationReport lastAutomaticTransitionReport() const;

    [[nodiscard]] std::optional<NavTransitionId> addTransition(NavDomainTransition transition);
    bool updateTransition(NavDomainTransition transition);
    bool removeTransition(NavTransitionId id);
    [[nodiscard]] std::vector<NavDomainTransition> transitions() const;
    /// Checks this planner's published registration, not pending transaction edits. Authored
    /// traversals without query provenance and provider-local links are not registered links.
    /// O(log T), no allocation. This observation does not lock out later world mutations.
    [[nodiscard]] bool transitionCurrent(const TransitionTraversal& traversal) const;
    void clear();

    [[nodiscard]] MultiDomainPathResult findPath(Vec3 start,
                                                 Vec3 goal,
                                                 const QueryOptions& queryOptions = {},
                                                 const MultiDomainSettings& settings = {}) const;

private:
    /// Under the writer lock, join an explicit batch or own one atomic standalone mutation.
    [[nodiscard]] GraphTransaction beginMutation();
    void beginTransaction();
    void commitTransaction();
    void rollbackTransaction() noexcept;
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
