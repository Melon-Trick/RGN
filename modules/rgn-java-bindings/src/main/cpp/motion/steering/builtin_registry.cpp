// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "builtin_registry.h"
#include <rgn/motion/steering.h>

namespace rgn_java::steering {
const std::shared_ptr<const rgn::SteeringRegistry>& sharedBuiltinRegistry() {
    // B fixed built-ins: at most O(B log B) registry setup and O(B) retained
    // standard storage per calling thread. Lookup here is O(1) after setup.
    // Per-operation request data, scratch, and the registry's algorithm work
    // are separate. This registry never contains host callbacks.
    thread_local const auto registry = std::make_shared<const rgn::SteeringRegistry>();
    return registry;
}

const rgn::SteeringRegistry& builtinRegistry() {
    return *sharedBuiltinRegistry();
}
}
