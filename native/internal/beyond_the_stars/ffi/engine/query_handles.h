#pragma once
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>

#include <memory>

struct BtsNavigationScheduler {
    std::shared_ptr<beyond_the_stars::NavigationQueryScheduler> value;
};

struct BtsNavigationQuery {
    beyond_the_stars::NavigationQueryHandle value;
};
