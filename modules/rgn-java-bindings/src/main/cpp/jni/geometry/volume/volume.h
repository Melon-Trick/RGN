// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/volume.h>
#include <memory>

namespace rgn_java::jni::volume {
struct VolumePeer {
    std::shared_ptr<const rgn::Volume> value;
};
}
