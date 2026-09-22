#pragma once

#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <tuple>
#include <vector>

namespace beyond_the_stars::streaming_detail {

struct ResidencyCandidate {
    std::uint64_t id{};
    std::size_t bytes{};
    double score{};
    bool predicted{}, pinned{};

    [[nodiscard]] auto priority() const noexcept {
        return std::tuple{!pinned, predicted, score, id};
    }
};

/// Conservative swept-box interest covers intermediate terrain as well as the predicted endpoint.
inline double predictedDistance(const Aabb& bounds, Vec3 position, Vec3 velocity, float seconds) {
    const auto gap = [seconds](float lo, float hi, float p, float v) {
        const double end =
            static_cast<double>(p) + static_cast<double>(v) * static_cast<double>(seconds);
        return std::max({static_cast<double>(lo) - std::max(static_cast<double>(p), end),
                         std::min(static_cast<double>(p), end) - static_cast<double>(hi),
                         0.0});
    };
    return std::hypot(gap(bounds.min.x, bounds.max.x, position.x, velocity.x),
                      gap(bounds.min.y, bounds.max.y, position.y, velocity.y),
                      gap(bounds.min.z, bounds.max.z, position.z, velocity.z));
}

inline std::optional<ResidencyCandidate>
residencyCandidate(const Aabb& bounds,
                   const auto& invokers,
                   bool loaded,
                   std::uint64_t id,
                   std::size_t bytes,
                   const NavigationResidencySettings& settings,
                   const NavigationResidencyHint& hint) {
    std::optional<ResidencyCandidate> best;
    if (hint.pinned)
        best = ResidencyCandidate{id, bytes, 0, false, true};
    for (const auto& [invokerId, invoker] : invokers) {
        static_cast<void>(invokerId);
        const double radius =
            static_cast<double>(loaded ? invoker.unloadRadius : invoker.loadRadius);
        const double separation = predictedDistance(bounds, invoker.position, {}, 0);
        const bool predicted = separation > radius;
        const double reach =
            predicted && settings.predictionSeconds > 0
                ? predictedDistance(
                      bounds, invoker.position, invoker.velocity, settings.predictionSeconds)
                : separation;
        if (reach > radius)
            continue;
        const double score = separation
                             - (loaded ? static_cast<double>(settings.retentionDistance)
                                             + static_cast<double>(hint.rebuildCostMs)
                                                   * static_cast<double>(settings.rebuildCostWeight)
                                       : 0.0);
        ResidencyCandidate candidate{id, bytes, score, predicted, hint.pinned};
        if (!best || candidate.priority() < best->priority())
            best = candidate;
    }
    return best;
}

/// Commit victims only after the replacement has loaded and can be published successfully.
inline std::optional<std::vector<std::uint64_t>>
residencyVictims(std::span<const ResidencyCandidate> residents,
                 const ResidencyCandidate& incoming,
                 std::size_t residentBytes,
                 std::size_t maximumCount,
                 std::size_t maximumBytes,
                 bool allowEviction) {
    if (incoming.bytes > maximumBytes)
        return {};
    std::size_t bytes = residentBytes;
    std::size_t count = residents.size();
    const auto fits = [&] {
        return count < maximumCount && incoming.bytes <= maximumBytes - bytes;
    };
    std::vector<std::uint64_t> victims;
    if (fits())
        return victims;
    if (!allowEviction)
        return {};
    std::vector<ResidencyCandidate> ordered(residents.begin(), residents.end());
    std::ranges::sort(ordered,
                      [](const auto& a, const auto& b) { return a.priority() > b.priority(); });
    for (const auto& resident : ordered) {
        if (resident.pinned || !(incoming.priority() < resident.priority()))
            continue;
        victims.push_back(resident.id);
        bytes -= resident.bytes;
        --count;
        if (fits())
            return victims;
    }
    return {};
}

} // namespace beyond_the_stars::streaming_detail
