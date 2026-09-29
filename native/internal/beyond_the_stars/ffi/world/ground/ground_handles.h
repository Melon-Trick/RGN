#pragma once
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <memory>

struct BtsGroundNavigation {
#if defined(BEYONDTHESTARS_HAS_GROUND)
    std::shared_ptr<beyond_the_stars::GroundNavigationProvider> value;
#endif
};

struct BtsGroundDebugSnapshot {
#if defined(BEYONDTHESTARS_HAS_GROUND)
    beyond_the_stars::GroundDebugSnapshot value;
#endif
};
