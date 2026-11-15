// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../search/registry.h"
#include "../../movement/world.h"

namespace rgn_java::jni::navigation {
struct ContextPeer {
    rgn::NavigationContext value;
    rgn::NavigationContextStatistics capture;
    std::size_t callbackControlBytes{};
    std::size_t registryControlBytes{};
};
struct RequestPeer {
    rgn::AgentPlanRequest value;
    // Same World as the native request, retained here only for reset/error diagnostics.
    std::shared_ptr<movement::World> current;
    std::shared_ptr<movement::World> snapshot;
    struct StopSetup {
        rgn::NavigationProblem problem;
        std::uint64_t work;
        std::size_t inputBytes;
    };
    std::optional<StopSetup> stopSetup;
};
jobject buildContext(JNIEnv&,
                     rgn::NavigationProblem,
                     std::uint64_t work,
                     std::size_t conversionPeak,
                     const rgn::NavigationContextStatistics&,
                     std::optional<rgn::NavigationContext> = {},
                     std::size_t callbackBytes = 0,
                     std::size_t registryBytes = 0);
RegistrySelection readRegistries(JNIEnv&, jobject);
rgn::NavigationContextLimits captureLimits(Record&);
RequestPeer& requestPeer(jlong);
}
