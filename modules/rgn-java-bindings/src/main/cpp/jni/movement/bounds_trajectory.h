// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/movement/endpoint_trajectory.h>

namespace rgn_java::jni::movement {
// Call-local view. The scope that created the callback reference and the
// initial state must outlive the trajectory and every bounds query.
class BoundsTrajectory final : public rgn::EndpointTrajectory {
public:
    BoundsTrajectory(const rgn::MovementState& initial,
                     rgn::MovementState terminal,
                     double duration,
                     rgn::WorkContext&,
                     jobject callback,
                     jmethodID query) noexcept;
    static jmethodID method(JNIEnv&);

private:
    rgn::MovementBoundsResult enclose(double begin, double end, rgn::WorkContext&) override;

    const jobject callback_;
    const jmethodID query_;
};
}
