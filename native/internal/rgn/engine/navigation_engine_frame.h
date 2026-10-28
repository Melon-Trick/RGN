#pragma once
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/navigation_service.h>

namespace rgn::engine_detail {
struct AgentRuntime;
class AsyncRequestState;
/// Projects retained request state without mutation. The caller holds operationMutex;
/// runtime/request are borrowed for this synchronous call and no pointer escapes.
NavigationEngineFrame requestFrame(NavigationEngineAgentHandle agent,
                                   const AgentRuntime& runtime,
                                   const AsyncRequestState& request);
NavigationEngineFrame playbackFrame(NavigationEngineAgentHandle agent,
                                    NavigationServiceOutput output);
} // namespace rgn::engine_detail
