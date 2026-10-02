#pragma once
#include <rgn/world/geometry/geometry_provider.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <array>
#include <map>
#include <span>
#include <utility>
#include <vector>
namespace topology_test {
struct CorpusTopology {
    std::vector<rgn::NavigationConnectivityNode> nodes;
    std::vector<rgn::NavigationPortal> portals;
};
// Exact shared-edge adjacency from retained external triangle meshes. Coarse topology only.
inline CorpusTopology build(std::span<const rgn::Triangle> triangles) {
    using namespace rgn;
    CorpusTopology result;
    auto& nodes = result.nodes;
    auto& portals = result.portals;
    using Point = std::array<float, 3>;
    std::map<std::array<Point, 2>, std::vector<std::size_t>> adjacency;
    for (const auto& triangle : triangles) {
        nodes.push_back({nodes.size() + 1, triangle.bounds()});
        const std::array vertices{triangle.a, triangle.b, triangle.c};
        for (std::size_t edge = 0; edge < 3; ++edge) {
            const auto a = vertices[edge], b = vertices[(edge + 1) % 3];
            std::array<Point, 2> key{{{a.x, a.y, a.z}, {b.x, b.y, b.z}}};
            if (key[1] < key[0])
                std::swap(key[0], key[1]);
            adjacency[key].push_back(nodes.size() - 1);
        }
    }
    for (const auto& [key, faces] : adjacency) {
        const Vec3 midpoint{(key[0][0] + key[1][0]) * .5F,
                            (key[0][1] + key[1][1]) * .5F,
                            (key[0][2] + key[1][2]) * .5F};
        for (const auto from : faces)
            for (const auto to : faces)
                if (from != to)
                    portals.push_back({nodes[from].id, nodes[to].id, midpoint, midpoint, 0, 0});
    }
    return result;
}
} // namespace topology_test
