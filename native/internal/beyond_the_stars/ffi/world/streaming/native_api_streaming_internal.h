#pragma once

#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>

#include <cstddef>
#include <memory>

struct BtsNavigationChunk {
    using State = beyond_the_stars::ffi_detail::RetainedValue<
        std::shared_ptr<beyond_the_stars::NavigationChunk>>;
    std::shared_ptr<State> value;
};
using BtsNavigationStreamingState =
    beyond_the_stars::ffi_detail::RetainedValue<beyond_the_stars::NavigationStreamingSystem>;
struct BtsNavigationStreaming {
    std::shared_ptr<BtsNavigationStreamingState> value;
};
