#pragma once
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>

#include <memory>

struct RgnNavigationEngine {
    std::unique_ptr<rgn::NavigationEngine> value;
};

struct RgnNavigationEngineRequest {
    rgn::NavigationEngineRequest value;
};
