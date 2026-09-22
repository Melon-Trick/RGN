#pragma once

#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>

#include <functional>
#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Stable identity assigned to a streamed surface tile.
using SurfaceTileId = std::uint64_t;

/// Lazy surface geometry and build policy for one tile.
struct SurfaceTileDescriptor {
    SurfaceTileId id{};
    Aabb bounds{};
    std::function<std::shared_ptr<const GeometryProvider>()> loader;
    SurfaceBuildSettings build{};
    std::size_t estimatedBytes{};
    NavigationResidencyHint residency{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Residency budgets and inter-tile transition policy.
struct SurfaceNavigationRuntimeSettings {
    std::size_t maximumLoadedTiles{configuration::defaults::surface::streaming::maximumLoadedTiles};
    std::size_t memoryBudgetBytes{configuration::defaults::surface::streaming::memoryBudgetBytes};
    NavigationTransitionGenerationSettings transitions{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Current residency and cumulative surface-build counters.
struct SurfaceNavigationRuntimeStats {
    std::size_t registeredTiles{};
    std::size_t loadedTiles{};
    std::size_t loadedBytes{};
    std::uint64_t loadCount{};
    std::uint64_t unloadCount{};
    std::uint64_t rebuildCount{};
    std::uint64_t failedBuildCount{};
};

/// Streamed runtime for tiled ground/surface navigation providers.
/// New admissions prefer the nearest requesting invoker, then stable tile ID; loaded tiles
/// retain unload-radius hysteresis. This is the same interest policy as Volume streaming.
/// Optional anticipation, corridor pins and cost-aware eviction share Volume's residency policy.
class SurfaceNavigationRuntime final {
public:
    /// Constructs an empty runtime with bounded residency.
    explicit SurfaceNavigationRuntime(SurfaceNavigationRuntimeSettings settings = {});
    ~SurfaceNavigationRuntime();
    SurfaceNavigationRuntime(SurfaceNavigationRuntime&&) noexcept;
    SurfaceNavigationRuntime& operator=(SurfaceNavigationRuntime&&) noexcept;
    SurfaceNavigationRuntime(const SurfaceNavigationRuntime&) = delete;
    SurfaceNavigationRuntime& operator=(const SurfaceNavigationRuntime&) = delete;

    bool registerTile(SurfaceTileDescriptor descriptor);
    bool unregisterTile(SurfaceTileId id);
    [[nodiscard]] std::optional<NavigationInvokerId>
    addInvoker(Vec3 position, float loadRadius, float unloadRadius);
    bool updateInvoker(NavigationInvoker invoker);
    bool removeInvoker(NavigationInvokerId id);
    bool configureResidency(NavigationResidencySettings settings);
    bool setResidencyHint(SurfaceTileId id, NavigationResidencyHint hint);
    bool setInvokerVelocity(NavigationInvokerId id, Vec3 velocity);
    bool update();
    bool rebuildTile(SurfaceTileId id, const GeometryProvider& geometry);
    void clear();

    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const;
    [[nodiscard]] std::optional<SurfaceProjectionResult> project(Vec3 point) const;
    [[nodiscard]] std::shared_ptr<const SurfaceNavigationProvider> tile(SurfaceTileId id) const;
    [[nodiscard]] SurfaceNavigationRuntimeStats stats() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
