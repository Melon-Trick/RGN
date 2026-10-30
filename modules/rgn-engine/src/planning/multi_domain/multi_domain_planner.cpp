#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/multi_domain/multi_domain_path_assembler.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/planning/multi_domain/multi_domain_portal_refinement.h>
#include <rgn/planning/multi_domain/multi_domain_route_search.h>
#include <rgn/planning/multi_domain/multi_domain_store.h>
#include <rgn/planning/multi_domain/navigation_transition_generator.h>
#include <rgn/planning/multi_domain/retained_route_search.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rgn {
namespace {

// The recursive writer lock lends one marker per active planner to this thread.
// TLS owns only the head pointer; the planner owns every node and unlinks it before
// unlocking, including failed checkpoint preparation. No C++ TLS destructor may
// access a heap-owning object after MinGW has reclaimed its emulated TLS storage
// on a foreign host thread's exit (see graph-thread-lifetime-20261028 evidence).
// For k active planners, membership/removal remain O(k); insertion is O(1).
// Compared with the former vector, no container allocation/capacity is retained. Each
// planner instead retains one two-pointer marker, O(1), within its existing owner.
// These costs exclude runtime TLS backing, checkpoint/store allocation, callbacks and locks.
struct GraphTransactionMarker {
    const MultiDomainPlanner* planner{};
    GraphTransactionMarker* next{};
};
thread_local GraphTransactionMarker* activeGraphTransactions{};

void enterTransaction(GraphTransactionMarker& marker, const MultiDomainPlanner* planner) noexcept {
    marker = {planner, activeGraphTransactions};
    activeGraphTransactions = &marker;
}

void leaveTransaction(GraphTransactionMarker& marker) noexcept {
    auto** link = &activeGraphTransactions;
    while (*link && *link != &marker)
        link = &(*link)->next;
    if (*link)
        *link = marker.next;
    marker = {};
}

bool hasActiveTransaction(const MultiDomainPlanner* planner) {
    for (const auto* marker = activeGraphTransactions; marker; marker = marker->next)
        if (marker->planner == planner)
            return true;
    return false;
}

} // namespace

struct MultiDomainPlanner::Implementation {
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : memory(budget), store(budget), queryMemoryBudget(std::move(budget)),
          generatedTransitions(memory.get()), transitionDirtyProviders(memory.get()) {}
    foundation_detail::OwnedBudgetMemoryResource memory;
    multi_domain_detail::MultiDomainStore store;
    std::shared_ptr<RetainedMemoryBudget> queryMemoryBudget;
    mutable std::recursive_mutex mutationMutex;
    std::optional<NavigationTransitionGenerationSettings> automaticTransitions;
    foundation_detail::BudgetSet<NavTransitionId> generatedTransitions;
    NavigationTransitionGenerationReport lastGenerationReport;
    std::size_t transactionDepth{};
    foundation_detail::BudgetVector<NavProviderId> transitionDirtyProviders;
    GraphTransactionMarker transactionMarker;
    struct Checkpoint {
        std::optional<NavigationTransitionGenerationSettings> automaticTransitions;
        foundation_detail::BudgetSet<NavTransitionId> generatedTransitions;
        NavigationTransitionGenerationReport lastGenerationReport;
    };
    std::optional<Checkpoint> checkpoint;
    bool rollbackOnly{};
};

MultiDomainPlanner::MultiDomainPlanner()
    : MultiDomainPlanner(NavigationTransitionGenerationSettings{}) {}

MultiDomainPlanner::MultiDomainPlanner(
    const NavigationTransitionGenerationSettings& automaticTransitions,
    std::shared_ptr<RetainedMemoryBudget> queryMemoryBudget)
    : implementation_(std::make_unique<Implementation>(std::move(queryMemoryBudget))) {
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
        planner_->rollbackTransaction();
    planner_ = std::exchange(other.planner_, nullptr);
    return *this;
}

MultiDomainPlanner::GraphTransaction::~GraphTransaction() {
    if (planner_)
        planner_->rollbackTransaction();
}

void MultiDomainPlanner::GraphTransaction::commit() {
    if (planner_) {
        planner_->commitTransaction();
        planner_ = nullptr;
    }
}

MultiDomainPlanner::GraphTransaction MultiDomainPlanner::beginGraphTransaction() {
    return GraphTransaction(implementation_ ? this : nullptr);
}

MultiDomainPlanner::GraphTransaction MultiDomainPlanner::beginMutation() {
    // Public mutations already hold mutationMutex. A batch owns its rollback checkpoint;
    // standalone calls get the exact same guarantee without a second publication path.
    return GraphTransaction(implementation_->transactionDepth == 0 ? this : nullptr);
}

