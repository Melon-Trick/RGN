// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::movement::catalogue {
struct Controls {
    std::size_t peerBytes;
    std::size_t readBytes;
    std::size_t modelBytes;
    std::size_t durationBytes;
};
}
