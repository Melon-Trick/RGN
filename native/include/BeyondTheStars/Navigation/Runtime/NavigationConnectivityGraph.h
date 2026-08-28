#pragma once

#include <BeyondTheStars/Navigation/NavigationTypes.h>

#include <cstdint>
#include <shared_mutex>
#include <span>
#include <vector>

namespace beyond_the_stars {

using NavigationChunkId = std::uint64_t;

struct NavigationConnectivityNode {
    NavigationChunkId chunk{};
    Aabb bounds{};
    std::vector<NavigationChunkId> neighbours;
};

struct NavigationChunkRoute {
    std::vector<NavigationChunkId> chunks;
    float estimatedCost{};
    std::uint64_t graphGeneration{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return !chunks.empty();
    }
};

class NavigationConnectivityGraph final {
public:
    [[nodiscard]] bool rebuild(
        std::span<const NavigationConnectivityNode> nodes,
        float maximumConnectionGap = 0.0F);
    void clear();

    [[nodiscard]] NavigationChunkRoute route(Vec3 start, Vec3 goal) const;
    [[nodiscard]] std::vector<NavigationConnectivityNode> nodes() const;
    [[nodiscard]] std::uint64_t generation() const noexcept;

private:
    mutable std::shared_mutex mutex_;
    std::vector<NavigationConnectivityNode> nodes_;
    std::uint64_t generation_{1};
};

} // namespace beyond_the_stars
