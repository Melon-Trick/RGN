#pragma once

#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_portal.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

struct NavigationTransitionGenerationReport;
struct NavigationTransitionGenerationSettings;

/// Stable identifier of a provider registered with MultiDomainPlanner.
using NavProviderId = std::uint64_t;
/// Stable identifier of an explicit transition between providers.
using NavTransitionId = std::uint64_t;

/// Kinematic model used while traversing a cross-provider transition.
enum class NavigationTransitionMotion {
    /// The host fully owns traversal motion.
    unconstrained,
    /// Motion must satisfy the supplied ballistic constraint.
    ballistic,
    /// Motion follows explicit guide points.
    guided,
};

/// Optional motion envelope attached to a domain transition.
struct NavigationTransitionConstraint {
    NavigationTransitionMotion motion{NavigationTransitionMotion::unconstrained};
    Vec3 entryDirection{};
    Vec3 exitDirection{};
    float directionToleranceRadians{math::pi};
    float minimumSpeed{};
    float maximumSpeed{};
    float duration{};
    Vec3 gravity{};
    std::vector<Vec3> guidePoints;

    [[nodiscard]] bool valid() const noexcept;
};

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

/// Inclusive path-point range owned by one provider and domain.
struct DomainSegment {
    NavProviderId provider{};
    NavDomain domain;
    std::size_t firstPathPoint{};
    std::size_t lastPathPoint{};
};

/// Resolved transition occurrence in a multi-domain result.
struct TransitionTraversal {
    NavTransitionId transition{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    NavAction action;
    std::size_t pathPointIndex{};
    float traversalCost{};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint{};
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

/// Unified route plus its provider segments and transition metadata.
struct MultiDomainPathResult {
    PathResult query{};
    std::vector<DomainSegment> segments;
    std::vector<TransitionTraversal> transitions;
    std::size_t highLevelExpansions{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return static_cast<bool>(query);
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
    /// Scoped writer transaction publishing one immutable graph after all enclosed mutations.
    class GraphTransaction final {
    public:
        GraphTransaction(const GraphTransaction&) = delete;
        GraphTransaction& operator=(const GraphTransaction&) = delete;
        GraphTransaction(GraphTransaction&& other) noexcept;
        GraphTransaction& operator=(GraphTransaction&& other) noexcept;
        ~GraphTransaction();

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

    /// Serializes mutations and publishes their providers and transitions as one reader snapshot.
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
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
