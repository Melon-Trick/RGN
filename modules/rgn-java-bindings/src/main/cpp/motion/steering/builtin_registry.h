// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <memory>

namespace rgn {
class SteeringRegistry;
}

namespace rgn_java::steering {
// The built-in registry carries mutable reentrancy state. Its operations stay
// on the owning thread, including when a following policy retains a share.
const std::shared_ptr<const rgn::SteeringRegistry>& sharedBuiltinRegistry();
const rgn::SteeringRegistry& builtinRegistry();
}
