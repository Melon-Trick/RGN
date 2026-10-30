#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/guidance/deferred_visibility.h>
#include <rgn/motion/control/guidance/deferred_visibility_search.h>
#include <rgn/motion/control/guidance/execution_contract.h>
#include <rgn/motion/control/guidance/materialized_visibility.h>
#include <rgn/motion/control/guidance/owned_stationary_path.h>
#include <rgn/motion/control/guidance/stationary_preparation.h>
#include <rgn/motion/control/guidance/stationary_seeds.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <array>
#include <cmath>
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
using foundation_detail::SharedBudgetVector;
using guidance_detail::checkControl;
using guidance_detail::Geometry;
using guidance_detail::Nodes;
using guidance_detail::Refusal;
using guidance_detail::RoutePointView;
using guidance_detail::solveDeferred;
using guidance_detail::solveMaterialized;
using guidance_detail::StationaryRouteOutput;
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
           && validStationaryVisibilityPolicy(query.visibilityPolicy)
           && std::isfinite(stationarySphereMagnitude(
               stationarySphereCenter(query.target, query.mover.centerOffset)))
           && query.maximumBodies > query.obstacles.size()
           && work.pairChecks <= query.maximumPairChecks && std::isfinite(query.clearanceRadius)
           && query.clearanceRadius >= 0 && std::isfinite(query.seedDeviation)
           && query.seedDeviation >= 0
           && guidance_detail::validExecution(query.routing, query.execution);
}
void validateObservations(const NavigationStationaryGroundQuery& query) {
    checkControl(query.execution);
    for (const auto& body : query.obstacles) {
        checkControl(query.execution);
        if (!validBody(body))
            throw Refusal{PathStatus::invalidRequest};
    }
}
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
template <StationaryRouteOutput Output>
struct VisibilityPreparation {
    NavigationStationaryGroundResult (*solve)(
        const NavigationStationaryGroundQuery&, Geometry&, Output&, bool, std::size_t&);
    bool (*compatible)(const NavigationIncrementalSettings&) noexcept;
};
template <StationaryRouteOutput Output>
const VisibilityPreparation<Output>*
visibilityPreparation(StationaryVisibilityPolicy policy) noexcept {
    // One immutable selection point; consumers transport the public identity,
    // never branch on a particular visibility algorithm.
    static constexpr foundation_detail::StaticAlgorithmTable solvers{std::array{
        std::pair{StationaryVisibilityPolicy::materialized,
                  VisibilityPreparation<Output>{&solveMaterialized<Output>, nullptr}},
        std::pair{StationaryVisibilityPolicy::deferred,
                  VisibilityPreparation<Output>{&solveDeferred<Output>,
                                                &guidance_detail::supportsDeferredVisibility}}}};
    return solvers.find(policy);
}
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult solve(const NavigationStationaryGroundQuery& query,
                                       Geometry& geometry,
                                       Output& output,
                                       bool includeNecks,
                                       std::size_t& consumed) {
    return visibilityPreparation<Output>(query.visibilityPolicy)
        ->solve(query, geometry, output, includeNecks, consumed);
}
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult propose(const NavigationStationaryGroundQuery& query,
                                         Output& output,
                                         NavigationStationaryGroundWork& work) {
    if (!valid(query, work))
        return {};
    requireStationaryGroundCompute(query.visibilityPolicy, query.routing);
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
        const auto original = solve(query, geometry, output, false, consumedExpansions);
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
        auto result = solve(augmented, geometry, output, true, consumedExpansions);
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
void guidance_detail::seedStationaryNodes(const NavigationStationaryGroundQuery& query,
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
void guidance_detail::seedStationaryEndpoints(const NavigationStationaryGroundQuery& query,
                                              Geometry& geometry,
                                              Nodes& nodes) {
    SeedCollector sink(geometry, nodes, query.routing);
    emitSeeds(query, sink, SeedPhase::isolatedEndpoint);
}
bool validStationaryVisibilityPolicy(StationaryVisibilityPolicy policy) noexcept {
    return visibilityPreparation<SpanOutput>(policy) != nullptr;
}
void requireStationaryGroundCompute(StationaryVisibilityPolicy policy,
                                    const NavigationIncrementalSettings& routing) {
    const auto* selected = visibilityPreparation<SpanOutput>(policy);
    if (!selected)
        throw std::invalid_argument("unknown stationary visibility policy");
    routing.requireSupportedCompute();
    if (selected->compatible && !selected->compatible(routing))
        throw NavigationComputeNotSupported(
            "unsupported stationary visibility/compute combination");
}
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
