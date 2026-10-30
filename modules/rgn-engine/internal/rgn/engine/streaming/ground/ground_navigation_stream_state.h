#pragma once

#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <vector>

namespace rgn {

struct GroundNavigationStream::Implementation {
    struct QueryDebug {
        Vec3 start{};
        Vec3 goal{};
        Vec3 projectedStart{};
        Vec3 projectedGoal{};
        PathStatus status{PathStatus::invalidRequest};
        std::vector<Vec3> pathPoints;
        bool hasProjectedStart{};
        bool hasProjectedGoal{};
        bool captured{};
    };

    struct TileRecord {
        engine::ground_streaming_detail::TileCoordinate coordinate;
        Aabb coreBounds{};
        std::uint64_t geometryFingerprint{};
        std::uint64_t settingsFingerprint{};
        NavProviderId providerId{};
        std::shared_ptr<const GroundNavigationProvider> provider;
        bool detailed{};
        std::uint64_t revision{};
    };

    using TileMap = std::unordered_map<engine::ground_streaming_detail::TileCoordinate,
                                       TileRecord,
                                       engine::ground_streaming_detail::TileCoordinateHash>;

    struct RefinementInput {
        engine::ground_streaming_detail::TileInput tile;
        std::uint64_t settingsFingerprint{};
        std::uint64_t revision{};
    };

    Implementation() = default;
    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;
    ~Implementation();

    void stopRefinement();
    void startRefinement(std::vector<RefinementInput> refinements,
                         const GroundBuildSettings& settings,
                         bool asynchronous);
    void recomputeSummary();
    /// Called under the stream's mutation lock and its planner transaction.
    [[nodiscard]] std::vector<NavTransitionId> rebuildPortals(const TileMap& candidates,
                                                              const GroundBuildSettings& settings);

    std::shared_ptr<RetainedMemoryBudget> retainedBudget;
    mutable std::mutex synchronizationMutex;
    mutable std::mutex mutationMutex;
    mutable std::mutex queryMutex;
    MultiDomainPlanner planner;
    TileMap tiles;
    GroundField field{};
    std::size_t activeTileCount{};
    std::size_t coarseTileCount{};
    Aabb streamBounds{};
    GroundBuildSettings detailedSettings{};
    GroundStreamingSettings streamingSettings{};
    // Read under synchronizationMutex; first write is part of successful graph publication.
    std::optional<engine::ground_streaming_detail::RasterFrame> rasterFrame;
    std::jthread refinement;
    std::atomic<std::uint64_t> publishedRevision{0U};
    std::atomic<std::size_t> pendingRefinements{0U};
    std::atomic<GroundStreamingStatus> refinementStatus{GroundStreamingStatus::success};
    std::vector<NavTransitionId> portalTransitions;
    QueryDebug lastQuery{};
};

} // namespace rgn
