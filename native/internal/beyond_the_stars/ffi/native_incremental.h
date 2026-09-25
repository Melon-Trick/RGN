#pragma once
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <optional>
namespace beyond_the_stars::ffi_detail {
inline BtsIncrementalInfo incrementalInfo(const NavigationIncrementalInfo& info) {
    return {sizeof(BtsIncrementalInfo),
            BTS_NATIVE_STRUCT_VERSION_1,
            static_cast<uint32_t>(info.status),
            0,
            info.generation,
            info.goal,
            info.nodeCount,
            info.portalCount,
            info.expandedNodes,
            info.reusedNodes,
            info.queuedNodes};
}
inline std::optional<NavigationIncrementalSettings>
incrementalSettings(const BtsIncrementalSettings* settings) {
    if (!validStructure(settings, offsetof(BtsIncrementalSettings, algorithm))
        || (settings->struct_size != offsetof(BtsIncrementalSettings, algorithm)
            && settings->struct_size < sizeof(*settings)))
        return std::nullopt;
    const NavigationIncrementalSettings config{
        static_cast<std::size_t>(settings->maximum_nodes),
        static_cast<std::size_t>(settings->maximum_portals),
        static_cast<std::size_t>(settings->maximum_expansions),
        settings->struct_size >= sizeof(*settings)
            ? static_cast<IncrementalAlgorithm>(settings->algorithm)
            : IncrementalAlgorithm::reverseLpa};
    if (!config.valid() || config.maximumNodes != settings->maximum_nodes
        || config.maximumPortals != settings->maximum_portals
        || config.maximumExpansions != settings->maximum_expansions)
        return std::nullopt;
    return config;
}
} // namespace beyond_the_stars::ffi_detail
