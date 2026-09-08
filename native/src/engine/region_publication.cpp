#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/region_publication.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/navigation/foundation/memory/reserve_capacity.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <memory>
#include <mutex>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine_detail {

std::vector<NavigationRegionResult>
RegionPublication::publish(NavigationEngineState& state,
                           std::span<RegionRegistration> registrations,
                           NavigationRegionResult& failure,
                           std::unique_lock<std::mutex> operationLock) try {
    std::vector<NavigationRegionResult> result;
    result.reserve(registrations.size());
    for (auto& registration : registrations) {
        auto& binding = registration.binding;
        if (!binding.implementation || !binding.implementation->valid()
            || !registration.policy.valid()) {
            failure = failedRegion(NavigationEngineStatus::invalidInput,
                                   "navigation provider or region policy is invalid");
            return {};
        }
        binding.managed =
            std::make_shared<ManagedNavigationProvider>(binding.implementation,
                                                        registration.policy,
                                                        state.settings.maximumCachedPaths,
                                                        state.retention);
    }
    if (!operationLock.owns_lock())
        operationLock = std::unique_lock(state.operationMutex);
    foundation_detail::reserveGeometrically(state.liveRegions,
                                            state.liveRegions.size() + registrations.size());
    auto slots = state.regions.beginInsertion(registrations.size());
    if (!slots.valid()) {
        failure = failedRegion(NavigationEngineStatus::registrationFailed,
                               "navigation region registry exhausted");
        return {};
    }
    // Declared after slots: unwind the graph first, then retire the provisional Engine handles.
    auto graph = state.service.implementation_->planner.beginGraphTransaction();
    for (auto& registration : registrations) {
        auto& binding = registration.binding;
        const auto provider = state.service.registerProvider(binding.managed);
        if (!provider) {
            failure = failedRegion(NavigationEngineStatus::registrationFailed,
                                   "navigation service rejected the provider");
            return {};
        }
        binding.provider = *provider;
        const auto domain = binding.implementation->domain();
        const auto bounds = binding.authoritativeBounds;
        const auto handle = slots.insert(std::move(binding));
        if (!handle) {
            failure = failedRegion(NavigationEngineStatus::registrationFailed,
                                   "navigation region registry exhausted");
            return {};
        }
        result.push_back({NavigationEngineStatus::success, *handle, domain, bounds, {}});
    }
    graph.commit();
    // Only non-allocating handle copies remain after the graph is published.
    for (const auto& region : result)
        state.liveRegions.push_back(region.region);
    slots.commit();
    return result;
} catch (const foundation_detail::MemoryBudgetExceeded&) {
    failure = failedRegion(NavigationEngineStatus::budgetExceeded,
                           "navigation region publication exceeds the shared memory budget");
    return {};
}

} // namespace beyond_the_stars::engine_detail
