#pragma once

#include <beyond_the_stars/navigation/events/navigation_event_stream.h>

#include <cstdint>
#include <memory>

namespace beyond_the_stars::registry_detail {

template <typename Handle>
[[nodiscard]] constexpr std::uint64_t eventHandle(Handle handle) noexcept {
    return (static_cast<std::uint64_t>(handle.generation()) << 32U)
           | static_cast<std::uint64_t>(handle.index());
}

template <typename Handle>
void emitRegistryEvent(const std::shared_ptr<NavigationEventSink>& events,
                       NavigationRegistryKind kind,
                       NavigationRegistryEventPhase phase,
                       Handle handle) noexcept {
    if (events)
        events->emit(NavigationRegistryEvent{kind, phase, eventHandle(handle)});
}

inline void emitRegistryCleared(const std::shared_ptr<NavigationEventSink>& events,
                                NavigationRegistryKind kind) noexcept {
    if (events)
        events->emit(NavigationRegistryEvent{kind, NavigationRegistryEventPhase::cleared, 0});
}

} // namespace beyond_the_stars::registry_detail
