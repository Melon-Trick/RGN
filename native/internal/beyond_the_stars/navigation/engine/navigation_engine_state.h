#pragma once

#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/registry/slot_registry.h>
#include <beyond_the_stars/navigation/runtime/navigation_service.h>

#include <memory>
#include <utility>

namespace beyond_the_stars::engine_detail {

struct RegionBinding {
    NavProviderId provider{};
    std::shared_ptr<const INavigationProvider> implementation;
};

struct AgentBinding {
    NavigationAgentHandle serviceAgent{};
};

struct NavigationEngineState {
    explicit NavigationEngineState(NavigationServiceSettings settings)
        : service(std::move(settings)) {}

    NavigationService service;
    registry_detail::SlotRegistry<RegionBinding, NavigationRegionHandle> regions;
    registry_detail::SlotRegistry<AgentBinding, NavigationEngineAgentHandle> agents;
};

} // namespace beyond_the_stars::engine_detail
