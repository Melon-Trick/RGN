#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_path_assembler.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_route_search.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_store.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

thread_local const MultiDomainPlanner* activeGraphTransaction;

} // namespace

bool NavigationTransitionConstraint::valid() const noexcept {
    if (!entryDirection.finite() || !exitDirection.finite()
        || !std::isfinite(directionToleranceRadians) || directionToleranceRadians < 0.0F
        || directionToleranceRadians > math::pi || !std::isfinite(minimumSpeed)
        || minimumSpeed < 0.0F || !std::isfinite(maximumSpeed) || maximumSpeed < minimumSpeed
        || !std::isfinite(duration) || duration < 0.0F || !gravity.finite())
        return false;
    if (motion == NavigationTransitionMotion::ballistic)
        return duration > 0.0F && maximumSpeed > 0.0F && entryDirection.lengthSquared() > 0.5F;
    if (motion == NavigationTransitionMotion::guided)
        return maximumSpeed > 0.0F && guidePoints.size() >= 2
               && std::ranges::all_of(guidePoints, [](Vec3 point) { return point.finite(); });
    return true;
}

bool NavDomainTransition::valid() const noexcept {
    return fromProvider != 0 && toProvider != 0 && entry.finite() && exit.finite()
           && std::isfinite(traversalCost) && traversalCost >= 0.0F && constraint.valid();
}

struct MultiDomainPlanner::Implementation {
    multi_domain_detail::MultiDomainStore store;
    mutable std::recursive_mutex mutationMutex;
    std::optional<NavigationTransitionGenerationSettings> automaticTransitions;
    std::unordered_set<NavTransitionId> generatedTransitions;
    NavigationTransitionGenerationReport lastGenerationReport;
    std::size_t transactionDepth{};
    std::vector<NavProviderId> transitionDirtyProviders;
};

MultiDomainPlanner::MultiDomainPlanner()
    : MultiDomainPlanner(NavigationTransitionGenerationSettings{}) {}

MultiDomainPlanner::MultiDomainPlanner(
    const NavigationTransitionGenerationSettings& automaticTransitions)
    : implementation_(std::make_unique<Implementation>()) {
    if (automaticTransitions.valid())
        implementation_->automaticTransitions = automaticTransitions;
}

MultiDomainPlanner::~MultiDomainPlanner() = default;
MultiDomainPlanner::MultiDomainPlanner(MultiDomainPlanner&&) noexcept = default;
MultiDomainPlanner& MultiDomainPlanner::operator=(MultiDomainPlanner&&) noexcept = default;

MultiDomainPlanner::GraphTransaction::GraphTransaction(MultiDomainPlanner* planner)
    : planner_(planner) {
    if (planner_)
        planner_->beginTransaction();
}

MultiDomainPlanner::GraphTransaction::GraphTransaction(GraphTransaction&& other) noexcept
    : planner_(std::exchange(other.planner_, nullptr)) {}

MultiDomainPlanner::GraphTransaction&
MultiDomainPlanner::GraphTransaction::operator=(GraphTransaction&& other) noexcept {
    if (this == &other)
        return *this;
    if (planner_)
        planner_->commitTransaction();
    planner_ = std::exchange(other.planner_, nullptr);
    return *this;
}

MultiDomainPlanner::GraphTransaction::~GraphTransaction() {
    if (planner_)
        planner_->commitTransaction();
}

MultiDomainPlanner::GraphTransaction MultiDomainPlanner::beginGraphTransaction() {
    return GraphTransaction(implementation_ ? this : nullptr);
}

void MultiDomainPlanner::beginTransaction() {
    implementation_->mutationMutex.lock();
    if (implementation_->transactionDepth++ == 0) {
        implementation_->store.beginTransaction();
        activeGraphTransaction = this;
    }
}

