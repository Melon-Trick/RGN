#pragma once
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>
#include <beyond_the_stars/planning/core/navigation_query_observer.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>

#include <memory>

struct BtsSmoothingStrategy {
    std::shared_ptr<const beyond_the_stars::SmoothingStrategy> value;
};

struct BtsNavigationQueryObserver {
    std::shared_ptr<beyond_the_stars::NavigationQueryObserver> value;
};

struct BtsNavigationQueryPolicy {
    std::shared_ptr<const beyond_the_stars::NavigationQueryPolicy> value;
};
