// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn_java::jni::movement {
struct ModelFacts {
    rgn::SourceRevision revision;
    rgn::MovementStatus status;
    std::uint64_t work{};
    std::size_t conversionPeak{}, handleBytes{}, retainedBytes{};
};
struct ModelPeer {
    std::shared_ptr<const rgn::MovementModel> model;
    ModelFacts facts;
};
}
