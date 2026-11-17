// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "callback_scope.h"
#include "execution.h"
#include <rgn/movement/movement.h>

namespace rgn_c {
// The bridge owns each descriptor's state through the last native world user.
// Callback arguments and trajectory access are borrowed only within the call.
class HostMovementWorld final : public rgn::MovementWorld {
public:
    HostMovementWorld(HostState, const RgnExecutionHost&) noexcept;

    rgn::SourceRevision revision() const noexcept override;
    rgn::Vec3 gravity() const noexcept override;
    bool update(rgn::SourceRevision, rgn::Vec3) noexcept;
    bool samplesPose() const noexcept override;
    rgn::MovementPoseSample samplePose(rgn::SourceRevision,
                                       const rgn::MovementRequest&,
                                       double elapsed,
                                       rgn::WorkContext&) override;
    rgn::MovementBodyCheck
    validate(const rgn::MovementCandidate&, rgn::MovementTrajectory&, rgn::WorkContext&) override;

private:
    const HostState state_;
    const RgnExecutionValidate validate_;
    const RgnExecutionSamplePose samplePose_;
    rgn::SourceRevision revision_;
    rgn::Vec3 gravity_;
};
} // namespace rgn_c
