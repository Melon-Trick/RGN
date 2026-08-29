#pragma once

#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>
#include <beyond_the_stars/navigation/runtime/navigation_streaming_system.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

using SurfaceTileId = std::uint64_t;

struct SurfaceTileDescriptor {
    SurfaceTileId id{};
    Aabb bounds{};
    std::function<std::shared_ptr<const GeometryProvider>()> loader;
    SurfaceBuildSettings build{};
    std::size_t estimatedBytes{};

    [[nodiscard]] bool valid() const noexcept;
};

struct SurfaceNavigationRuntimeSettings {
    std::size_t maximumLoadedTiles{256};
    std::size_t memoryBudgetBytes{256U * 1024U * 1024U};
    NavigationTransitionGenerationSettings transitions{};

    [[nodiscard]] bool valid() const noexcept;
};

struct SurfaceNavigationRuntimeStats {
    std::size_t registeredTiles{};
    std::size_t loadedTiles{};
    std::size_t loadedBytes{};
    std::uint64_t loadCount{};
    std::uint64_t unloadCount{};
    std::uint64_t rebuildCount{};
    std::uint64_t failedBuildCount{};
};

class SurfaceNavigationRuntime final {
public:
    explicit SurfaceNavigationRuntime(SurfaceNavigationRuntimeSettings settings = {});
    ~SurfaceNavigationRuntime();
    SurfaceNavigationRuntime(SurfaceNavigationRuntime&&) noexcept;
    SurfaceNavigationRuntime& operator=(SurfaceNavigationRuntime&&) noexcept;
    SurfaceNavigationRuntime(const SurfaceNavigationRuntime&) = delete;
    SurfaceNavigationRuntime& operator=(const SurfaceNavigationRuntime&) = delete;

    bool registerTile(SurfaceTileDescriptor descriptor);
    bool unregisterTile(SurfaceTileId id);
    [[nodiscard]] std::optional<NavigationInvokerId> addInvoker(
        Vec3 position, float loadRadius, float unloadRadius);
    bool updateInvoker(NavigationInvoker invoker);
    bool removeInvoker(NavigationInvokerId id);
    bool update();
    bool rebuildTile(SurfaceTileId id, const GeometryProvider& geometry);
    void clear();

    [[nodiscard]] PathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& options = {}) const;
    [[nodiscard]] std::optional<SurfaceProjectionResult> project(Vec3 point) const;
    [[nodiscard]] std::shared_ptr<const SurfaceNavigationProvider> tile(
        SurfaceTileId id) const;
    [[nodiscard]] SurfaceNavigationRuntimeStats stats() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
