// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../../movement/world.h"

namespace rgn_java::jni::navigation {
struct ContextPeer {
    rgn::NavigationContext value;
    rgn::NavigationContextStatistics capture;
    std::size_t callbackControlBytes{};
};
struct RequestPeer {
    rgn::AgentPlanRequest value;
    // Same World as the native request, retained here only for reset/error diagnostics.
    std::shared_ptr<movement::World> current;
};
RequestPeer& requestPeer(jlong);
}
