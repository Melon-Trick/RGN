#pragma once
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>

namespace beyond_the_stars::engine_detail {
NavigationEngineFrame playbackFrame(NavigationEngineAgentHandle agent,
                                    NavigationServiceOutput output);
}
