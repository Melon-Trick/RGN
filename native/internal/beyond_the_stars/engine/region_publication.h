#pragma once

#include <beyond_the_stars/engine/navigation_engine_state.h>

#include <mutex>
#include <span>
#include <vector>

namespace beyond_the_stars::engine_detail {

/// Private preparation data. Bakes/captures finish before any Engine handle is published.
struct RegionRegistration {
    RegionBinding binding;
    NavigationRegionPolicy policy;
};

/// One publication path for a single region and a prepared LOD batch. The operation and registry
/// writer locks cover one planner transaction. Failure retires provisional handles without
/// allocation, preserves pre-existing regions and never unregisters a partially published batch.
/// Ground preparation may transfer its operationMutex lock to keep the obstacle snapshot stable
/// through publication. Other callers leave the lock empty and acquire it after wrapper
/// preparation.
struct RegionPublication {
    [[nodiscard]] static std::vector<NavigationRegionResult>
    publish(NavigationEngineState& state,
            std::span<RegionRegistration> registrations,
            NavigationRegionResult& failure,
            std::unique_lock<std::mutex> operationLock = {});
};

} // namespace beyond_the_stars::engine_detail
