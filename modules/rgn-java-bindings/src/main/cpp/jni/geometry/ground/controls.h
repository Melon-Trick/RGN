// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::ground {
// Native argument/result footprints for the public projection cap, not JVM/RSS.
struct Controls {
    std::size_t peerBytes;
    std::size_t buildBytes;
    std::size_t importBytes;
    std::size_t infoBytes;
    std::size_t pageBytes;
    std::size_t triangleBytes;
    std::size_t vertexBytes;
    std::size_t polygonBytes;
    std::size_t cornerBytes;
};
}
