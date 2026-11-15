// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>
namespace rgn_java::jni::steering {
struct Controls {
    std::size_t peerBytes;
    std::size_t acquisitionBytes;
    std::size_t recipeBytes;
};
struct RegistryControls {
    std::size_t peerBytes;
    std::size_t entryBytes;
    std::size_t setupBytes;
};
}
