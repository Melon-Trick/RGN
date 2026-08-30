#include <beyond_the_stars/navigation/events/navigation_event_stream.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct NavigationEventStream::Implementation {
    explicit Implementation(std::size_t capacityValue) : capacity(capacityValue) {}

    std::size_t capacity{};
    mutable std::mutex mutex;
    std::deque<NavigationEvent> events;
    std::uint64_t nextSequence{1};
    std::uint64_t published{};
    std::uint64_t dropped{};
};

NavigationEventStream::NavigationEventStream(std::size_t maximumBufferedEvents) {
    if (maximumBufferedEvents > 0)
        implementation_ = std::make_unique<Implementation>(maximumBufferedEvents);
}

NavigationEventStream::~NavigationEventStream() = default;
NavigationEventStream::NavigationEventStream(NavigationEventStream&&) noexcept = default;
NavigationEventStream& NavigationEventStream::operator=(NavigationEventStream&&) noexcept = default;

bool NavigationEventStream::valid() const noexcept {
    return implementation_ != nullptr;
}

void NavigationEventStream::emit(NavigationEventPayload payload) noexcept {
    if (!implementation_)
        return;
    try {
        std::lock_guard lock(implementation_->mutex);
        if (implementation_->events.size() == implementation_->capacity) {
            implementation_->events.pop_front();
            ++implementation_->dropped;
        }
        implementation_->events.push_back({implementation_->nextSequence++,
                                           std::chrono::steady_clock::now(),
                                           std::move(payload)});
        ++implementation_->published;
    } catch (...) {
        // Emission is best-effort and this noexcept observability boundary
        // must never affect navigation execution.
        static_cast<void>(0);
    }
}

std::vector<NavigationEvent> NavigationEventStream::drain(std::size_t maximumEvents) {
    std::vector<NavigationEvent> result;
    if (!implementation_ || maximumEvents == 0)
        return result;
    std::lock_guard lock(implementation_->mutex);
    const std::size_t count = std::min(maximumEvents, implementation_->events.size());
    result.reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        result.push_back(std::move(implementation_->events.front()));
        implementation_->events.pop_front();
    }
    return result;
}

NavigationEventStreamStats NavigationEventStream::stats() const noexcept {
    if (!implementation_)
        return {};
    std::lock_guard lock(implementation_->mutex);
    return {implementation_->events.size(), implementation_->published, implementation_->dropped};
}

} // namespace beyond_the_stars
