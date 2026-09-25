#pragma once
#include <beyond_the_stars/engine/navigation_engine_state.h>

namespace beyond_the_stars::engine_detail {
void updateTraffic(NavigationEngineState& engine,
                   const AgentBinding& binding,
                   const MovementState& observed,
                   float deltaTime,
                   const NavigationDrivenForecast* dynamics = nullptr);
} // namespace beyond_the_stars::engine_detail
