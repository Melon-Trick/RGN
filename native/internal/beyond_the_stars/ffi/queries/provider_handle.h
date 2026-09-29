#pragma once
#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <memory>

struct BtsNavigationProvider {
    std::shared_ptr<const beyond_the_stars::INavigationProvider> value;
};
