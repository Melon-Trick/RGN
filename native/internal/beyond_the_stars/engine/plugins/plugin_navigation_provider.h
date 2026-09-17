#pragma once
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/plugin_api.h>

#include <memory>
namespace beyond_the_stars::plugin_detail {
/// Shared DLL/host adapter; validates and copies the size-versioned descriptor.
std::shared_ptr<const INavigationProvider> makeProvider(const BtsPluginProviderDescriptor&,
                                                        std::shared_ptr<const void> lifetime);
PathResult
invokeProviderPlanner(const BtsPluginPlannerDescriptor&, Vec3, Vec3, const QueryOptions&);
} // namespace beyond_the_stars::plugin_detail
