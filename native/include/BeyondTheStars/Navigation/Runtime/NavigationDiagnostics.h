#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace beyond_the_stars {

enum class NavigationLogLevel { trace, debug, information, warning, error };

struct NavigationLogRecord {
    NavigationLogLevel level{NavigationLogLevel::information};
    std::chrono::steady_clock::time_point timestamp{};
    std::string category;
    std::string message;
};

class INavigationLogger {
public:
    virtual ~INavigationLogger() = default;
    virtual void write(const NavigationLogRecord& record) noexcept = 0;
};

class NavigationNullLogger final : public INavigationLogger {
public:
    void write(const NavigationLogRecord&) noexcept override {}
};

struct NavigationExpandedNode {
    VolumeId volume{};
    Int3 coordinate{};
    float accumulatedCost{};
};

class NavigationQueryObserver {
public:
    virtual ~NavigationQueryObserver() = default;
    virtual void expanded(
        VolumeId volume, Int3 coordinate, float accumulatedCost) noexcept = 0;
};

class NavigationQueryDebugTrace final : public NavigationQueryObserver {
public:
    explicit NavigationQueryDebugTrace(std::size_t maximumRecordedNodes = 100'000);

    void expanded(
        VolumeId volume, Int3 coordinate,
        float accumulatedCost) noexcept override;
    [[nodiscard]] std::vector<NavigationExpandedNode> nodes() const;
    [[nodiscard]] std::size_t droppedNodeCount() const noexcept;
    void clear() noexcept;

private:
    const std::size_t maximumRecordedNodes_;
    mutable std::mutex mutex_;
    std::vector<NavigationExpandedNode> nodes_;
    std::size_t droppedNodeCount_{};
};

enum class NavigationDebugPrimitiveKind {
    occupiedVoxel,
    pathSegment,
    corridorSample,
    expandedNode,
};

struct NavigationDebugPrimitive {
    NavigationDebugPrimitiveKind kind{NavigationDebugPrimitiveKind::occupiedVoxel};
    Vec3 first{};
    Vec3 second{};
    float scalar{};
};

struct NavigationDebugFrame {
    std::uint64_t volumeRevision{};
    std::vector<NavigationDebugPrimitive> primitives;
    bool truncated{};
};

class NavigationDebugFrameBuilder final {
public:
    [[nodiscard]] static NavigationDebugFrame capture(
        const Volume& volume, const Path* path = nullptr,
        std::span<const NavigationExpandedNode> expandedNodes = {},
        std::size_t maximumPrimitives = 250'000);
};

class NavigationDiagnostics final {
public:
    explicit NavigationDiagnostics(
        std::size_t maximumRecords = 4'096,
        std::shared_ptr<INavigationLogger> logger = {});

    void log(NavigationLogLevel level, std::string_view category,
             std::string_view message) noexcept;
    [[nodiscard]] std::vector<NavigationLogRecord> records() const;
    void clear() noexcept;

private:
    const std::size_t maximumRecords_;
    std::shared_ptr<INavigationLogger> logger_;
    mutable std::mutex mutex_;
    std::vector<NavigationLogRecord> records_;
};

} // namespace beyond_the_stars
