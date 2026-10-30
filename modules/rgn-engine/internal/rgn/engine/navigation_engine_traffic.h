#pragma once
#include <rgn/engine/navigation_engine_state.h>

namespace rgn::engine_detail {
void updateTraffic(NavigationEngineState& engine,
                   const AgentBinding& binding,
                   const MovementState& observed,
                   float deltaTime,
                   const NavigationDrivenForecast* dynamics = nullptr);
} // namespace rgn::engine_detail
