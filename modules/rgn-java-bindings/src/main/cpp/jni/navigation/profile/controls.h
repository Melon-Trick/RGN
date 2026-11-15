// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::profile {
// Fixed native shapes. They describe logical payload, not JVM/allocator/RSS.
struct Controls {
    std::size_t peerBytes;
    std::size_t smoothingKeyBytes;
    std::size_t setupBytes, simpleSetupBytes, movementInputBytes;
};
}
