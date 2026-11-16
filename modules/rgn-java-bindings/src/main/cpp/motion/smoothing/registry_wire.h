// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>

namespace rgn_java::smoothing {
struct RegistryWireLayout {
    std::size_t input, report, owner, key, inspection;
};

extern const RegistryWireLayout registryWireLayout;
}
