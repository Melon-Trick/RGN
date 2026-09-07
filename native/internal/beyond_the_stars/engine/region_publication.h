#pragma once

#include <beyond_the_stars/engine/navigation_engine_state.h>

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
struct RegionPublication {
    [[nodiscard]] static std::vector<NavigationRegionResult>
    publish(NavigationEngineState& state,
            std::span<RegionRegistration> registrations,
            NavigationRegionResult& failure);
};

} // namespace beyond_the_stars::engine_detail
