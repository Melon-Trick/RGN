// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::volume {
// Logical native argument/result footprints; not allocator or JVM storage.
struct Controls {
    std::size_t peerBytes;
    std::size_t externalBytes;
    std::size_t buildBytes;
    std::size_t attachBytes;
    std::size_t infoBytes;
    std::size_t locateBytes;
    std::size_t cellQueryBytes;
    std::size_t classifyBytes;
    std::size_t visitBytes;
    std::size_t callbackLocateBytes;
    std::size_t callbackCellBytes;
    std::size_t callbackClassifyBytes;
    std::size_t callbackVisitBytes;
    std::size_t cellBytes;
};
}
