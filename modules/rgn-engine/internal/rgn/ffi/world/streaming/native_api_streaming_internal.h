#pragma once

#include <rgn/engine/streaming/navigation_streaming_system.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/world/streaming/navigation_chunk.h>

#include <cstddef>
#include <memory>

struct RgnNavigationChunk {
    using State = rgn::ffi_detail::RetainedValue<std::shared_ptr<rgn::NavigationChunk>>;
    std::shared_ptr<State> value;
};
using RgnNavigationStreamingState = rgn::ffi_detail::RetainedValue<rgn::NavigationStreamingSystem>;
struct RgnNavigationStreaming {
    std::shared_ptr<RgnNavigationStreamingState> value;
};
