// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/joined_movement.h>

namespace rgn::movement_detail {
bool validSourceFrame(Vec3,
                      const RigidRotation&,
                      std::optional<double>,
                      std::optional<double>) noexcept;
// The frame is validated at composition, before transport of any state.
SearchSourceStatus toCommonFrame(MovementState&,
                                 Vec3,
                                 const RigidRotation&,
                                 std::optional<double>,
                                 std::optional<double>) noexcept;
inline SearchSourceStatus toCommonFrame(MovementState& state,
                                        const MovementSourceView& view) noexcept {
    return toCommonFrame(state,
                         view.translation,
                         view.rotation,
                         view.maximumRoundTripError,
                         view.maximumVelocityRoundTripError);
}
}
