#pragma once

#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Query-time selection and caching policy attached to one Engine region.
///
/// Overlapping providers form a spatial LOD stack. Agent radius gates incompatible levels and the
/// cost scale deterministically prefers the most appropriate remaining level.
struct NavigationRegionPolicy {
    float minimumAgentRadius{};
    float maximumAgentRadius{std::numeric_limits<float>::infinity()};
    float traversalCostScale{1.0F};
    std::uint32_t detailLevel{};
    std::size_t maximumCachedPaths{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Aggregate exact-query cache counters across managed Engine regions.
struct NavigationEngineCacheStats {
    std::size_t entries{};
    std::uint64_t hits{};
    std::uint64_t misses{};
    std::uint64_t evictions{};
    std::uint64_t invalidations{};
    /// Retained entry and dynamic-buffer capacity, excluding allocator metadata.
    std::size_t retainedBytes{};
};

/// Lifecycle of an Engine-owned asynchronous operation.
enum class NavigationEngineRequestState {
    invalid,
    queued,
    running,
    succeeded,
    failed,
    cancelled,
};

namespace engine_detail {
class AsyncRequestState;
}

/// Copyable observer and cancellation token for one native Engine request.
class NavigationEngineRequest final {
public:
    NavigationEngineRequest() = default;

    [[nodiscard]] std::uint64_t id() const noexcept;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationEngineRequestState state() const noexcept;
    [[nodiscard]] bool ready() const noexcept;
    bool cancel() const noexcept;
    [[nodiscard]] bool waitFor(std::chrono::milliseconds timeout) const;
    [[nodiscard]] std::optional<NavigationStartResult> result() const;

private:
    friend class NavigationEngine;
    explicit NavigationEngineRequest(std::shared_ptr<engine_detail::AsyncRequestState> state);
    std::shared_ptr<engine_detail::AsyncRequestState> state_;
};

/// Promotion policy for moving obstacles that should become temporary navigation geometry.
struct NavigationTemporaryObstacleSettings {
    float stationarySpeedThreshold{
        configuration::defaults::runtime::engine::stationaryObstacleSpeed};
    float stationarySeconds{configuration::defaults::runtime::engine::stationaryObstacleSeconds};
    /// Expands generated boxes, region selection and dirty bounds on insertion/movement/removal.
    float geometryPadding{configuration::defaults::runtime::engine::temporaryObstaclePadding};

    [[nodiscard]] bool valid() const noexcept;
};

using NavigationTemporaryObstacleId = std::uint64_t;

/// One host observation. A stable obstacle is promoted; movement removes it again.
struct NavigationTemporaryObstacleObservation {
    NavigationTemporaryObstacleId id{};
    Aabb bounds{};
    float speed{};
    float deltaSeconds{};
    bool enabled{true};

    [[nodiscard]] bool valid() const noexcept;
};

/// Observable state of one temporary obstacle.
enum class NavigationTemporaryObstacleState {
    absent,
    observing,
    integrated,
};

/// Unified scheduler/cache counters exposed for tuning and flamegraph correlation.
struct NavigationEngineRuntimeStats {
    std::size_t queuedJobs{};
    std::size_t runningJobs{};
    std::uint64_t submittedJobs{};
    std::uint64_t completedJobs{};
    std::uint64_t cancelledJobs{};
    std::uint64_t automaticRepaths{};
    std::uint64_t localInvalidations{};
    NavigationEngineCacheStats cache;
    /// Cache + Engine Ground sources + admitted baked meshes/query pools, including old
    /// generations. Also includes owned MotionPlan/curve arrays and deduplicated corridor
    /// snapshots, retained multi-domain graph/index/checkpoint storage and live query metadata.
    /// Excludes constraint implementations, stream
    /// graphs, nested query paths/results, provider/build/fitting scratch and allocator metadata.
    std::size_t retainedPayloadBytes{};
};

} // namespace beyond_the_stars
