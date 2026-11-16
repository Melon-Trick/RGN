// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstddef>

namespace rgn_java::steering {
struct FieldWireLayout {
    std::size_t observation, report, vector, surface, plane, terrain, climb, revision;
};
// Historical admission sizes, shared without passing any C records through JNI.
FieldWireLayout fieldWireLayout() noexcept;
}
