#pragma once

#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {

/// Stable identity assigned to a streaming interest source.
using NavigationInvokerId = std::uint64_t;

/// Lazy-load registration for one world chunk.
struct NavigationChunkDescriptor {
    NavigationChunkId id{};
    Aabb bounds{};
    std::function<std::shared_ptr<NavigationChunk>()> loader;
    std::size_t estimatedBytes{};
    NavigationResidencyHint residency{};

    [[nodiscard]] bool valid() const noexcept {
        return id != 0 && bounds.valid() && static_cast<bool>(loader) && residency.valid();
    }
};

/// Moving point of interest controlling chunk residency.
struct NavigationInvoker {
    NavigationInvokerId id{};
    Vec3 position{};
    float loadRadius{};
    float unloadRadius{};
    Vec3 velocity{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Hard residency and memory budgets for streaming.
struct NavigationStreamingSettings {
    std::size_t maximumLoadedChunks{
        static_cast<std::size_t>(configuration::defaults::volume::streaming::maximumLoadedChunks)};
    std::size_t memoryBudgetBytes{
        static_cast<std::size_t>(configuration::defaults::volume::streaming::memoryBudgetBytes)};
    float maximumConnectionGap{configuration::defaults::volume::streaming::maximumConnectionGap};

    [[nodiscard]] bool valid() const noexcept {
        return maximumLoadedChunks > 0 && memoryBudgetBytes > 0
               && std::isfinite(maximumConnectionGap) && maximumConnectionGap >= 0.0F;
    }
};

/// Residency counters and cumulative load diagnostics.
struct NavigationStreamingStats {
    std::size_t registeredChunks{};
    std::size_t loadedChunks{};
    std::size_t loadedVolumes{};
    std::size_t estimatedLoadedBytes{};
    std::uint64_t loadCount{};
    std::uint64_t unloadCount{};
    std::uint64_t failedLoadCount{};
};

/// Budgeted invoker-driven chunk loader with atomic world publication.
///
/// New admissions prefer the nearest requesting invoker, then stable chunk ID. Existing chunks
/// retain unload-radius hysteresis. Failed loads do not reserve count or byte quota.
/// configureResidency opts into velocity prediction and pressure eviction; hints pin corridor
/// chunks and weight known rebuild costs. Pinning cannot bypass residency limits.
/// Loader callbacks may perform I/O. update() serializes load/unload transactions and publishes
/// either a complete new VolumeRegistry generation or leaves the previous world untouched.
class NavigationStreamingSystem final {
public:
    /// Constructs a streaming world with optional lifecycle event publication.
    explicit NavigationStreamingSystem(NavigationStreamingSettings settings = {},
                                       std::shared_ptr<NavigationEventSink> events = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool registerChunk(NavigationChunkDescriptor descriptor);
    [[nodiscard]] bool unregisterChunk(NavigationChunkId id);
    [[nodiscard]] std::optional<NavigationInvokerId>
    addInvoker(Vec3 position, float loadRadius, float unloadRadius);
    bool updateInvoker(NavigationInvoker invoker);
    bool removeInvoker(NavigationInvokerId id);
    bool configureResidency(NavigationResidencySettings settings);
    bool setResidencyHint(NavigationChunkId id, NavigationResidencyHint hint);
    bool setInvokerVelocity(NavigationInvokerId id, Vec3 velocity);
    [[nodiscard]] bool update();
    void clear();

    [[nodiscard]] bool loaded(NavigationChunkId id) const;
    [[nodiscard]] std::vector<NavigationChunkId> loadedChunkIds() const;
    [[nodiscard]] NavigationStreamingStats stats() const;
    [[nodiscard]] const VolumeRegistry& registry() const noexcept {
        return registry_;
    }
    [[nodiscard]] NavigationRoute routeRegisteredChunks(Vec3 start, Vec3 goal) const;

private:
    struct LoadedChunk {
        std::shared_ptr<NavigationChunk> chunk;
        std::size_t estimatedBytes{};
    };

    [[nodiscard]] bool publishLoadedWorldLocked(std::span<const NavigationChunkId> excluded);
    void rebuildConnectivityLocked();

    NavigationStreamingSettings settings_;
    NavigationResidencySettings residency_;
    mutable std::mutex operationMutex_;
    mutable std::shared_mutex mutex_;
    std::unordered_map<NavigationChunkId, NavigationChunkDescriptor> descriptors_;
    std::unordered_map<NavigationInvokerId, NavigationInvoker> invokers_;
    std::unordered_map<NavigationChunkId, LoadedChunk> loaded_;
    VolumeRegistry registry_;
    NavigationConnectivityGraph registeredChunkGraph_;
    std::shared_ptr<NavigationEventSink> events_;
    NavigationInvokerId nextInvokerId_{1};
    std::uint64_t loadCount_{};
    std::uint64_t unloadCount_{};
    std::uint64_t failedLoadCount_{};
};

} // namespace beyond_the_stars
