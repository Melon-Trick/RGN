#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/topology/navigation_transition_portal.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h> // IWYU pragma: export

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

struct NavigationTransitionGenerationReport;
struct NavigationTransitionGenerationSettings;

/// Directed connection between two independently queryable providers.
struct NavDomainTransition {
    NavTransitionId id{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    Vec3 entry{};
    Vec3 exit{};
    NavAction action;
    float traversalCost{};
    bool bidirectional{};
    bool enabled{true};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint{};

    /// Optional continuous Ground aperture. Absent for point links and physical actions.
    /// Derived by native streaming; entry/exit remain its feasible graph-search representatives.
    std::optional<NavigationTransitionPortal> portal;

    [[nodiscard]] bool valid() const noexcept;
};

/// Budgets and capability constraints for high-level provider search.
struct MultiDomainSettings {
    std::size_t maximumHighLevelExpansions{1'024};
    std::size_t maximumTransitions{4'096};
    NavigationDomainSet allowedDomains{NavigationDomainSet::all()};
    NavigationActionSet actions{NavigationActionSet::all()};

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
///
/// @par Publication and budgets
/// GraphTransaction batches mutations into one reader snapshot. MultiDomainSettings bounds the
/// coarse search and transition graph; exhaustion returns an observable partial/failure result and
/// cannot expose half of a provider replacement.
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
    explicit MultiDomainPlanner(const NavigationTransitionGenerationSettings& automaticTransitions);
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
    void clear();

    [[nodiscard]] MultiDomainPathResult findPath(Vec3 start,
                                                 Vec3 goal,
                                                 const QueryOptions& queryOptions = {},
                                                 const MultiDomainSettings& settings = {}) const;

private:
    void beginTransaction();
    void commitTransaction();
    void rollbackTransaction() noexcept;
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
