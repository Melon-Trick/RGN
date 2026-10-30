#pragma once
#include <rgn/engine/scheduling/navigation_query_scheduler.h>

#include <memory>

struct RgnNavigationScheduler {
    std::shared_ptr<rgn::NavigationQueryScheduler> value;
};

struct RgnNavigationQuery {
    rgn::NavigationQueryHandle value;
};
