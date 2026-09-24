#pragma once

#include <beyond_the_stars/engine/agents/navigation_observation_settings.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <chrono>
#include <cstddef>

namespace beyond_the_stars {

/// Physical footprint used by high-level navigation builds and agents.
struct NavigationBody {
    float radius{configuration::defaults::engine::body::radius};
    float height{configuration::defaults::engine::body::height};

    [[nodiscard]] bool valid() const noexcept;
};

/// Host-independent motion limits for a high-level navigation agent.
struct NavigationMotionLimits {
    float maximumSpeed{configuration::defaults::engine::motion::maximumSpeed};
    float maximumAcceleration{configuration::defaults::engine::motion::maximumAcceleration};
    float maximumDeceleration{configuration::defaults::engine::motion::maximumDeceleration};
    float maximumJerk{configuration::defaults::engine::motion::maximumJerk};
    float maximumTurnRateRadians{math::tau};
    bool moveOnlyInFacingDirection{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Capabilities used to generate ordinary steps, jumps and controlled falls.
struct NavigationTraversalCapabilities {
    float maximumClimb{configuration::defaults::engine::traversal::maximumClimb};
    float maximumJumpRise{configuration::defaults::engine::traversal::maximumJumpRise};
    float maximumJumpDistance{configuration::defaults::engine::traversal::maximumJumpDistance};
    float maximumFallDistance{configuration::defaults::engine::traversal::maximumFallDistance};
    std::size_t maximumGeneratedLinks{static_cast<std::size_t>(
        configuration::defaults::engine::traversal::maximumGeneratedLinks)};

    [[nodiscard]] bool valid() const noexcept;
};

/// Complete ergonomic agent preset. Integrations needing custom policy may use NavigationService.
struct NavigationAgentSettings {
    NavigationBody body;
    NavigationMotionLimits motion;
    NavigationDomainSet domains{navigation_domains::ground};
    NavigationActionSet actions;
    MovementControllerSettings tracking;
    NavigationObservationSettings observation;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationAgentProfile profile() const;
};

/// Explicit pathfinding and multi-provider policy for one navigation request.
struct NavigationRequestSettings {
    QueryOptions pathfinding;
    MultiDomainSettings routing;
    int priority{};

    [[nodiscard]] bool valid() const noexcept {
        return pathfinding.valid() && routing.valid();
    }
};

#if defined(BEYONDTHESTARS_HAS_GROUND)
/// Product-oriented ground build preset with automatic step, jump and fall links enabled.
struct NavigationGroundSettings {
    NavigationBody body;
    NavigationTraversalCapabilities traversal;
    float cellSize{configuration::defaults::engine::ground::cellSize};
    float cellHeight{configuration::defaults::engine::ground::cellHeight};
    float maximumWalkableSlopeDegrees{
        configuration::defaults::engine::ground::maximumWalkableSlopeDegrees};
    GroundRegionPartitioning regionPartitioning{GroundRegionPartitioning::watershed};
    std::size_t maximumTriangles{
        static_cast<std::size_t>(configuration::defaults::engine::ground::maximumTriangles)};
    std::size_t maximumCellCount{
        static_cast<std::size_t>(configuration::defaults::engine::ground::maximumCellCount)};
    std::size_t maximumPathPolygons{
        static_cast<std::size_t>(configuration::defaults::engine::ground::maximumPathPolygons)};
    std::size_t maximumStraightPathPoints{static_cast<std::size_t>(
        configuration::defaults::engine::ground::maximumStraightPathPoints)};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] GroundBuildSettings buildSettings() const;
};

/// One overlapping Ground LOD. Lower traversalCostScale wins when multiple compatible levels
/// cover the same route; radius bounds select levels appropriate for each agent class.
struct NavigationGroundLodLevel {
    GroundBuildSettings ground{NavigationGroundSettings{}.buildSettings()};
    GroundStreamingSettings streaming;
    NavigationRegionPolicy region;

    [[nodiscard]] bool valid() const noexcept {
        return ground.valid() && streaming.valid() && region.valid();
    }
};
#endif

/// Composition-root policy. Defaults connect touching providers of the same domain only.
struct NavigationEngineSettings {
    NavigationTransitionGenerationSettings automaticTransitions;
    std::size_t maximumDiagnosticRecords{
        configuration::defaults::runtime::engine::maximumDiagnosticRecords};
    /// Scheduler workers and per-call formation query concurrency (including its caller).
    /// A synchronous formation uses scoped workers, independent of queued Engine maintenance.
    std::size_t workerCount{configuration::defaults::runtime::scheduler::workerCount};
    std::size_t maximumQueuedJobs{
        configuration::defaults::runtime::scheduler::maximumQueuedQueries};
    std::size_t maximumCachedPaths{configuration::defaults::runtime::engine::maximumCachedPaths};
    /// Retained path-cache payload shared by all Engine regions, not process RSS; zero disables
    /// caching.
    std::size_t maximumCachedPathBytes{
        configuration::defaults::runtime::engine::maximumCachedPathBytes};
    /// Shared admission for caches, Engine Ground sources, baked meshes/query pools and owned
    /// MotionPlan/curve arrays, deduplicated corridors, action executions and registered link
    /// rails, World projection scratch, and multi-domain plus Surface and SVO fine/coarse
    /// search/reconstruction scratch (admitted before allocation, including capacity-growth
    /// overlap), registry/graph index, obstacle observation nodes/buckets, occlusion owner
    /// vectors/objects, replacement-entry scratch, deferred removal nodes/control blocks and
    /// voxel sets (including buckets), and checkpoint containers. Excludes Volume publication
    /// scratch, constraint
    /// implementations, owner/control-block overhead, generation-report/export buffers, nested
    /// query paths/results, clearance caches, other provider/build/fitting scratch and allocator
    /// metadata; not a process cap. Ground admission occurs before publication, not before build.
    /// Zero disables cache retention and rejects region registrations, Ground builds/captures,
    /// links and MotionPlans. Construction may itself throw std::bad_alloc when the platform's
    /// empty containers require storage; zero does not guarantee a constructible empty Engine.
    std::size_t maximumRetainedBytes{
        configuration::defaults::runtime::engine::maximumRetainedBytes};
    int localRebuildPriority{configuration::defaults::runtime::engine::localRebuildPriority};
    int nearAgentPriorityBoost{configuration::defaults::runtime::engine::nearAgentPriorityBoost};
    float nearAgentDistance{configuration::defaults::runtime::engine::nearAgentDistance};
    NavigationTemporaryObstacleSettings temporaryObstacles;

    NavigationEngineSettings() = default;
    NavigationEngineSettings& workers(std::size_t count) noexcept {
        workerCount = count;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars
