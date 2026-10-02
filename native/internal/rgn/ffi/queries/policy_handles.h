#pragma once
#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/planning/core/navigation_query_observer.h>
#include <rgn/planning/core/navigation_query_policy.h>

#include <memory>

struct RgnSmoothingStrategy {
    std::shared_ptr<const rgn::SmoothingStrategy> value;
};

struct RgnNavigationQueryObserver {
    std::shared_ptr<rgn::NavigationQueryObserver> value;
};

struct RgnNavigationQueryPolicy {
    std::shared_ptr<const rgn::NavigationQueryPolicy> value;
};
