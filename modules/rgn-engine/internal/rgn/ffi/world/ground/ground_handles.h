#pragma once
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif

#include <memory>

struct RgnGroundNavigation {
#if defined(RGN_HAS_GROUND)
    std::shared_ptr<rgn::GroundNavigationProvider> value;
#endif
};

struct RgnGroundDebugSnapshot {
#if defined(RGN_HAS_GROUND)
    rgn::GroundDebugSnapshot value;
#endif
};
