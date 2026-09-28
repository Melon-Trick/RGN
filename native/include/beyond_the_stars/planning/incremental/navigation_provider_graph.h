#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <memory>
#include <optional>
#include <span>
#include <string>

namespace beyond_the_stars {

/// Immutable domain-owned fine graph for one body/traversal policy and publication.
/// The adapter certifies each edge and materializes the selected route using its ordinary
/// endpoint, corridor and post-processing contracts. Inspection primitives are not certificates.
class NavigationProviderGraph {
public:
    NavigationProviderGraph() = default;
    NavigationProviderGraph(const NavigationProviderGraph&) = default;
    NavigationProviderGraph& operator=(const NavigationProviderGraph&) = default;
    NavigationProviderGraph(NavigationProviderGraph&&) = default;
    NavigationProviderGraph& operator=(NavigationProviderGraph&&) = default;
    virtual ~NavigationProviderGraph() = default;
    [[nodiscard]] virtual std::span<const NavigationConnectivityNode> nodes() const noexcept = 0;
    [[nodiscard]] virtual std::span<const NavigationPortal> portals() const noexcept = 0;
    [[nodiscard]] virtual std::optional<NavigationTopologyNodeId>
    project(Vec3 position, const QueryOptions& options) const = 0;
    [[nodiscard]] virtual PathResult materialize(Vec3 start,
                                                 Vec3 goal,
                                                 const NavigationRoute& route,
                                                 std::size_t expandedNodes,
                                                 const QueryOptions& options) const = 0;
};

struct NavigationProviderGraphCapture {
    PathStatus status{PathStatus::invalidRequest};
    std::shared_ptr<const NavigationProviderGraph> graph;
    std::string message;
};
} // namespace beyond_the_stars