void MultiDomainPlanner::commitTransaction() {
    if (--implementation_->transactionDepth == 0) {
        if (!implementation_->transitionDirtyProviders.empty()
            && implementation_->automaticTransitions) {
            NavigationTransitionGenerationReport combined;
            for (const NavProviderId provider : implementation_->transitionDirtyProviders) {
                NavigationTransitionGenerationReport report =
                    NavigationTransitionGenerator::generateForProvider(
                        *this, provider, *implementation_->automaticTransitions);
                combined.consideredProviderPairs += report.consideredProviderPairs;
                combined.rejectedByDistance += report.rejectedByDistance;
                combined.rejectedByValidation += report.rejectedByValidation;
                combined.rejectedByDomain += report.rejectedByDomain;
                combined.duplicateTransitions += report.duplicateTransitions;
                combined.pairBudgetExhausted =
                    combined.pairBudgetExhausted || report.pairBudgetExhausted;
                combined.transitionBudgetExhausted =
                    combined.transitionBudgetExhausted || report.transitionBudgetExhausted;
                combined.generatedTransitions.insert(combined.generatedTransitions.end(),
                                                     report.generatedTransitions.begin(),
                                                     report.generatedTransitions.end());
            }
            implementation_->lastGenerationReport = std::move(combined);
            for (const NavTransitionId id :
                 implementation_->lastGenerationReport.generatedTransitions)
                implementation_->generatedTransitions.insert(id);
        }
        implementation_->transitionDirtyProviders.clear();
        activeGraphTransaction = nullptr;
        implementation_->store.commitTransaction();
    }
    implementation_->mutationMutex.unlock();
}

std::optional<NavProviderId>
MultiDomainPlanner::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    if (!implementation_)
        return std::nullopt;
    std::lock_guard lock(implementation_->mutationMutex);
    const auto id = implementation_->store.registerProvider(std::move(provider));
    if (id && implementation_->automaticTransitions && implementation_->transactionDepth != 0) {
        if (std::ranges::find(implementation_->transitionDirtyProviders, *id)
            == implementation_->transitionDirtyProviders.end())
            implementation_->transitionDirtyProviders.push_back(*id);
    } else if (id && implementation_->automaticTransitions) {
        implementation_->lastGenerationReport = NavigationTransitionGenerator::generateForProvider(
            *this, *id, *implementation_->automaticTransitions);
        for (const NavTransitionId transitionId :
             implementation_->lastGenerationReport.generatedTransitions)
            implementation_->generatedTransitions.insert(transitionId);
    }
    return id;
}

bool MultiDomainPlanner::replaceProvider(NavProviderId id,
                                         std::shared_ptr<const INavigationProvider> provider) {
    if (!implementation_ || !provider)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    const auto transitions = implementation_->transactionDepth != 0
                                 ? implementation_->store.currentTransitions()
                                 : implementation_->store.transitions();
    for (const NavDomainTransition& transition : transitions) {
        if ((transition.fromProvider == id || transition.toProvider == id)
            && implementation_->generatedTransitions.contains(transition.id)) {
            static_cast<void>(implementation_->store.removeTransition(transition.id));
            implementation_->generatedTransitions.erase(transition.id);
        }
    }
    if (!implementation_->store.replaceProvider(id, std::move(provider)))
        return false;
    if (implementation_->automaticTransitions && implementation_->transactionDepth != 0) {
        if (std::ranges::find(implementation_->transitionDirtyProviders, id)
            == implementation_->transitionDirtyProviders.end())
            implementation_->transitionDirtyProviders.push_back(id);
    } else if (implementation_->automaticTransitions) {
        implementation_->lastGenerationReport = NavigationTransitionGenerator::generateForProvider(
            *this, id, *implementation_->automaticTransitions);
        for (const NavTransitionId transitionId :
             implementation_->lastGenerationReport.generatedTransitions)
            implementation_->generatedTransitions.insert(transitionId);
    }
    return true;
}

bool MultiDomainPlanner::unregisterProvider(NavProviderId id) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    if (!implementation_->store.unregisterProvider(id))
        return false;
    const auto remaining = implementation_->transactionDepth != 0
                               ? implementation_->store.currentTransitions()
                               : implementation_->store.transitions();
    std::erase_if(implementation_->generatedTransitions, [&](NavTransitionId transitionId) {
        return std::ranges::none_of(remaining, [=](const NavDomainTransition& transition) {
            return transition.id == transitionId;
        });
    });
    return true;
}

std::shared_ptr<const INavigationProvider> MultiDomainPlanner::provider(NavProviderId id) const {
    if (!implementation_)
        return nullptr;
    return activeGraphTransaction == this ? implementation_->store.currentProvider(id)
                                          : implementation_->store.provider(id);
}

