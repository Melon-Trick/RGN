// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/movement/movement_builder.h>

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
// Shared declared interpreter allocation. Callers admit the peer/work first;
// this helper never substitutes a grant. Existing sampler/VM payload is separate.
std::shared_ptr<const rgn::MovementModel> createDeclaredModel(JNIEnv&,
                                                              const rgn::MovementDescription&,
                                                              jobject sampler,
                                                              std::size_t maximumBytes,
                                                              ModelFacts&);
jobject buildModel(JNIEnv&,
                   ModelFacts,
                   std::shared_ptr<const rgn::MovementModel> = {},
                   std::size_t projectionBytes = 0);
jobject modelFailure(JNIEnv&,
                     const char* outcome,
                     rgn::SourceRevision = {},
                     std::size_t conversionPeak = 0,
                     std::size_t handleBytes = 0,
                     std::size_t projectionBytes = 0);
}
