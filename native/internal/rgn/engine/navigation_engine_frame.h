#pragma once
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/navigation_service.h>

namespace rgn::engine_detail {
NavigationEngineFrame playbackFrame(NavigationEngineAgentHandle agent,
                                    NavigationServiceOutput output);
}
