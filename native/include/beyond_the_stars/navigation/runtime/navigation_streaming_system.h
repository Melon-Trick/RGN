#pragma once

#include <beyond_the_stars/navigation/events/navigation_event_stream.h>
#include <beyond_the_stars/navigation/runtime/volume_registry.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk.h>
#include <beyond_the_stars/navigation/topology/navigation_connectivity_graph.h>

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

using NavigationInvokerId = std::uint64_t;

struct NavigationChunkDescriptor {
    NavigationChunkId id{};
    Aabb bounds{};
    std::function<std::shared_ptr<NavigationChunk>()> loader;
    std::size_t estimatedBytes{};

    [[nodiscard]] bool valid() const noexcept {
        return id != 0 && bounds.valid() && static_cast<bool>(loader);
    }
};

struct NavigationInvoker {
    NavigationInvokerId id{};
    Vec3 position{};
    float loadRadius{};
    float unloadRadius{};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationStreamingSettings {
    std::size_t maximumLoadedChunks{256};
    std::size_t memoryBudgetBytes{512U * 1024U * 1024U};
    float maximumConnectionGap{};

    [[nodiscard]] bool valid() const noexcept {
        return maximumLoadedChunks > 0 && memoryBudgetBytes > 0
               && std::isfinite(maximumConnectionGap) && maximumConnectionGap >= 0.0F;
    }
};

struct NavigationStreamingStats {
    std::size_t registeredChunks{};
    std::size_t loadedChunks{};
    std::size_t loadedVolumes{};
    std::size_t estimatedLoadedBytes{};
    std::uint64_t loadCount{};
    std::uint64_t unloadCount{};
    std::uint64_t failedLoadCount{};
};

class NavigationStreamingSystem final {
public:
    explicit NavigationStreamingSystem(NavigationStreamingSettings settings = {},
                                       std::shared_ptr<NavigationEventSink> events = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool registerChunk(NavigationChunkDescriptor descriptor);
    [[nodiscard]] bool unregisterChunk(NavigationChunkId id);
    [[nodiscard]] std::optional<NavigationInvokerId>
    addInvoker(Vec3 position, float loadRadius, float unloadRadius);
    bool updateInvoker(NavigationInvoker invoker);
    bool removeInvoker(NavigationInvokerId id);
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

    [[nodiscard]] bool publishLoadedWorldLocked(std::span<const NavigationChunkId> excluded,
                                                std::shared_ptr<NavigationChunk> addition = {});
    void rebuildConnectivityLocked();

    NavigationStreamingSettings settings_;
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
