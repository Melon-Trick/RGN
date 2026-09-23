#pragma once
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace beyond_the_stars {
struct NavigationMapfSettings {
    std::size_t maximumAgents{configuration::defaults::pathfinding::mapf::maximumAgents};
    std::size_t maximumNodes{configuration::defaults::pathfinding::mapf::maximumNodes};
    std::size_t maximumPortals{configuration::defaults::pathfinding::mapf::maximumPortals};
    std::size_t maximumTimeSteps{configuration::defaults::pathfinding::mapf::maximumTimeSteps};
    std::size_t maximumHighLevelNodes{
        configuration::defaults::pathfinding::mapf::maximumHighLevelNodes};
    std::size_t maximumLowLevelStates{
        configuration::defaults::pathfinding::mapf::maximumLowLevelStates};
    std::size_t maximumExpansions{configuration::defaults::pathfinding::mapf::maximumExpansions};
    std::size_t maximumRetainedSteps{
        configuration::defaults::pathfinding::mapf::maximumRetainedSteps};
    double timeStepSeconds{configuration::defaults::pathfinding::mapf::timeStepSeconds};
    NavigationMapfSettings& agents(std::size_t value) noexcept {
        maximumAgents = value;
        return *this;
    }
    NavigationMapfSettings& nodes(std::size_t value) noexcept {
        maximumNodes = value;
        return *this;
    }
    NavigationMapfSettings& portals(std::size_t value) noexcept {
        maximumPortals = value;
        return *this;
    }
    NavigationMapfSettings& horizon(std::size_t value) noexcept {
        maximumTimeSteps = value;
        return *this;
    }
    NavigationMapfSettings& highLevelNodes(std::size_t value) noexcept {
        maximumHighLevelNodes = value;
        return *this;
    }
    NavigationMapfSettings& lowLevelStates(std::size_t value) noexcept {
        maximumLowLevelStates = value;
        return *this;
    }
    NavigationMapfSettings& expansions(std::size_t value) noexcept {
        maximumExpansions = value;
        return *this;
    }
    NavigationMapfSettings& retainedSteps(std::size_t value) noexcept {
        maximumRetainedSteps = value;
        return *this;
    }
    NavigationMapfSettings& timeStep(double value) noexcept {
        timeStepSeconds = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};
struct NavigationMapfAgent {
    std::uint64_t id{};
    NavigationTopologyNodeId start{};
    NavigationTopologyNodeId goal{};
    float radius{};
    float maximumSpeed{};
    NavigationMapfAgent& identity(std::uint64_t value) noexcept {
        id = value;
        return *this;
    }
    NavigationMapfAgent& endpoints(NavigationTopologyNodeId from,
                                   NavigationTopologyNodeId to) noexcept {
        start = from;
        goal = to;
        return *this;
    }
    NavigationMapfAgent& bodyRadius(float value) noexcept {
        radius = value;
        return *this;
    }
    NavigationMapfAgent& speed(float value) noexcept {
        maximumSpeed = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return id != 0 && start != 0 && goal != 0 && std::isfinite(radius) && radius >= 0
               && std::isfinite(maximumSpeed) && maximumSpeed > 0;
    }
};
struct NavigationMapfStep {
    NavigationTopologyNodeId from{}, to{};
    /// Index in the captured graph portals; maximum uint64 denotes waiting at from == to.
    std::uint64_t portalIndex{};
    double beginSeconds{}, endSeconds{};
};
struct NavigationMapfRoute {
    std::uint64_t agent{};
    double arrivalSeconds{};
    std::vector<NavigationTimedPoint> points;
    std::vector<NavigationMapfStep> steps;
};
struct NavigationMapfInfo {
    PathStatus status{PathStatus::invalidRequest};
    std::uint64_t generation{};
    std::size_t highLevelNodes{}, expandedStates{}, conflicts{};
    double sumArrivalSeconds{};
};
struct NavigationMapfResult {
    NavigationMapfInfo info;
    std::vector<NavigationMapfRoute> routes;
};
/// Bounded CBS on one coherent coarse graph. Actions follow center/exit/entry/center
/// polylines at constant speed, rounded up to whole ticks; waits cost one tick.
/// Minimizes sum of final arrival ticks within the finite horizon. Spheres hold their
/// goals until the horizon. This certifies mutual separation of these schedules only;
/// fine terrain clearance, acceleration and domain action execution need an adapter.
/// Two-agent jobs merge after repeated conflicts into exact joint A*: durations and
/// continuous collision checks are shared, expansion quotas include both searches.
/// noPath means no schedule inside this finite horizon. Quotas bound counts, not exact heap bytes.
/// Portal traversalCost/userData do not define travel time: speed and polyline length do.
/// An accepted route holds its goal through horizon*timeStepSeconds, measured from time zero.
class NavigationMapf final {
public:
    explicit NavigationMapf(std::shared_ptr<const NavigationConnectivityGraph> graph,
                            NavigationMapfSettings settings = {});
    ~NavigationMapf();
    NavigationMapf(const NavigationMapf&) = delete;
    NavigationMapf& operator=(const NavigationMapf&) = delete;
    NavigationMapf(NavigationMapf&&) = delete;
    NavigationMapf& operator=(NavigationMapf&&) = delete;
    /// Adds one uniquely identified agent before execution. False leaves this job unchanged.
    bool add(NavigationMapfAgent agent);
    /// One-shot synchronous job; zero disables the time deadline, but work quotas still apply.
    /// Only cancel() may overlap an operation. Destruction/result access must wait for execution.
    bool execute(double timeoutSeconds = 0);
    void cancel() noexcept;
    /// Null until completed. Retained result generation must be compared with the live graph.
    [[nodiscard]] const NavigationMapfResult* result() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace beyond_the_stars
