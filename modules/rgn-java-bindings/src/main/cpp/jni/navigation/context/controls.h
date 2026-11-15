// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>

namespace rgn_java::jni::navigation {
struct RequestControls {
    std::size_t peerBytes, stateBytes, revisionBytes, sessionRevisionsBytes, worldBytes, stopBytes,
        connectorBytes, planBytes;
};
}
