// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/objects.h"
#include <rgn/movement/engagement.h>

namespace rgn_java::jni::movement {
struct EngagementPeer {
    rgn::MovementEngagement value;
};
jobject captureEngagement(JNIEnv&, std::optional<rgn::MovementEngagement>, std::size_t);
}
