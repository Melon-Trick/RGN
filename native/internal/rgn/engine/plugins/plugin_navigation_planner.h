#pragma once
#include <rgn/engine/registry/navigation_planner_registry.h>
#include <rgn/plugin_api.h>

#include <memory>
#include <optional>
namespace rgn::plugin_detail {
std::optional<NavigationPlannerDescriptor> makePlanner(const RgnPluginPlannerDescriptor&,
                                                       std::shared_ptr<const void>);
}