void MultiDomainPlanner::beginTransaction() {
    std::unique_lock lock(implementation_->mutationMutex);
    if (implementation_->transactionDepth == 0) {
        enterTransaction(implementation_->transactionMarker, this);
        try {
            implementation_->checkpoint.emplace(
                Implementation::Checkpoint{implementation_->automaticTransitions,
                                           implementation_->generatedTransitions,
                                           implementation_->lastGenerationReport});
            implementation_->store.beginTransaction();
        } catch (...) {
            implementation_->checkpoint.reset();
            leaveTransaction(implementation_->transactionMarker);
            throw;
        }
        // Store preparation succeeded; all swaps are non-allocating. Retain exact originals
        // rather than restoring copies with potentially different bucket/capacity footprints.
        auto& checkpoint = *implementation_->checkpoint;
        implementation_->automaticTransitions.swap(checkpoint.automaticTransitions);
        implementation_->generatedTransitions.swap(checkpoint.generatedTransitions);
        std::swap(implementation_->lastGenerationReport, checkpoint.lastGenerationReport);
        implementation_->rollbackOnly = false;
    }
    ++implementation_->transactionDepth;
    // The scope owns this recursive lock until commit or rollback, including nested scopes.
    static_cast<void>(lock.release());
}

void MultiDomainPlanner::commitTransaction() {
    if (implementation_->rollbackOnly)
        throw std::logic_error("nested graph transaction was abandoned");
    if (implementation_->transactionDepth == 1) {
        if (!implementation_->transitionDirtyProviders.empty()
            && implementation_->automaticTransitions) {
            implementation_->lastGenerationReport =
                NavigationTransitionGenerator::generateForProviders(
                    *this,
                    implementation_->transitionDirtyProviders,
                    *implementation_->automaticTransitions);
            for (const NavTransitionId id :
                 implementation_->lastGenerationReport.generatedTransitions)
                implementation_->generatedTransitions.insert(id);
        }
        implementation_->store.commitTransaction();
        implementation_->checkpoint.reset();
        implementation_->transitionDirtyProviders.clear();
        leaveTransaction(implementation_->transactionMarker);
    }
    --implementation_->transactionDepth;
    implementation_->mutationMutex.unlock();
}

void MultiDomainPlanner::rollbackTransaction() noexcept {
    implementation_->rollbackOnly = true;
    if (--implementation_->transactionDepth == 0) {
        implementation_->store.rollbackTransaction();
        auto& checkpoint = *implementation_->checkpoint;
        implementation_->automaticTransitions.swap(checkpoint.automaticTransitions);
        implementation_->generatedTransitions.swap(checkpoint.generatedTransitions);
        std::swap(implementation_->lastGenerationReport, checkpoint.lastGenerationReport);
        implementation_->checkpoint.reset();
        implementation_->transitionDirtyProviders.clear();
        leaveTransaction(implementation_->transactionMarker);
    }
    implementation_->mutationMutex.unlock();
}

std::optional<NavProviderId>
MultiDomainPlanner::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    if (!implementation_)
        return std::nullopt;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    const auto id = implementation_->store.registerProvider(std::move(provider));
    if (id && implementation_->automaticTransitions) {
        if (std::ranges::find(implementation_->transitionDirtyProviders, *id)
            == implementation_->transitionDirtyProviders.end())
            implementation_->transitionDirtyProviders.push_back(*id);
    }
    if (id)
        transaction.commit();
    return id;
}

bool MultiDomainPlanner::replaceProvider(NavProviderId id,
                                         std::shared_ptr<const INavigationProvider> provider) {
    if (!implementation_ || !provider)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    const auto transitions = implementation_->store.transitionIdsForProvider(id);
    // Keep validation in the store and do not erase generated ownership on a false result,
    // including inside an explicit batch where this call does not own the rollback scope.
    if (!implementation_->store.replaceProvider(id, std::move(provider)))
        return false;
    for (const auto transition : transitions) {
        if (implementation_->generatedTransitions.contains(transition)) {
            static_cast<void>(implementation_->store.removeTransition(transition));
            implementation_->generatedTransitions.erase(transition);
        }
    }
    if (implementation_->automaticTransitions) {
        if (std::ranges::find(implementation_->transitionDirtyProviders, id)
            == implementation_->transitionDirtyProviders.end())
            implementation_->transitionDirtyProviders.push_back(id);
    }
    transaction.commit();
    return true;
}

bool MultiDomainPlanner::unregisterProvider(NavProviderId id) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    const auto removed = implementation_->store.transitionIdsForProvider(id);
    if (!implementation_->store.unregisterProvider(id))
        return false;
    for (const auto transition : removed)
        implementation_->generatedTransitions.erase(transition);
    transaction.commit();
    return true;
}

std::shared_ptr<const INavigationProvider> MultiDomainPlanner::provider(NavProviderId id) const {
    if (!implementation_)
        return nullptr;
    return hasActiveTransaction(this) ? implementation_->store.currentProvider(id)
                                      : implementation_->store.provider(id);
}

std::vector<NavProviderId> MultiDomainPlanner::providerIds() const {
    if (!implementation_)
        return {};
    return hasActiveTransaction(this) ? implementation_->store.currentProviderIds()
                                      : implementation_->store.providerIds();
}

