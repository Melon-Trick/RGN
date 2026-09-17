#pragma once

#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>

#include <atomic>
#include <memory>

struct BtsNavigationChunk {
    std::shared_ptr<beyond_the_stars::NavigationChunk> value;
};
struct BtsNavigationStreamingState {
    beyond_the_stars::NavigationStreamingSystem value;
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    BtsNavigationStreamingState(beyond_the_stars::NavigationStreamingSettings settings,
                                std::shared_ptr<beyond_the_stars::NavigationEventSink> events)
        : value(settings, std::move(events)) {}
};
struct BtsNavigationStreaming {
    std::shared_ptr<BtsNavigationStreamingState> value;
};

namespace beyond_the_stars::ffi_detail {
/// Retains the native system through host callbacks, and rejects reentrant mutation/deadlock.
template <class Operation>
BtsNavigationStatus streamingOperation(const BtsNavigationStreaming* stream, Operation operation) {
    if (!stream || !stream->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid streaming system");
    const auto owner = stream->value;
    if (owner->busy.test_and_set(std::memory_order_acquire))
        return fail(BTS_NAVIGATION_NOT_READY, "streaming operation already active");
    // protect is noexcept: every callback/allocation failure returns through this release.
    const auto status = protect([&] { return operation(owner->value); });
    owner->busy.clear(std::memory_order_release);
    return status;
}
} // namespace beyond_the_stars::ffi_detail
