#pragma once
#include <rgn/planning/core/i_navigation_provider.h>

#include <memory>

struct RgnNavigationProvider {
    std::shared_ptr<const rgn::INavigationProvider> value;
};
