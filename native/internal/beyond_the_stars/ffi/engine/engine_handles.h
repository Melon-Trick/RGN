#pragma once
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>

#include <memory>

struct BtsNavigationEngine {
    std::unique_ptr<beyond_the_stars::NavigationEngine> value;
};

struct BtsNavigationEngineRequest {
    beyond_the_stars::NavigationEngineRequest value;
};
