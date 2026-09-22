#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <ratio>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"
#include "connectivity_corpus_support.h"

using namespace beyond_the_stars;
namespace {
void require(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}
std::vector<std::size_t> largestComponent(const topology_test::CorpusTopology& topology) {
    std::vector<std::vector<std::size_t>> neighbours(topology.nodes.size());
    for (const auto& portal : topology.portals)
        neighbours[static_cast<std::size_t>(portal.from - 1)].push_back(
            static_cast<std::size_t>(portal.to - 1));
    std::vector<bool> seen(topology.nodes.size());
    std::vector<std::size_t> best;
    for (std::size_t start = 0; start < seen.size(); ++start) {
        if (seen[start])
            continue;
        std::vector<std::size_t> component{start};
        seen[start] = true;
        for (std::size_t i = 0; i < component.size(); ++i)
            for (auto next : neighbours[component[i]])
                if (!seen[next]) {
                    seen[next] = true;
                    component.push_back(next);
                }
        if (component.size() > best.size())
            best = std::move(component);
    }
    return best;
}
void corpus(const std::filesystem::path& source, const std::filesystem::path& output) {
    const auto mesh = bts_scene::readObj(source);
    auto topology = topology_test::build(mesh.triangles);
    auto graph = std::make_shared<NavigationConnectivityGraph>();
    const auto component = largestComponent(topology);
    require(component.size() >= 14, "external connected component");
    std::vector<std::size_t> selected;
    const auto select = [&](std::size_t node) {
        if (selected.size() >= 14)
            return;
        const auto p = topology.nodes[node].bounds.center();
        if (std::none_of(selected.begin(), selected.end(), [&](auto other) {
                return distance(p, topology.nodes[other].bounds.center()) <= .05F;
            }))
            selected.push_back(node);
    };
    for (std::size_t i = 0; i < component.size();
         i += std::max<std::size_t>(1, component.size() / 14))
        select(component[i]);
    for (auto node : component)
        select(node);
    require(selected.size() == 14, "separated external slots");
    const auto original = topology.portals;
    std::ofstream csv(output);
    require(bool(csv), "formation CSV");
    csv << "phase,direction,agent,sx,sy,sz,slot,x,y,z,status,cost,evaluations,milliseconds\n"
        << std::setprecision(12);
    std::size_t succeeded{}, unreachable{};
    for (int phase = 0; phase < 2; ++phase) {
        topology.portals = original;
        if (phase)
            std::erase_if(topology.portals,
                          [](const auto& edge) { return edge.from % 7 == 0 || edge.to % 7 == 0; });
        require(graph->rebuild(topology.nodes, topology.portals), "publish external generation");
        for (int direction = 0; direction < 2; ++direction) {
            auto order = selected;
            if (direction)
                std::reverse(order.begin(), order.end());
            constexpr std::size_t agentsCount = 6, slotsCount = 8;
            std::vector<NavigationFormationAgent> agents;
            std::vector<NavigationFormationSlot> slots;
            agents.reserve(agentsCount);
            slots.reserve(slotsCount);
            for (std::size_t i = 0; i < agentsCount; ++i)
                agents.push_back({i + 1, topology.nodes[order[i]].bounds.center(), .01F, 1, 0});
            for (std::size_t j = 0; j < slotsCount; ++j) {
                const auto& node = topology.nodes[order[agentsCount + j]];
                slots.push_back({node.id, node.bounds.center(), .01F});
            }
            std::vector<double> costs(agentsCount * slotsCount,
                                      std::numeric_limits<double>::infinity());
            NavigationIncrementalRoutes routes(graph,
                                               NavigationIncrementalSettings{}.expansions(200000));
            for (std::size_t j = 0; j < slotsCount; ++j) {
                require(routes.refresh(slots[j].id) == PathStatus::success, "field refresh");
                const auto field = routes.flowField();
                require(field.info.status == PathStatus::success, "field solve");
                for (std::size_t i = 0; i < agentsCount; ++i) {
                    const auto id = topology.nodes[order[i]].id;
                    const auto found = std::find_if(field.entries.begin(),
                                                    field.entries.end(),
                                                    [&](const auto& e) { return e.node == id; });
                    require(found != field.entries.end(), "field source retained");
                    if (found->reachable)
                        costs[i * slotsCount + j] = found->cost;
                }
            }
            std::vector<std::size_t> permutation(slotsCount);
            std::iota(permutation.begin(), permutation.end(), std::size_t{0});
            double optimum = std::numeric_limits<double>::infinity();
            do {
                double sum{};
                for (std::size_t i = 0; i < agentsCount; ++i)
                    sum += costs[i * slotsCount + permutation[i]];
                optimum = std::min(optimum, sum);
            } while (std::next_permutation(permutation.begin(), permutation.end()));
            NavigationFormation job(NavigationFormationSettings{}
                                        .layout(NavigationFormationShape::custom)
                                        .reassignmentCost(0));
            for (const auto& agent : agents)
                require(job.add(agent), "external formation agent");
            require(job.slots(slots) && job.costs(costs), "external route cost admission");
            const auto started = std::chrono::steady_clock::now();
            require(job.execute(), "external assignment execution");
            const auto milliseconds = std::chrono::duration<double, std::milli>(
                                          std::chrono::steady_clock::now() - started)
                                          .count();
            const auto& result = *job.result();
            if (!std::isfinite(optimum)) {
                require(phase && result.status == PathStatus::noPath && result.assignments.empty(),
                        "edited disconnected formation");
                ++unreachable;
                csv << phase << ',' << direction << ",0,0,0,0,0,0,0,0,"
                    << static_cast<int>(result.status) << ",0," << result.evaluations << ','
                    << milliseconds << '\n';
                continue;
            }
            require(result.status == PathStatus::success
                        && std::abs(result.totalCost - optimum) <= 1.e-10 * std::max(1., optimum),
                    "external assignment differs from exhaustive route-cost oracle");
            ++succeeded;
            for (std::size_t i = 0; i < agentsCount; ++i) {
                const auto& assignment = result.assignments[i];
                const auto path = graph->route(topology.nodes[order[i]].id, assignment.slot);
                require(path.valid()
                            && std::abs(static_cast<double>(path.estimatedCost) - assignment.cost)
                                   <= 1.e-4 * std::max(1., assignment.cost),
                        "assigned target lacks matching native route");
                csv << phase << ',' << direction << ',' << assignment.agent << ','
                    << agents[i].position.x << ',' << agents[i].position.y << ','
                    << agents[i].position.z << ',' << assignment.slot << ','
                    << assignment.position.x << ',' << assignment.position.y << ','
                    << assignment.position.z << ",0," << assignment.cost << ','
                    << result.evaluations << ',' << milliseconds << '\n';
            }
        }
    }
    require(succeeded >= 2 && succeeded + unreachable == 4, "external formation coverage");
    std::cout << source.filename().string() << ": assignments=" << succeeded
              << " disconnected=" << unreachable << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "expected corpus and CSV");
        corpus(argv[1], argv[2]);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
