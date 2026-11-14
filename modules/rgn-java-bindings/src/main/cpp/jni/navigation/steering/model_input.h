// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "owner.h"

namespace rgn_java::jni::navigation::steering_execution {
struct ModelResolution {
    rgn::MovementCreation creation;
    std::size_t inputBytes{};
};
ModelResolution resolveModel(JNIEnv&,
                             Peer&,
                             jobject,
                             const rgn::MovementObservation&,
                             std::size_t maximumInputBytes,
                             std::size_t maximumConversionBytes,
                             rgn::QuotaResource&);
}
