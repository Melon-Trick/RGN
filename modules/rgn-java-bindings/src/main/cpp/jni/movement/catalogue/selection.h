// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/movement_selection.h>
#include "controls.h"

namespace rgn_java::jni::movement::catalogue {
void selectionControls(Controls&) noexcept;
struct SelectionFacts {
    rgn::NavigationCaptureStatistics statistics;
    std::uint64_t work{};
    std::size_t conversionPeak{};
};
struct SelectionPeer {
    rgn::MovementSelection value;
    SelectionFacts facts;
};
}
