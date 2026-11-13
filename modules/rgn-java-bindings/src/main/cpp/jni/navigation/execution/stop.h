// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/objects.h"
#include <rgn/navigation/navigation.h>
namespace rgn_java::jni::navigation::execution {
struct StopPeer {
    rgn::NavigationStop value;
};
jobject captureStop(JNIEnv&, std::optional<rgn::NavigationStop>, std::size_t);
}
