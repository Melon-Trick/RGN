#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/guidance/execution_contract.h>
#include <rgn/motion/control/guidance/owned_stationary_path.h>
#include <rgn/motion/control/guidance/stationary_seeds.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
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
#include <concepts>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

namespace rgn {
namespace {
using foundation_detail::SharedBudgetAllocator;
using foundation_detail::SharedBudgetVector;
struct Refusal {
    PathStatus status;
};
// Structural graph identities: seedNodes installs the two endpoints first.
constexpr NavigationTopologyNodeId sourceNode = 1, targetNode = 2;
using motion_detail::stationarySphereCenter;
using motion_detail::stationarySphereMagnitude;
bool validBody(const NavigationStationaryGroundBody& body) {
    return body.position.finite() && body.centerOffset.finite() && body.velocity == Vec3{}
           && body.acceleration == Vec3{} && std::isfinite(body.radius) && body.radius >= 0
           && std::isfinite(
               stationarySphereMagnitude(stationarySphereCenter(body.position, body.centerOffset)));
}
bool valid(const NavigationStationaryGroundQuery& query,
           const NavigationStationaryGroundWork& work) {
    return validBody(query.mover) && query.target.finite()
           && std::isfinite(stationarySphereMagnitude(
               stationarySphereCenter(query.target, query.mover.centerOffset)))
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
        const motion_detail::StationarySphereChord chord(
            from, to, query_.mover.centerOffset, query_.mover.radius);
        if (!chord.finite())
            return false;
        for (const auto& body : query_.obstacles) {
            check();
            increment(work_.broadVisits);
            const auto pair = chord.pair(body.position, body.centerOffset, body.radius);
            if (pair.broadSeparated())
                continue;
            if (work_.pairChecks >= query_.maximumPairChecks)
                throw Refusal{PathStatus::budgetExceeded};
            ++work_.pairChecks;
            if (!pair.narrowSeparated())
                return false;
        }
        check();
        increment(work_.terrainChecks);
        const auto permitted = query_.terrain.permitsSegment(from, to, query_.clearanceRadius);
        publication();
        return permitted;
    }

private:
    const NavigationStationaryGroundQuery& query_;
    NavigationStationaryGroundWork& work_;
    TrajectoryConstraintStamp stamp_;
};
using Nodes = SharedBudgetVector<NavigationConnectivityNode>;
/// Borrowed data view, valid until output publication inside the solving scope.
/// Direct endpoints need no dynamic storage; indexed points borrow admitted nodes/IDs.
struct RoutePointView {
    Vec3 from, to;
    std::size_t directCount{};
    std::span<const NavigationConnectivityNode> nodes;
    std::span<const NavigationTopologyNodeId> ids;
    [[nodiscard]] std::size_t size() const noexcept {
        return ids.empty() ? directCount : ids.size();
    }
    [[nodiscard]] Vec3 operator[](std::size_t index) const noexcept {
        return ids.empty() ? (index == 0 ? from : to)
                           : nodes[static_cast<std::size_t>(ids[index] - 1)].bounds.min;
    }
};
/// Output admission is private preparation; publish() performs only nonthrowing
/// assignments/moves after the final geometry/control guard. No foreign callbacks.
template <typename Output>
concept StationaryRouteOutput = requires(Output& output, const RoutePointView& points) {
    { output.capacity() } noexcept -> std::same_as<std::size_t>;
    { output.prepare(points) } -> std::same_as<PathStatus>;
    { output.publish() } noexcept -> std::same_as<void>;
};
class SpanOutput {
public:
    explicit SpanOutput(std::span<Vec3> output) : output_(output) {}
    std::size_t capacity() const noexcept {
        return output_.size();
    }
    PathStatus prepare(const RoutePointView& points) noexcept {
        points_ = points;
        return points.size() > capacity() ? PathStatus::budgetExceeded : PathStatus::success;
    }
    void publish() noexcept {
        for (std::size_t i = 0; i < points_.size(); ++i)
            output_[i] = points_[i];
    }

private:
    std::span<Vec3> output_;
    RoutePointView points_;
};
class OwnedOutput {
public:
    OwnedOutput(motion_detail::OwnedStationaryGroundPath& output,
                std::shared_ptr<RetainedMemoryBudget> budget)
        : output_(output), budget_(std::move(budget)) {}
    std::size_t capacity() const noexcept {
        return std::numeric_limits<std::size_t>::max();
    }
    PathStatus prepare(const RoutePointView& points) {
        if (!budget_ || points.size() > budget_->maximum() / sizeof(PathPoint))
            return PathStatus::budgetExceeded;
        auto lease = budget_->tryReserve(points.size() * sizeof(PathPoint));
        if (!lease)
            return PathStatus::budgetExceeded;
        storage_ = std::move(*lease);
        staged_.points.resize(points.size());
        for (std::size_t i = 0; i < points.size(); ++i)
            staged_.points[i].position = points[i];
        // P returned points: O(P) construction and admitted O(P) source payload.
        // No worst-case seed/node-sized caller buffer and no intermediate Vec3
        // copy. Graph/search costs remain separate; their storage retires before
        // this admission. O(V) nodes/IDs remain borrowed during this O(P) copy.
        // Publication moves O(1) owners, not P points. Allocator bookkeeping and
        // later MotionPlan adoption/reclamation have their own costs. Fresh
        // vector growth is charged as source payload, not a process-RSS bound.
        return PathStatus::success;
    }
    void publish() noexcept {
        output_.sourceStorage = std::move(storage_);
        output_.path = std::move(staged_);
    }

private:
    motion_detail::OwnedStationaryGroundPath& output_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    RetainedMemoryBudget::Reservation storage_;
    Path staged_;
};
void append(Nodes& nodes, Vec3 point, const NavigationIncrementalSettings& limits) {
    if (nodes.size() >= limits.maximumNodes
        || nodes.size() == std::numeric_limits<NavigationTopologyNodeId>::max())
        throw Refusal{PathStatus::budgetExceeded};
    nodes.push_back({static_cast<NavigationTopologyNodeId>(nodes.size() + 1), {point, point}});
}
class SeedCollector final : public motion_detail::StationarySeedSink {
public:
    SeedCollector(Geometry& geometry, Nodes& nodes, const NavigationIncrementalSettings& limits)
        : geometry_(geometry), nodes_(nodes), limits_(limits) {}
    void check() const override {
        geometry_.check();
    }
    void candidate(Vec3 point) override {
        if (point.finite() && geometry_.chord(point, point))
            append(nodes_, point, limits_);
    }

private:
    Geometry& geometry_;
    Nodes& nodes_;
    const NavigationIncrementalSettings& limits_;
};
enum class SeedPhase {
    initial,
    noRoute,
    isolatedEndpoint
};
struct SeedFamily {
    SeedPhase phase;
    motion_detail::StationarySeedPattern pattern;
};
// Immutable composition owns activation and cardinalities; algorithms only emit
// proposals under StationarySeedSink. Consumers do not branch on seed families.
constexpr std::array<SeedFamily, 3> seedFamilies{
    {{SeedPhase::initial, {motion_detail::seedStationaryCorners, 4, 0}},
     {SeedPhase::noRoute, {motion_detail::seedStationaryGapNecks, 0, 3}},
     {SeedPhase::isolatedEndpoint, {motion_detail::seedStationaryEndpointTangents, 8, 0}}}};
void emitSeeds(const NavigationStationaryGroundQuery& query,
               motion_detail::StationarySeedSink& sink,
               SeedPhase phase) {
    for (const auto& family : seedFamilies)
        if (family.phase == phase)
            family.pattern.emit(query, sink);
}
void seedNodes(const NavigationStationaryGroundQuery& query,
               Geometry& geometry,
               Nodes& nodes,
               bool includeNecks) {
    append(nodes, query.mover.position, query.routing);
    append(nodes, query.target, query.routing);
    SeedCollector sink(geometry, nodes, query.routing);
    emitSeeds(query, sink, SeedPhase::initial);
    if (includeNecks)
        emitSeeds(query, sink, SeedPhase::noRoute);
}
struct EndpointConnectivity {
    bool source{}, target{};
};
EndpointConnectivity appendArcs(const NavigationStationaryGroundQuery& query,
                                Geometry& geometry,
                                const Nodes& nodes,
                                SharedBudgetVector<NavigationPortal>& arcs,
                                std::size_t oldCount) {
    EndpointConnectivity connected;
    // V existing+new vertices, N newly added: examine exactly old/new and new/new
    // pairs in O(V+V*N) traversal/chord attempts, instead of rebuilding O(V^2) old work. With
    // oldCount=0 this preserves the historical pair order. Old nodes/arcs survive
    // under the SAME ledger and cumulative checks; no checks are refunded.
    // Endpoint flags cost O(1) per accepted pair/O(1) scratch, avoiding another
    // O(E) adjacency scan. Each chord still owns O(B) body visits and terrain
    // callbacks; vector allocation, graph capture/search and reclamation are separate.
    for (std::size_t a = 0; a < nodes.size(); ++a)
        for (std::size_t b = std::max(a + 1, oldCount); b < nodes.size(); ++b) {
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
            connected.source |= nodes[a].id == sourceNode || nodes[b].id == sourceNode;
            connected.target |= nodes[a].id == targetNode || nodes[b].id == targetNode;
        }
    return connected;
}
void connectEndpoints(const NavigationStationaryGroundQuery& query,
                      Geometry& geometry,
                      Nodes& nodes,
                      SharedBudgetVector<NavigationPortal>& arcs) {
    const auto connected = appendArcs(query, geometry, nodes, arcs, 0);
    if (connected.source && connected.target)
        return;
    const auto oldCount = nodes.size();
    SeedCollector sink(geometry, nodes, query.routing);
    emitSeeds(query, sink, SeedPhase::isolatedEndpoint);
    static_cast<void>(appendArcs(query, geometry, nodes, arcs, oldCount));
}
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult solve(const NavigationStationaryGroundQuery& query,
                                       Geometry& geometry,
                                       Output& output,
                                       bool includeNecks) {
    const auto* ledger = query.routing.memoryBudget.get();
    Nodes nodes{SharedBudgetAllocator<NavigationConnectivityNode>(ledger)};
    seedNodes(query, geometry, nodes, includeNecks);
    SharedBudgetVector<NavigationPortal> arcs{
        SharedBudgetAllocator<NavigationPortal>(query.routing.memoryBudget.get())};
    connectEndpoints(query, geometry, nodes, arcs);
    auto graph = std::allocate_shared<NavigationConnectivityGraph>(
        SharedBudgetAllocator<NavigationConnectivityGraph>(ledger));
    if (!connectivity_detail::SnapshotAccess::rebuild(
            *graph, nodes, arcs, query.routing.memoryBudget))
        return {PathStatus::invalidRequest};
    // Drop duplicate E-arc input before search capture. Publication overlap was
    // already admitted; O(E) release/allocator costs are separate from this swap.
    SharedBudgetVector<NavigationPortal>{arcs.get_allocator()}.swap(arcs);
    std::optional<NavigationIncrementalRoutes> routes;
    routes.emplace(graph, query.routing);
    const auto refreshed =
        incremental_detail::RouteExecution::refresh(*routes, targetNode, query.execution);
    if (refreshed != PathStatus::success)
        return {refreshed, 0, routes->info().expandedNodes};
    SharedBudgetVector<NavigationTopologyNodeId> ids(
        nodes.size(), 0, SharedBudgetAllocator<NavigationTopologyNodeId>(ledger));
    const auto route =
        incremental_detail::RouteExecution::writeNodes(*routes, sourceNode, ids, query.execution);
    // Retire E-arc graph/search ownership before admitting an owned P-point output.
    // O(E+V) reclamation/allocator costs are paid here, not claimed constant time.
    // Only O(V) nodes/IDs remain for the output view. Any retained backend cleanup
    // precedes the final source/control guard; no foreign work follows publication.
    routes.reset();
    graph.reset();
    if (route.info.status != PathStatus::success) {
        geometry.publication();
        return {route.info.status, 0, route.info.expandedNodes};
    }
    const RoutePointView points{{}, {}, 0, nodes, std::span(ids).first(route.written)};
    const auto status = output.prepare(points);
    geometry.publication();
    if (status != PathStatus::success)
        return {status, 0, route.info.expandedNodes};
    output.publish();
    return {PathStatus::success, route.written, route.info.expandedNodes};
}
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult propose(const NavigationStationaryGroundQuery& query,
                                         Output& output,
                                         NavigationStationaryGroundWork& work) {
    if (!valid(query, work))
        return {};
    query.routing.requireSupportedCompute();
    std::size_t consumedExpansions{};
    try {
        validateObservations(query);
        Geometry geometry(query, work);
        geometry.check();
        const auto from = query.mover.position;
        const bool same = from == query.target;
        if (query.routing.maximumNodes < (same ? 1U : 2U) || output.capacity() < (same ? 1U : 2U))
            return {PathStatus::budgetExceeded};
        // A certified direct chord needs no dense graph: O(B) body visits/O(1)
        // local storage instead of O(V^2*B) broad visits/O(V+E) graph buffers.
        // Same clearance, pair accounting, stamps and final control boundary;
        // terrain callback and allocation/retirement costs are not made O(1).
        if (geometry.chord(from, query.target)) {
            const auto status = output.prepare({from, query.target, same ? 1U : 2U, {}, {}});
            geometry.publication();
            if (status != PathStatus::success)
                return {status};
            output.publish();
            return {PathStatus::success, same ? 1U : 2U};
        }
        if (same || !geometry.chord(from, from) || !geometry.chord(query.target, query.target))
            return {PathStatus::noPath};
        const auto original = solve(query, geometry, output, false);
        if (original.status != PathStatus::noPath)
            return original;
        if (original.expandedNodes >= query.routing.maximumExpansions)
            return {PathStatus::budgetExceeded, 0, original.expandedNodes};
        consumedExpansions = original.expandedNodes;
        auto augmented = query;
        augmented.routing.maximumExpansions -= original.expandedNodes;
        // B bodies, V1<=12B+2 and V2<=12B+3*B*(B-1)/2+2 admitted vertices:
        // at most one O(B) isolated-endpoint pass per graph, then at most one
        // O(B^2) seed-pair pass and an
        // augmented dense solve. Geometry adds O(B) per seed/chord plus callbacks;
        // graph work is O((V1^2+V2^2)*B), source/output work remains separate.
        // Peak graph/search storage is sequential O(max(V1+E1,V2+E2)), capped by
        // the same user ledger/node/arc limits. No old graph survives into phase2.
        // Narrow checks and absolute controls are cumulative; the completed first
        // search is deducted from the user's expansion quota, never reset.
        // This enlarges finite coverage, not a completeness or CPU speedup claim.
        auto result = solve(augmented, geometry, output, true);
        result.expandedNodes += original.expandedNodes;
        return result;
    } catch (const Refusal& refused) {
        return {refused.status, 0, consumedExpansions};
    } catch (const std::bad_alloc&) {
        return {PathStatus::budgetExceeded, 0, consumedExpansions};
    } catch (const std::length_error&) {
        return {PathStatus::budgetExceeded, 0, consumedExpansions};
    }
}
// Saturating structural arithmetic: never wrap even for metadata-only size_t maxima.
std::size_t
addProduct(std::size_t total, std::size_t a, std::size_t b, std::size_t limit) noexcept {
    return b && a > (limit - total) / b ? limit : total + a * b;
}
} // namespace
std::size_t navigationStationaryGroundRouteCapacity(std::size_t bodies,
                                                    std::size_t maximumNodes) noexcept {
    // K registered patterns: O(K) arithmetic, O(1) storage, no body traversal,
    // allocation or callbacks. Bound the simple route by all possible vertices,
    // capped by the user quota. This avoids copying pattern cardinalities into
    // FFI/Java and avoids allocating the whole node quota for small observations.
    // Divide the even pair factor before multiplication, then saturate at the
    // quota. Overestimation is allowed; this does not prove route existence.
    std::size_t capacity = std::min(std::size_t{2}, maximumNodes);
    const auto pairs = bodies == 0 ? 0
                                   : addProduct(0,
                                                bodies % 2 ? bodies : bodies / 2,
                                                bodies % 2 ? (bodies - 1) / 2 : bodies - 1,
                                                maximumNodes);
    for (const auto& family : seedFamilies) {
        const auto pattern = family.pattern;
        capacity = addProduct(capacity, bodies, pattern.perBody, maximumNodes);
        capacity = addProduct(capacity, pairs, pattern.perPair, maximumNodes);
    }
    return capacity;
}
NavigationStationaryGroundResult
proposeNavigationStationaryGroundRoute(const NavigationStationaryGroundQuery& query,
                                       std::span<Vec3> output,
                                       NavigationStationaryGroundWork& work) {
    SpanOutput destination(output);
    return propose(query, destination, work);
}
motion_detail::OwnedStationaryGroundPath
motion_detail::proposeOwnedStationaryGroundPath(const NavigationStationaryGroundQuery& query,
                                                NavigationStationaryGroundWork& work) {
    OwnedStationaryGroundPath output;
    OwnedOutput destination(output, query.routing.memoryBudget);
    output.result = propose(query, destination, work);
    return output;
}
} // namespace rgn
