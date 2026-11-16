// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/callback_dispatch.h"
#include <rgn/motion/smoothing.h>
#include <rgn/support/work_budget.h>
#include <optional>

namespace rgn_java::jni::smoothing {
struct RegistryPeer {
    RegistryPeer(std::size_t strategies,
                 std::size_t keys,
                 std::size_t bytes,
                 std::size_t wire,
                 std::uint64_t credits)
        : maximumStrategies(strategies), maximumKeys(keys), maximumBytes(bytes), maximumWire(wire),
          work(credits) {}
    const std::size_t maximumStrategies, maximumKeys, maximumBytes, maximumWire;
    std::size_t strategies{}, keys{}, bytes{};
    rgn::WorkBudget work;
    std::optional<GlobalReference> callbackFailure;
    rgn::SmoothingRegistry value;
};
rgn::SmoothingFunction
callback(JNIEnv&, jobject, std::optional<GlobalReference>* publicFailure = nullptr);
}
