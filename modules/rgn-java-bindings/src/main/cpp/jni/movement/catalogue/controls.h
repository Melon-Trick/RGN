// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::movement::catalogue {
struct Controls {
    std::size_t peerBytes;
    std::size_t buildBytes;
    std::size_t reportBytes;
    std::size_t shareBytes;
    std::size_t selectionBytes;
    std::size_t selectionKeyBytes;
    std::size_t selectionPatchBytes;
    std::size_t readBytes;
    std::size_t modelBytes;
    std::size_t durationBytes;
};
}
