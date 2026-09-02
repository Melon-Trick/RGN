#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_query_observer.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace beyond_the_stars {

/// Severity assigned to a structured navigation log record.
enum class NavigationLogLevel {
    trace,
    debug,
    information,
    warning,
    error
};

/// Timestamped structured diagnostic message.
struct NavigationLogRecord {
    NavigationLogLevel level{NavigationLogLevel::information};
    std::chrono::steady_clock::time_point timestamp;
    std::string category;
    std::string message;
};

/// Non-throwing host logging extension point.
class INavigationLogger {
public:
    INavigationLogger() = default;
    INavigationLogger(const INavigationLogger&) = default;
    INavigationLogger& operator=(const INavigationLogger&) = default;
    INavigationLogger(INavigationLogger&&) = default;
    INavigationLogger& operator=(INavigationLogger&&) = default;
    virtual ~INavigationLogger() = default;
    virtual void write(const NavigationLogRecord& record) noexcept = 0;
};

/// Logger that intentionally discards every record.
class NavigationNullLogger final : public INavigationLogger {
public:
    void write(const NavigationLogRecord&) noexcept override {}
};

/// Search-expansion sample captured for visual debugging.
struct NavigationExpandedNode {
    VolumeId volume{};
    Int3 coordinate{};
    float accumulatedCost{};
};

/// Thread-safe bounded recorder for expanded search nodes.
class NavigationQueryDebugTrace final : public NavigationQueryObserver {
public:
    /// Retains at most @p maximumRecordedNodes before counting drops.
    explicit NavigationQueryDebugTrace(
        std::size_t maximumRecordedNodes = static_cast<std::size_t>(
            configuration::defaults::observability::debug::maximumRecordedNodes));

    void expanded(VolumeId volume, Int3 coordinate, float accumulatedCost) noexcept override;
    [[nodiscard]] std::vector<NavigationExpandedNode> nodes() const;
    [[nodiscard]] std::size_t droppedNodeCount() const noexcept;
    void clear() noexcept;

private:
    const std::size_t maximumRecordedNodes_;
    mutable std::mutex mutex_;
    std::vector<NavigationExpandedNode> nodes_;
    std::size_t droppedNodeCount_{};
};

/// Kind of engine-neutral primitive emitted in a debug frame.
enum class NavigationDebugPrimitiveKind {
    occupiedVoxel,
    pathSegment,
    corridorSample,
    expandedNode,
};

/// Minimal line/point/scalar primitive consumable by any renderer.
struct NavigationDebugPrimitive {
    NavigationDebugPrimitiveKind kind{NavigationDebugPrimitiveKind::occupiedVoxel};
    Vec3 first{};
    Vec3 second{};
    float scalar{};
};

/// Bounded visualization snapshot tied to a volume revision.
struct NavigationDebugFrame {
    std::uint64_t volumeRevision{};
    std::vector<NavigationDebugPrimitive> primitives;
    bool truncated{};
};

/// Converts navigation state into engine-neutral debug primitives.
class NavigationDebugFrameBuilder final {
public:
    /// Captures occupied cells, optional path and optional expansion trace.
    [[nodiscard]] static NavigationDebugFrame
    capture(const Volume& volume,
            const Path* path = nullptr,
            std::span<const NavigationExpandedNode> expandedNodes = {},
            std::size_t maximumPrimitives = static_cast<std::size_t>(
                configuration::defaults::observability::debug::maximumPrimitives));
};

/// Bounded diagnostic record store with optional immediate host forwarding.
class NavigationDiagnostics final {
public:
    /// Retains at most @p maximumRecords and defaults to a null logger.
    explicit NavigationDiagnostics(
        std::size_t maximumRecords = static_cast<std::size_t>(
            configuration::defaults::runtime::engine::maximumDiagnosticRecords),
        std::shared_ptr<INavigationLogger> logger = {});

    void
    log(NavigationLogLevel level, std::string_view category, std::string_view message) noexcept;
    [[nodiscard]] std::vector<NavigationLogRecord> records() const;
    void clear() noexcept;

private:
    const std::size_t maximumRecords_;
    std::shared_ptr<INavigationLogger> logger_;
    mutable std::mutex mutex_;
    std::vector<NavigationLogRecord> records_;
};

} // namespace beyond_the_stars
