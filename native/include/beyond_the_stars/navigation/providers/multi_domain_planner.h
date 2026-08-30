#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace beyond_the_stars {

using NavProviderId = std::uint64_t;
using NavTransitionId = std::uint64_t;

enum class NavigationTransitionMotion {
    unconstrained,
    ballistic,
    guided,
};

struct NavigationTransitionConstraint {
    NavigationTransitionMotion motion{NavigationTransitionMotion::unconstrained};
    Vec3 entryDirection{};
    Vec3 exitDirection{};
    float directionToleranceRadians{3.14159265358979323846F};
    float minimumSpeed{};
    float maximumSpeed{};
    float duration{};
    Vec3 gravity{};
    std::vector<Vec3> guidePoints;

    [[nodiscard]] bool valid() const noexcept;
};

struct NavDomainTransition {
    NavTransitionId id{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    Vec3 entry{};
    Vec3 exit{};
    NavAction action{};
    float traversalCost{};
    bool bidirectional{};
    bool enabled{true};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint{};

    [[nodiscard]] bool valid() const noexcept;
};

struct DomainSegment {
    NavProviderId provider{};
    NavDomain domain{};
    std::size_t firstPathPoint{};
    std::size_t lastPathPoint{};
};

struct TransitionTraversal {
    NavTransitionId transition{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    NavAction action{};
    std::size_t pathPointIndex{};
    float traversalCost{};
    std::uint64_t userData{};
    NavigationTransitionConstraint constraint{};
};

struct MultiDomainSettings {
    std::size_t maximumHighLevelExpansions{1'024};
    std::size_t maximumTransitions{4'096};
    NavigationDomainSet allowedDomains{NavigationDomainSet::all()};
    NavigationActionSet actions{NavigationActionSet::all()};

    [[nodiscard]] bool valid() const noexcept {
        return maximumHighLevelExpansions > 0 && maximumTransitions > 0 && !allowedDomains.empty();
    }
};

struct MultiDomainPathResult {
    PathResult query{};
    std::vector<DomainSegment> segments;
    std::vector<TransitionTraversal> transitions;
    std::size_t highLevelExpansions{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return static_cast<bool>(query);
    }
};

class MultiDomainPlanner final {
public:
    MultiDomainPlanner();
    ~MultiDomainPlanner();
    MultiDomainPlanner(const MultiDomainPlanner&) = delete;
    MultiDomainPlanner& operator=(const MultiDomainPlanner&) = delete;
    MultiDomainPlanner(MultiDomainPlanner&&) noexcept;
    MultiDomainPlanner& operator=(MultiDomainPlanner&&) noexcept;

    [[nodiscard]] std::optional<NavProviderId>
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    bool unregisterProvider(NavProviderId id);
    [[nodiscard]] std::shared_ptr<const INavigationProvider> provider(NavProviderId id) const;
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;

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
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
