// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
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
jobject buildModel(JNIEnv&, ModelFacts, std::shared_ptr<const rgn::MovementModel> = {});
jobject modelFailure(JNIEnv&,
                     const char* outcome,
                     rgn::SourceRevision = {},
                     std::size_t conversionPeak = 0,
                     std::size_t handleBytes = 0);
}
