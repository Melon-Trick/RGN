#pragma once
#include <rgn/engine/events/navigation_event_stream.h>

#include <memory>

struct RgnNavigationEventStream {
    std::shared_ptr<rgn::NavigationEventStream> value;
};
