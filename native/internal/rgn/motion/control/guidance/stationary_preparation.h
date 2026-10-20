#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <span>

namespace rgn::guidance_detail {
using foundation_detail::SharedBudgetVector;
/// Shared private preparation contract. Strategies borrow one immutable query,
/// one geometric oracle and an output staging port. No publication precedes the
/// final source/control guard; phase work remains charged on every exit.
/// Graph/search storage retires before output admission. Policies own only their
/// representation and search orchestration, never output or geometry semantics.
struct Refusal {
    PathStatus status;
};
/// O(1) accounting, no allocation or callbacks. Preserve completed expansions
/// on geometric, source and admission refusals; sequential budgets bound the sum.
struct SearchPhaseWork {
    explicit SearchPhaseWork(std::size_t& value) : total(value), base(value) {}
    SearchPhaseWork(const SearchPhaseWork&) = delete;
    SearchPhaseWork& operator=(const SearchPhaseWork&) = delete;
    SearchPhaseWork(SearchPhaseWork&&) = delete;
    SearchPhaseWork& operator=(SearchPhaseWork&&) = delete;
    ~SearchPhaseWork() {
        total = base + current;
    }
    std::size_t& total;
    std::size_t base, current{};
};
// Structural graph identities: seedNodes installs the two endpoints first.
constexpr NavigationTopologyNodeId sourceNode = 1, targetNode = 2;
inline void checkControl(const QueryControl& execution) {
    const auto status = query_detail::interruptionStatus(execution);
    if (status != PathStatus::success)
        throw Refusal{status};
}
inline void increment(std::size_t& value) {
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

/// Shared final admission/publication for both representations. Nodes/IDs remain
/// borrowed until publish completes; graph/search owners must already be retired.
/// For P output points this adds O(1) local storage and one output preparation,
/// final source/control guard and nonthrowing publication, with O(P) output work.
/// Oracle, allocator and reclamation costs remain separate; no work is refunded.
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult
finishStationaryPreparation(NavigationStationaryGroundResult route,
                            const Nodes& nodes,
                            std::span<const NavigationTopologyNodeId> ids,
                            Geometry& geometry,
                            Output& output) {
    if (route.status != PathStatus::success) {
        geometry.publication();
        return {route.status, 0, route.expandedNodes};
    }
    const RoutePointView points{{}, {}, 0, nodes, ids.first(route.written)};
    const auto status = output.prepare(points);
    geometry.publication();
    if (status != PathStatus::success)
        return {status, 0, route.expandedNodes};
    output.publish();
    return route;
}

// Shared seed composition is owned by stationary_ground.cpp, independent of
// graph representation. Endpoint augmentation uses the same registered family.
void seedStationaryNodes(const NavigationStationaryGroundQuery&, Geometry&, Nodes&, bool);
void seedStationaryEndpoints(const NavigationStationaryGroundQuery&, Geometry&, Nodes&);
} // namespace rgn::guidance_detail
