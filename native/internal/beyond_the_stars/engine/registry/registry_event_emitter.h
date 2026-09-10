#pragma once

#include <beyond_the_stars/engine/events/navigation_event_stream.h>

#include <cstdint>
#include <memory>
#include <utility>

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

template <class Registry, class Value>
auto insertAndNotify(Registry& entries,
                     const std::shared_ptr<NavigationEventSink>& events,
                     NavigationRegistryKind kind,
                     Value&& value) {
    const auto handle = entries.insert(std::forward<Value>(value));
    if (handle)
        emitRegistryEvent(events, kind, NavigationRegistryEventPhase::registered, *handle);
    return handle;
}
template <class Registry, class Handle>
bool eraseAndNotify(Registry& entries,
                    const std::shared_ptr<NavigationEventSink>& events,
                    NavigationRegistryKind kind,
                    Handle handle) {
    const bool removed = entries.erase(handle);
    if (removed)
        emitRegistryEvent(events, kind, NavigationRegistryEventPhase::unregistered, handle);
    return removed;
}
template <class Registry>
void clearAndNotify(Registry& entries,
                    const std::shared_ptr<NavigationEventSink>& events,
                    NavigationRegistryKind kind) {
    const bool hadEntries = entries.size() != 0;
    entries.clear();
    if (hadEntries)
        emitRegistryCleared(events, kind);
}

} // namespace beyond_the_stars::registry_detail
