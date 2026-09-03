#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace beyond_the_stars {

struct GroundNavigationStream::Implementation {
    struct TileRecord {
        ground::streaming_detail::TileCoordinate coordinate;
        Aabb coreBounds{};
        Aabb buildBounds{};
        std::uint64_t geometryFingerprint{};
        std::uint64_t settingsFingerprint{};
        NavProviderId providerId{};
        std::shared_ptr<const GroundNavigationProvider> provider;
        bool detailed{};
        std::uint64_t revision{};
    };

    Implementation() = default;
    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;
    ~Implementation();

    void stopRefinement();
    void recomputeSummary();

    mutable std::mutex mutationMutex;
    MultiDomainPlanner planner;
    std::unordered_map<ground::streaming_detail::TileCoordinate,
                       TileRecord,
                       ground::streaming_detail::TileCoordinateHash>
        tiles;
    GroundField field{};
    Aabb streamBounds{};
    GroundBuildSettings detailedSettings{};
    GroundStreamingSettings streamingSettings{};
    std::jthread refinement;
    std::atomic<std::uint64_t> publishedRevision{0U};
    std::atomic<std::size_t> pendingRefinements{0U};
};

} // namespace beyond_the_stars
