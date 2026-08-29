#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace beyond_the_stars {

enum class NavigationQueryEventPhase {
    submitted,
    started,
    finished,
    rejected,
};

struct NavigationQueryEvent {
    std::uint64_t query{};
    NavigationQueryEventPhase phase{NavigationQueryEventPhase::submitted};
    std::optional<PathStatus> status;
};

enum class NavigationChunkEventPhase {
    registered,
    unregistered,
    loaded,
    unloaded,
    loadFailed,
};

struct NavigationChunkEvent {
    NavigationChunkId chunk{};
    NavigationChunkEventPhase phase{NavigationChunkEventPhase::registered};
    std::size_t volumeCount{};
};

enum class NavigationRegistryKind {
    planner,
    cost,
    constraint,
    heuristic,
    provider,
};

enum class NavigationRegistryEventPhase {
    registered,
    unregistered,
    cleared,
};

struct NavigationRegistryEvent {
    NavigationRegistryKind registry{NavigationRegistryKind::planner};
    NavigationRegistryEventPhase phase{
        NavigationRegistryEventPhase::registered};
    std::uint64_t handle{};
};

using NavigationEventPayload = std::variant<
    NavigationQueryEvent, NavigationChunkEvent, NavigationRegistryEvent>;

struct NavigationEvent {
    std::uint64_t sequence{};
    std::chrono::steady_clock::time_point timestamp{};
    NavigationEventPayload payload;
};

class NavigationEventSink {
public:
    virtual ~NavigationEventSink() = default;
    virtual void emit(NavigationEventPayload payload) noexcept = 0;
};

struct NavigationEventStreamStats {
    std::size_t buffered{};
    std::uint64_t published{};
    std::uint64_t dropped{};
};

class NavigationEventStream final : public NavigationEventSink {
public:
    explicit NavigationEventStream(
        std::size_t maximumBufferedEvents = 4'096);
    ~NavigationEventStream();
    NavigationEventStream(NavigationEventStream&&) noexcept;
    NavigationEventStream& operator=(NavigationEventStream&&) noexcept;
    NavigationEventStream(const NavigationEventStream&) = delete;
    NavigationEventStream& operator=(const NavigationEventStream&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    void emit(NavigationEventPayload payload) noexcept override;
    [[nodiscard]] std::vector<NavigationEvent> drain(
        std::size_t maximumEvents = static_cast<std::size_t>(-1));
    [[nodiscard]] NavigationEventStreamStats stats() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
