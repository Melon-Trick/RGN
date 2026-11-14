// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/movement_selection.h>
#include "controls.h"
#include <jni.h>

namespace rgn_java::jni::movement::catalogue {
void selectionControls(Controls&) noexcept;
// Synchronous format conversion and immutable C++ capture under the caller's
// existing grant/scratch. No JNI peer is allocated; views never escape this call.
rgn::MovementSelectionBuild captureSelection(JNIEnv&,
                                             const rgn::MovementCatalogue&,
                                             jobject keys,
                                             jobject patches,
                                             rgn::MovementSelectionLimits,
                                             rgn::WorkBudget&,
                                             std::pmr::memory_resource&);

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
