#pragma once
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/plugin_api.h>

#include <memory>
#include <optional>
namespace beyond_the_stars::plugin_detail {
std::optional<NavigationPlannerDescriptor> makePlanner(const BtsPluginPlannerDescriptor&,
                                                       std::shared_ptr<const void>);
}
