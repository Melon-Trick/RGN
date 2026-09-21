#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstdint>
#include <optional>
#include <utility>

namespace beyond_the_stars::streaming_detail {

struct ResidencyCandidate {
    std::uint64_t id{};
    float distance{};

    [[nodiscard]] auto priority() const noexcept {
        return std::pair{distance, id};
    }
};

/// Only an invoker requesting this terrain contributes to its admission priority.
/// Loaded terrain retains the wider unload radius; equal distances use stable terrain IDs.
[[nodiscard]] std::optional<float>
residencyDistance(const Aabb& bounds, const auto& invokers, bool loaded) {
    std::optional<float> nearest;
    for (const auto& [id, invoker] : invokers) {
        static_cast<void>(id);
        const float separation = distance(invoker.position, bounds.closestPoint(invoker.position));
        const float radius = loaded ? invoker.unloadRadius : invoker.loadRadius;
        if (separation <= radius && (!nearest || separation < *nearest))
            nearest = separation;
    }
    return nearest;
}

} // namespace beyond_the_stars::streaming_detail
