// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::movement {
struct Controls {
    std::size_t peerBytes;
    std::size_t sampledBytes;
    std::size_t stepBytes;
};
// Fixed logical declarations/results, not JVM object sizes or PMR/RSS peaks.
struct PreparedControls {
    std::size_t peerBytes, inputBytes, reportBytes, samplingBytes, callbackBytes;
};
struct SequenceControls {
    std::size_t inputBytes, phaseBytes, callbackBytes, planBytes, endpointBytes;
};
struct DeclaredControls {
    std::size_t cubicBytes, sampledBytes, stepBytes, phaseBytes;
};
struct SampledSearchControls {
    std::size_t nodeBytes, edgeBytes, modelBytes, stepBytes;
};
}
