#pragma once
#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
struct RgnNavigationFlowField {
    rgn::NavigationFlowField value;
};
namespace rgn::ffi_detail {
inline RgnIncrementalInfo incrementalInfo(const NavigationIncrementalInfo& info) {
    return {sizeof(RgnIncrementalInfo),
            RGN_NATIVE_STRUCT_VERSION_1,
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
incrementalSettings(const RgnIncrementalSettings* settings) {
    if (!validStructure(settings, offsetof(RgnIncrementalSettings, algorithm))
        || (settings->struct_size != offsetof(RgnIncrementalSettings, algorithm)
            && settings->struct_size != offsetof(RgnIncrementalSettings, fine_graph)
            && settings->struct_size != offsetof(RgnIncrementalSettings, memory_budget)
            && settings->struct_size != offsetof(RgnIncrementalSettings, compute_backend)
            && settings->struct_size < sizeof(*settings)))
        return std::nullopt;
    NavigationIncrementalSettings config{
        static_cast<std::size_t>(settings->maximum_nodes),
        static_cast<std::size_t>(settings->maximum_portals),
        static_cast<std::size_t>(settings->maximum_expansions),
        settings->struct_size >= offsetof(RgnIncrementalSettings, fine_graph)
            ? static_cast<IncrementalAlgorithm>(settings->algorithm)
            : IncrementalAlgorithm::reverseLpa,
        settings->struct_size >= offsetof(RgnIncrementalSettings, memory_budget)
            && settings->fine_graph != 0,
        {},
        settings->struct_size >= sizeof(*settings)
            ? static_cast<NavigationComputeBackend>(settings->compute_backend)
            : NavigationComputeBackend::cpu};
    if ((settings->struct_size >= offsetof(RgnIncrementalSettings, memory_budget)
         && settings->fine_graph > 1)
        || !config.valid() || config.maximumNodes != settings->maximum_nodes
        || config.maximumPortals != settings->maximum_portals
        || config.maximumExpansions != settings->maximum_expansions)
        return std::nullopt;
    if (settings->struct_size >= offsetof(RgnIncrementalSettings, compute_backend)
        && settings->memory_budget)
        config.memory(settings->memory_budget->value);
    return config;
}
} // namespace rgn::ffi_detail