bool MultiDomainPlanner::enableAutomaticTransitions(
    const NavigationTransitionGenerationSettings& settings) {
    if (!implementation_ || !settings.valid())
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    for (const NavTransitionId id : implementation_->generatedTransitions)
        static_cast<void>(implementation_->store.removeTransition(id));
    implementation_->generatedTransitions.clear();
    implementation_->automaticTransitions = settings;
    static_cast<void>(refreshAutomaticTransitions());
    transaction.commit();
    return true;
}

void MultiDomainPlanner::disableAutomaticTransitions() {
    if (!implementation_)
        return;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    for (const NavTransitionId id : implementation_->generatedTransitions)
        static_cast<void>(implementation_->store.removeTransition(id));
    implementation_->generatedTransitions.clear();
    implementation_->automaticTransitions.reset();
    implementation_->lastGenerationReport = {};
    transaction.commit();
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
    auto transaction = beginMutation();
    if (!implementation_->automaticTransitions) {
        implementation_->lastGenerationReport = {};
        transaction.commit();
        return {};
    }
    implementation_->lastGenerationReport = NavigationTransitionGenerator::generate(
        *this, *implementation_->automaticTransitions, validationOptions);
    for (const NavTransitionId id : implementation_->lastGenerationReport.generatedTransitions)
        implementation_->generatedTransitions.insert(id);
    // Exporting this value can allocate: prepare it before publishing, not after commit.
    auto report = implementation_->lastGenerationReport;
    transaction.commit();
    return report;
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
    auto transaction = beginMutation();
    const auto id = implementation_->store.addTransition(std::move(transition));
    if (id)
        transaction.commit();
    return id;
}

bool MultiDomainPlanner::updateTransition(NavDomainTransition transition) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    const NavTransitionId id = transition.id;
    if (!implementation_->store.updateTransition(std::move(transition)))
        return false;
    implementation_->generatedTransitions.erase(id);
    transaction.commit();
    return true;
}

bool MultiDomainPlanner::removeTransition(NavTransitionId id) {
    if (!implementation_)
        return false;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    if (!implementation_->store.removeTransition(id))
        return false;
    implementation_->generatedTransitions.erase(id);
    transaction.commit();
    return true;
}

std::vector<NavDomainTransition> MultiDomainPlanner::transitions() const {
    if (!implementation_)
        return {};
    return hasActiveTransaction(this) ? implementation_->store.currentTransitions()
                                      : implementation_->store.transitions();
}

bool MultiDomainPlanner::transitionCurrent(const TransitionTraversal& traversal) const {
    return implementation_ && implementation_->store.snapshot()->transitionCurrent(traversal);
}

void MultiDomainPlanner::clear() {
    if (!implementation_)
        return;
    std::lock_guard lock(implementation_->mutationMutex);
    auto transaction = beginMutation();
    implementation_->store.clear();
    implementation_->generatedTransitions.clear();
    implementation_->lastGenerationReport = {};
    transaction.commit();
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
    try {
        const auto budget = implementation_->queryMemoryBudget
                                ? implementation_->queryMemoryBudget
                                : queryOptions.execution.memoryBudget;
        std::optional<QueryOptions> ownedOptions;
        if (budget != queryOptions.execution.memoryBudget) {
            ownedOptions.emplace(queryOptions);
            ownedOptions->execution.memoryBudget = budget;
        }
        const auto& effectiveOptions = ownedOptions ? *ownedOptions : queryOptions;
        // Declaration order keeps the borrowed PMR resource alive through assembly and all
        // temporary-container destructors. The public result never borrows this resource.
        std::optional<foundation_detail::BudgetMemoryResource> scratch;
        if (budget)
            scratch.emplace(*budget, foundation_detail::BudgetMemoryResource::Reclamation::allowed);
        auto* memory = scratch ? &*scratch : nullptr;
        const auto graph = implementation_->store.snapshot();
        auto search =
            settings.retained
                ? multi_domain_detail::RetainedRouteAccess::find(
                      *settings.retained, graph, start, goal, effectiveOptions, settings, memory)
                : multi_domain_detail::MultiDomainRouteSearch::find(
                      *graph, start, goal, effectiveOptions, settings, memory);
        multi_domain_detail::refinePortalRoute(*graph, effectiveOptions, search);
        if (!search.readSet.current()) {
            MultiDomainPathResult result;
            result.query = {
                PathStatus::staleVolume, {}, "provider changed during route preparation"};
            result.highLevelExpansions = search.expansions;
            return result;
        }
        return multi_domain_detail::MultiDomainPathAssembler::assemble(*graph, std::move(search));
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        MultiDomainPathResult result;
        result.query = {
            PathStatus::budgetExceeded, {}, "multi-domain scratch memory budget exceeded"};
        return result;
    }
}

} // namespace rgn
