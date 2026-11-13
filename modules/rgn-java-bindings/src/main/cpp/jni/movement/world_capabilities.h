// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/callback_dispatch.h"
#include <rgn/navigation/path_following.h>

namespace rgn_java::jni::movement {
class WorldCapabilities {
public:
    WorldCapabilities(JNIEnv&, jobject);
    bool following() const noexcept {
        return following_;
    }
    rgn::SourceRevision frame() const noexcept;
    rgn::MovementEndpointResult
    resolve(const rgn::SteeringLocomotionInput&, const rgn::MovementModel*, rgn::WorkContext&);
    rgn::MovementBodyCheck validate(const rgn::SteeringLocomotionInput&,
                                    const rgn::MovementCandidate&,
                                    rgn::MovementTrajectory&,
                                    rgn::WorkContext&,
                                    bool coasting);
    rgn::MovementStatus boundary(const rgn::SteeringLocomotionInput&,
                                 const rgn::MovementCandidate&,
                                 rgn::MovementTrajectory&,
                                 rgn::SourceRevision,
                                 rgn::WorkContext&);
    rgn::PathSteeringObservationResult observe(const rgn::MovementObservation&, rgn::WorkContext&);

private:
    CallbackDispatch dispatch_;
    bool following_{}, coasting_{}, boundary_{};
    jmethodID frame_{}, resolve_{}, validate_{}, observe_{}, boundaryCall_{};
};
}
