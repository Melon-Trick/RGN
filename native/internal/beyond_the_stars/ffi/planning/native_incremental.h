#pragma once
#include <beyond_the_stars/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
struct BtsNavigationFlowField {
    beyond_the_stars::NavigationFlowField value;
};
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
            && settings->struct_size != offsetof(BtsIncrementalSettings, fine_graph)
            && settings->struct_size != offsetof(BtsIncrementalSettings, memory_budget)
            && settings->struct_size != offsetof(BtsIncrementalSettings, compute_backend)
            && settings->struct_size < sizeof(*settings)))
        return std::nullopt;
    NavigationIncrementalSettings config{
        static_cast<std::size_t>(settings->maximum_nodes),
        static_cast<std::size_t>(settings->maximum_portals),
        static_cast<std::size_t>(settings->maximum_expansions),
        settings->struct_size >= offsetof(BtsIncrementalSettings, fine_graph)
            ? static_cast<IncrementalAlgorithm>(settings->algorithm)
            : IncrementalAlgorithm::reverseLpa,
        settings->struct_size >= offsetof(BtsIncrementalSettings, memory_budget)
            && settings->fine_graph != 0,
        {},
        settings->struct_size >= sizeof(*settings)
            ? static_cast<NavigationComputeBackend>(settings->compute_backend)
            : NavigationComputeBackend::cpu};
    if ((settings->struct_size >= offsetof(BtsIncrementalSettings, memory_budget)
         && settings->fine_graph > 1)
        || !config.valid() || config.maximumNodes != settings->maximum_nodes
        || config.maximumPortals != settings->maximum_portals
        || config.maximumExpansions != settings->maximum_expansions)
        return std::nullopt;
    if (settings->struct_size >= offsetof(BtsIncrementalSettings, compute_backend)
        && settings->memory_budget)
        config.memory(settings->memory_budget->value);
    return config;
}
} // namespace beyond_the_stars::ffi_detail
