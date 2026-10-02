#pragma once
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/plugin_api.h>

#include <memory>
namespace rgn::plugin_detail {
/// Shared DLL/host adapter; validates and copies the size-versioned descriptor.
std::shared_ptr<const INavigationProvider> makeProvider(const RgnPluginProviderDescriptor&,
                                                        std::shared_ptr<const void> lifetime);

} // namespace rgn::plugin_detail
