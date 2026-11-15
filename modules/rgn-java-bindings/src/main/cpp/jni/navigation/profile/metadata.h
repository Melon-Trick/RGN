// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/profile.h>

namespace rgn_java::jni::profile {
// Fixed copied facts; no owner, variable settings or model/choice table inspection.
struct Metadata {
    bool ground, volume;
    std::optional<rgn::NavigationRepairProvenance> repair;
};
}
