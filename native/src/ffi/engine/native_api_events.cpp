#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/ffi/engine/event_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>
#include <type_traits>
#include <variant>
namespace {
BtsNavigationEvent convertEvent(const beyond_the_stars::NavigationEvent& event) {
    using namespace beyond_the_stars;
    BtsNavigationEvent output{};
    output.sequence = event.sequence;
    output.timestamp_nanoseconds = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(event.timestamp.time_since_epoch())
            .count());
    std::visit(
        [&](const auto& payload) {
            using T = std::decay_t<decltype(payload)>;
            output.phase = static_cast<uint32_t>(payload.phase);
            if constexpr (std::is_same_v<T, NavigationQueryEvent>) {
                output.kind = BTS_EVENT_QUERY;
                output.identity = payload.query;
                output.detail = payload.status ? static_cast<uint64_t>(*payload.status) + 1 : 0;
            } else if constexpr (std::is_same_v<T, NavigationChunkEvent>) {
                output.kind = BTS_EVENT_CHUNK;
                output.identity = payload.chunk;
                output.detail = payload.volumeCount;
            } else {
                output.kind = BTS_EVENT_REGISTRY;
                output.identity = payload.handle;
                output.detail = static_cast<uint64_t>(payload.registry);
            }
        },
        event.payload);
    return output;
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_events_create(uint64_t capacity, BtsNavigationEventStream** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null event stream output");
    *output = nullptr;
    if (!capacity || capacity > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid event capacity");
    return protect([&]() -> BtsNavigationStatus {
        auto stream = std::make_unique<BtsNavigationEventStream>();
        stream->value = std::make_shared<beyond_the_stars::NavigationEventStream>(
            static_cast<std::size_t>(capacity));
        *output = stream.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_events_destroy(BtsNavigationEventStream* stream) {
    delete stream;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_events_get_stats(
    const BtsNavigationEventStream* stream, BtsNavigationEventStats* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!stream || !stream->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid event stats output");
    auto value = stream->value->stats();
    output->buffered = value.buffered;
    output->published = value.published;
    output->dropped = value.dropped;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_events_drain(BtsNavigationEventStream* stream,
                                                                BtsNavigationEvent* output,
                                                                uint64_t capacity,
                                                                uint64_t* count) {
    using namespace beyond_the_stars::ffi_detail;
    if (!count)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null event count output");
    *count = 0;
    if (!stream || !stream->value || (!output && capacity)
        || capacity > std::numeric_limits<std::size_t>::max() / sizeof(BtsNavigationEvent))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid event drain output");
    return protect([&]() -> BtsNavigationStatus {
        auto events = stream->value->drain(static_cast<std::size_t>(capacity));
        for (std::size_t i = 0; i < events.size(); ++i)
            output[i] = convertEvent(events[i]);
        *count = events.size();
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