std::vector<NavProviderId> MultiDomainPlanner::providerIds() const {
    if (!implementation_)
        return {};
    return activeGraphTransaction == this ? implementation_->store.currentProviderIds()
                                          : implementation_->store.providerIds();
}

bool MultiDomainPlanner::enableAutomaticTransitions(
    const NavigationTransitionGenerationSettings& settings) {
    if (!implementation_ || !settings.valid())
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    for (const NavTransitionId id : implementation_->generatedTransitions)
        static_cast<void>(implementation_->store.removeTransition(id));
    implementation_->generatedTransitions.clear();
    implementation_->automaticTransitions = settings;
    static_cast<void>(refreshAutomaticTransitions());
    return true;
}

void MultiDomainPlanner::disableAutomaticTransitions() {
    if (!implementation_)
        return;
    std::lock_guard lock(implementation_->mutationMutex);
    for (const NavTransitionId id : implementation_->generatedTransitions)
        static_cast<void>(implementation_->store.removeTransition(id));
    implementation_->generatedTransitions.clear();
    implementation_->automaticTransitions.reset();
    implementation_->lastGenerationReport = {};
}

bool MultiDomainPlanner::automaticTransitionsEnabled() const {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    return implementation_->automaticTransitions.has_value();
}

NavigationTransitionGenerationReport
MultiDomainPlanner::refreshAutomaticTransitions(const QueryOptions& validationOptions) {
    if (!implementation_)
        return {};
    std::lock_guard lock(implementation_->mutationMutex);
    if (!implementation_->automaticTransitions) {
        implementation_->lastGenerationReport = {};
        return {};
    }
    implementation_->lastGenerationReport = NavigationTransitionGenerator::generate(
        *this, *implementation_->automaticTransitions, validationOptions);
    for (const NavTransitionId id : implementation_->lastGenerationReport.generatedTransitions)
        implementation_->generatedTransitions.insert(id);
    return implementation_->lastGenerationReport;
}

NavigationTransitionGenerationReport MultiDomainPlanner::lastAutomaticTransitionReport() const {
    if (!implementation_)
        return {};
    std::lock_guard lock(implementation_->mutationMutex);
    return implementation_->lastGenerationReport;
}

std::optional<NavTransitionId> MultiDomainPlanner::addTransition(NavDomainTransition transition) {
    if (!implementation_)
        return std::nullopt;
    std::lock_guard lock(implementation_->mutationMutex);
    return implementation_->store.addTransition(std::move(transition));
}

bool MultiDomainPlanner::updateTransition(NavDomainTransition transition) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    const NavTransitionId id = transition.id;
    if (!implementation_->store.updateTransition(std::move(transition)))
        return false;
    implementation_->generatedTransitions.erase(id);
    return true;
}

bool MultiDomainPlanner::removeTransition(NavTransitionId id) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    if (!implementation_->store.removeTransition(id))
        return false;
    implementation_->generatedTransitions.erase(id);
    return true;
}

std::vector<NavDomainTransition> MultiDomainPlanner::transitions() const {
    if (!implementation_)
        return {};
    return activeGraphTransaction == this ? implementation_->store.currentTransitions()
                                          : implementation_->store.transitions();
}

void MultiDomainPlanner::clear() {
    if (!implementation_)
        return;
    std::lock_guard lock(implementation_->mutationMutex);
    implementation_->store.clear();
    implementation_->generatedTransitions.clear();
    implementation_->lastGenerationReport = {};
}

MultiDomainPathResult MultiDomainPlanner::findPath(Vec3 start,
                                                   Vec3 goal,
                                                   const QueryOptions& queryOptions,
                                                   const MultiDomainSettings& settings) const {
    if (!implementation_) {
        MultiDomainPathResult result;
        result.query = {
            PathStatus::invalidRequest, {}, "multi-domain planner has no implementation"};
        return result;
    }
    const auto graph = implementation_->store.snapshot();
    return multi_domain_detail::MultiDomainPathAssembler::assemble(
        *graph,
        multi_domain_detail::MultiDomainRouteSearch::find(
            *graph, start, goal, queryOptions, settings));
}

} // namespace beyond_the_stars
