#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/separation_rounding.h>
#include <rgn/motion/control/guidance/execution_contract.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/linear_separation.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/route_execution.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/topology/connectivity_snapshot.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>

namespace rgn {
namespace {
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
using motion_detail::separationRoundingMargin;
struct Refusal {
    PathStatus status;
};
using Center = std::array<double, 3>;
// Structural graph identities: seedNodes installs the two endpoints first.
constexpr NavigationTopologyNodeId sourceNode = 1, targetNode = 2;
Center center(Vec3 anchor, Vec3 offset) {
    // Match the native forecast's float physical-center representation. This is
    // not a double add/subtract round trip that could admit an uncertifiable chord.
    const auto value = anchor + offset;
    return {
        static_cast<double>(value.x), static_cast<double>(value.y), static_cast<double>(value.z)};
}
float magnitude(const Center& value) {
    return Vec3{
        static_cast<float>(value[0]), static_cast<float>(value[1]), static_cast<float>(value[2])}
        .length();
}
bool validBody(const NavigationStationaryGroundBody& body) {
    return body.position.finite() && body.centerOffset.finite() && body.velocity == Vec3{}
           && body.acceleration == Vec3{} && std::isfinite(body.radius) && body.radius >= 0
           && std::isfinite(magnitude(center(body.position, body.centerOffset)));
}
bool valid(const NavigationStationaryGroundQuery& query,
           const NavigationStationaryGroundWork& work) {
    return validBody(query.mover) && query.target.finite()
           && std::isfinite(magnitude(center(query.target, query.mover.centerOffset)))
           && query.maximumBodies > query.obstacles.size()
           && work.pairChecks <= query.maximumPairChecks && std::isfinite(query.clearanceRadius)
           && query.clearanceRadius >= 0 && std::isfinite(query.seedDeviation)
           && query.seedDeviation >= 0
           && guidance_detail::validExecution(query.routing, query.execution);
}
void checkControl(const QueryControl& execution) {
    const auto status = query_detail::interruptionStatus(execution);
    if (status != PathStatus::success)
        throw Refusal{status};
}
void validateObservations(const NavigationStationaryGroundQuery& query) {
    checkControl(query.execution);
    for (const auto& body : query.obstacles) {
        checkControl(query.execution);
        if (!validBody(body))
            throw Refusal{PathStatus::invalidRequest};
    }
}
void increment(std::size_t& value) {
    if (value == std::numeric_limits<std::size_t>::max())
        throw Refusal{PathStatus::budgetExceeded};
    ++value;
}
class Geometry {
public:
    Geometry(const NavigationStationaryGroundQuery& query, NavigationStationaryGroundWork& work)
        : query_(query), work_(work), stamp_(query.terrain.stamp()) {}
    void check() const {
        checkControl(query_.execution);
    }
    void publication() const {
        if (query_.terrain.stamp() != stamp_)
            throw Refusal{PathStatus::staleVolume};
        check();
    }
    bool chord(Vec3 from, Vec3 to) {
        check();
        const auto a = center(from, query_.mover.centerOffset);
        const auto b = center(to, query_.mover.centerOffset);
        if (!std::isfinite(magnitude(a)) || !std::isfinite(magnitude(b)))
            return false;
        for (const auto& body : query_.obstacles) {
            check();
            increment(work_.broadVisits);
            const auto c = center(body.position, body.centerOffset);
            const double reserve = 2.
                                   * static_cast<double>(separationRoundingMargin(
                                       std::max(magnitude(a), magnitude(b)), magnitude(c)));
            const double radius = static_cast<double>(query_.mover.radius)
                                  + static_cast<double>(body.radius) + reserve;
            if (separateBounds(a, b, c, radius))
                continue;
            if (work_.pairChecks >= query_.maximumPairChecks)
                throw Refusal{PathStatus::budgetExceeded};
            ++work_.pairChecks;
            if (coordination_detail::LinearSeparation(a, c, b, c).closestSquared()
                < radius * radius)
                return false;
        }
        check();
        increment(work_.terrainChecks);
        const auto permitted = query_.terrain.permitsSegment(from, to, query_.clearanceRadius);
        publication();
        return permitted;
    }

private:
    static bool separateBounds(const Center& a, const Center& b, const Center& c, double radius) {
        // Bounded 3-axis certificate, O(1) scalar work/storage per sphere/chord.
        // Nonoverlap skips the exact primitive; overlap proves nothing. Outer O(B)
        // visits, oracle calls and numeric reserves remain unchanged and counted.
        for (std::size_t axis = 0; axis < a.size(); ++axis)
            if (coordination_detail::separatedAxisIntervals(std::min(a[axis], b[axis]),
                                                            std::max(a[axis], b[axis]),
                                                            c[axis],
                                                            c[axis],
                                                            radius))
                return true;
        return false;
    }
    const NavigationStationaryGroundQuery& query_;
    NavigationStationaryGroundWork& work_;
    TrajectoryConstraintStamp stamp_;
};
// A square's L1 displacement is at most 2R. With k from the native two reserves,
// solve M >= |center|+2*(R0+kM), then round M outward. O(1) seed arithmetic/storage;
// every produced point/chord is still tested by Geometry, so this is no certificate.
double seedReserve(double bodySum, float centerMagnitude) {
    const double unit = 2. * static_cast<double>(separationRoundingMargin(1.F, 1.F));
    const double bound =
        std::max(1., static_cast<double>(centerMagnitude) + 2. * bodySum) / (1. - 2. * unit);
    const auto outward =
        std::nextafter(static_cast<float>(bound), std::numeric_limits<float>::infinity());
    return 2. * static_cast<double>(separationRoundingMargin(outward, centerMagnitude));
}
using Nodes = SharedBudgetVector<NavigationConnectivityNode>;
void append(Nodes& nodes, Vec3 point, const NavigationIncrementalSettings& limits) {
    if (nodes.size() >= limits.maximumNodes
        || nodes.size() == std::numeric_limits<NavigationTopologyNodeId>::max())
        throw Refusal{PathStatus::budgetExceeded};
    nodes.push_back({static_cast<NavigationTopologyNodeId>(nodes.size() + 1), {point, point}});
}
void seedNodes(const NavigationStationaryGroundQuery& query, Geometry& geometry, Nodes& nodes) {
    append(nodes, query.mover.position, query.routing);
    append(nodes, query.target, query.routing);
    for (const auto& body : query.obstacles) {
        geometry.check();
        const auto c = center(body.position, body.centerOffset);
        const double bodySum =
            static_cast<double>(query.mover.radius) + static_cast<double>(body.radius);
        const auto base = bodySum + static_cast<double>(query.seedDeviation);
        const auto radius = base + seedReserve(base, magnitude(c));
        for (const int x : {-1, 1})
            for (const int y : {-1, 1}) {
                const Vec3 candidate{
                    std::nextafter(
                        static_cast<float>(c[0] - static_cast<double>(query.mover.centerOffset.x)
                                           + x * radius),
                        static_cast<float>(x) * std::numeric_limits<float>::infinity()),
                    std::nextafter(
                        static_cast<float>(c[1] - static_cast<double>(query.mover.centerOffset.y)
                                           + y * radius),
                        static_cast<float>(y) * std::numeric_limits<float>::infinity()),
                    query.mover.position.z};
                if (candidate.finite() && geometry.chord(candidate, candidate))
                    append(nodes, candidate, query.routing);
            }
    }
}
SharedBudgetVector<NavigationPortal>
buildArcs(const NavigationStationaryGroundQuery& query, Geometry& geometry, const Nodes& nodes) {
    SharedBudgetVector<NavigationPortal> arcs{
        SharedBudgetAllocator<NavigationPortal>(query.routing.memoryBudget.get())};
    for (std::size_t a = 0; a < nodes.size(); ++a)
        for (std::size_t b = a + 1; b < nodes.size(); ++b) {
            const auto from = nodes[a].bounds.min, to = nodes[b].bounds.min;
            if (!geometry.chord(from, to))
                continue;
            if (arcs.size() > query.routing.maximumPortals
                || query.routing.maximumPortals - arcs.size() < 2)
                throw Refusal{PathStatus::budgetExceeded};
            const auto cost = distance(from, to);
            if (!std::isfinite(cost))
                throw Refusal{PathStatus::budgetExceeded};
            arcs.push_back({nodes[a].id, nodes[b].id, from, to, cost, 0});
            arcs.push_back({nodes[b].id, nodes[a].id, to, from, cost, 0});
        }
    return arcs;
}
NavigationStationaryGroundResult
solve(const NavigationStationaryGroundQuery& query, Geometry& geometry, std::span<Vec3> output) {
    const auto* ledger = query.routing.memoryBudget.get();
    Nodes nodes{SharedBudgetAllocator<NavigationConnectivityNode>(ledger)};
    seedNodes(query, geometry, nodes);
    auto arcs = buildArcs(query, geometry, nodes);
    auto graph = std::allocate_shared<NavigationConnectivityGraph>(
        SharedBudgetAllocator<NavigationConnectivityGraph>(ledger));
    if (!connectivity_detail::SnapshotAccess::rebuild(
            *graph, nodes, arcs, query.routing.memoryBudget))
        return {PathStatus::invalidRequest};
    // Drop duplicate E-arc input before search capture. Publication overlap was
    // already admitted; O(E) release/allocator costs are separate from this swap.
    SharedBudgetVector<NavigationPortal>{arcs.get_allocator()}.swap(arcs);
    NavigationIncrementalRoutes routes(graph, query.routing);
    const auto refreshed =
        incremental_detail::RouteExecution::refresh(routes, targetNode, query.execution);
    if (refreshed != PathStatus::success)
        return {refreshed};
    SharedBudgetVector<NavigationTopologyNodeId> ids(
        nodes.size(), 0, SharedBudgetAllocator<NavigationTopologyNodeId>(ledger));
    const auto route =
        incremental_detail::RouteExecution::writeNodes(routes, sourceNode, ids, query.execution);
    geometry.publication();
    if (route.info.status != PathStatus::success)
        return {route.info.status, 0, route.info.expandedNodes};
    if (route.written > output.size())
        return {PathStatus::budgetExceeded, 0, route.info.expandedNodes};
    for (std::size_t i = 0; i < route.written; ++i)
        output[i] = nodes[static_cast<std::size_t>(ids[i] - 1)].bounds.min;
    return {PathStatus::success, route.written, route.info.expandedNodes};
}
} // namespace
NavigationStationaryGroundResult
proposeNavigationStationaryGroundRoute(const NavigationStationaryGroundQuery& query,
                                       std::span<Vec3> output,
                                       NavigationStationaryGroundWork& work) {
    if (!valid(query, work))
        return {};
    query.routing.requireSupportedCompute();
    try {
        validateObservations(query);
        Geometry geometry(query, work);
        geometry.check();
        const auto from = query.mover.position;
        const bool same = from == query.target;
        if (query.routing.maximumNodes < (same ? 1U : 2U) || output.size() < (same ? 1U : 2U))
            return {PathStatus::budgetExceeded};
        // A certified direct chord needs no dense graph: O(B) body visits/O(1)
        // local storage instead of O(V^2*B) broad visits/O(V+E) graph buffers.
        // Same clearance, pair accounting, stamps and final control boundary;
        // terrain callback and allocation/retirement costs are not made O(1).
        if (geometry.chord(from, query.target)) {
            geometry.publication();
            output[0] = from;
            if (!same)
                output[1] = query.target;
            return {PathStatus::success, same ? 1U : 2U};
        }
        if (same || !geometry.chord(from, from) || !geometry.chord(query.target, query.target))
            return {PathStatus::noPath};
        return solve(query, geometry, output);
    } catch (const Refusal& refused) {
        return {refused.status};
    } catch (const std::bad_alloc&) {
        return {PathStatus::budgetExceeded};
    } catch (const std::length_error&) {
        return {PathStatus::budgetExceeded};
    }
}
} // namespace rgn
