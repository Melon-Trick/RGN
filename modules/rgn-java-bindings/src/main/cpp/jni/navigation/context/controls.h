// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>

namespace rgn_java::jni::navigation {
// Logical native input footprints, excluding shared resources, host/JVM storage,
// allocator overhead and callback/registry/peer controls reported separately.
struct ContextControls {
    std::size_t peerBytes, groundBytes, volumeBytes, sourceBytes, compositionBytes, variantBytes,
        portBytes, transferBytes, keyBytes, stateBytes;
};
struct RequestControls {
    std::size_t peerBytes, stateBytes, revisionBytes, sessionRevisionsBytes, worldBytes, stopBytes,
        connectorBytes, planBytes, followingWorldBytes, followingSessionBytes, destinationBytes;
};
}
