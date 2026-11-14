// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/callback_dispatch.h"
#include <rgn/navigation/path_following.h>

namespace rgn_java::jni::navigation::following {
class ProgramSource final : public rgn::PathSteeringProgramSource {
public:
    ProgramSource(JNIEnv&,
                  jobject,
                  const rgn::SteeringSettings&,
                  std::size_t,
                  std::size_t,
                  bool publicSource = false);
    rgn::SourceRevision frame() const noexcept override;
    rgn::PathSteeringRecipeObservation acquire(const rgn::PathSteeringRecipeQuery&,
                                               const rgn::SteeringRecipe&,
                                               rgn::WorkContext&) override;

private:
    CallbackDispatch dispatch_;
    rgn::SteeringSettings settings_;
    std::size_t maximumBytes_, maximumKeys_;
    bool publicSource_{};
    jmethodID frame_{}, acquire_{};
};
}
