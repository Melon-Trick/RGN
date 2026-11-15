// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/profile.h>

namespace rgn_java::jni::profile {
// Adapt a batch of declarations to the existing C++ subchains. This owns no
// configuration, grant, resolver or execution; borrowed backing outlives build.
void compose(rgn::NavigationProfileBuilder&, rgn::NavigationOverrides);
void completeCommon(rgn::NavigationSettings&, rgn::NavigationOverrides);
}
