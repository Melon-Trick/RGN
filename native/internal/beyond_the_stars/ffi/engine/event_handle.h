#pragma once
#include <beyond_the_stars/engine/events/navigation_event_stream.h>

#include <memory>

struct BtsNavigationEventStream {
    std::shared_ptr<beyond_the_stars::NavigationEventStream> value;
};
