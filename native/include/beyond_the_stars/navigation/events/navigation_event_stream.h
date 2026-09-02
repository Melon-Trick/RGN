#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace beyond_the_stars {

/// Lifecycle phase of an asynchronous path query.
enum class NavigationQueryEventPhase {
    submitted,
    started,
    finished,
    rejected,
};

/// Query identity, phase and optional terminal path status.
struct NavigationQueryEvent {
    std::uint64_t query{};
    NavigationQueryEventPhase phase{NavigationQueryEventPhase::submitted};
    std::optional<PathStatus> status;
};

/// Lifecycle phase of a streamable navigation chunk.
enum class NavigationChunkEventPhase {
    registered,
    unregistered,
    loaded,
    unloaded,
    loadFailed,
};

/// Chunk lifecycle notification and published volume count.
struct NavigationChunkEvent {
    NavigationChunkId chunk{};
    NavigationChunkEventPhase phase{NavigationChunkEventPhase::registered};
    std::size_t volumeCount{};
};

/// Registry family that emitted a lifecycle event.
enum class NavigationRegistryKind {
    planner,
    cost,
    constraint,
    heuristic,
    provider,
};

/// Mutation performed on a plugin registry.
enum class NavigationRegistryEventPhase {
    registered,
    unregistered,
    cleared,
};

/// Registry lifecycle notification with packed handle identity.
struct NavigationRegistryEvent {
    NavigationRegistryKind registry{NavigationRegistryKind::planner};
    NavigationRegistryEventPhase phase{NavigationRegistryEventPhase::registered};
    std::uint64_t handle{};
};

/// Closed set of core navigation event payloads.
using NavigationEventPayload =
    std::variant<NavigationQueryEvent, NavigationChunkEvent, NavigationRegistryEvent>;

/// Globally ordered, timestamped event envelope.
struct NavigationEvent {
    std::uint64_t sequence{};
    std::chrono::steady_clock::time_point timestamp;
    NavigationEventPayload payload;
};

/// Non-throwing event publication extension point.
class NavigationEventSink {
public:
    NavigationEventSink() = default;
    NavigationEventSink(const NavigationEventSink&) = default;
    NavigationEventSink& operator=(const NavigationEventSink&) = default;
    NavigationEventSink(NavigationEventSink&&) = default;
    NavigationEventSink& operator=(NavigationEventSink&&) = default;
    virtual ~NavigationEventSink() = default;
    /// Publishes @p payload; implementations must not throw into navigation code.
    virtual void emit(NavigationEventPayload payload) noexcept = 0;
};

/// Current occupancy and cumulative loss counters for a bounded stream.
struct NavigationEventStreamStats {
    std::size_t buffered{};
    std::uint64_t published{};
    std::uint64_t dropped{};
};

/// Thread-safe bounded in-memory event stream for polling integrations.
class NavigationEventStream final : public NavigationEventSink {
public:
    /// Creates a stream retaining at most @p maximumBufferedEvents.
    explicit NavigationEventStream(std::size_t maximumBufferedEvents = 4'096);
    ~NavigationEventStream() override;
    NavigationEventStream(NavigationEventStream&&) noexcept;
    NavigationEventStream& operator=(NavigationEventStream&&) noexcept;
    NavigationEventStream(const NavigationEventStream&) = delete;
    NavigationEventStream& operator=(const NavigationEventStream&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    void emit(NavigationEventPayload payload) noexcept override;
    [[nodiscard]] std::vector<NavigationEvent>
    drain(std::size_t maximumEvents = static_cast<std::size_t>(-1));
    [[nodiscard]] NavigationEventStreamStats stats() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
