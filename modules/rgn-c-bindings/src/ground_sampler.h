// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "callback_scope.h"
#include "session.h"
#include <rgn/planning/ground_movement.h>

namespace rgn_c {
class GroundSampler final : public rgn::GroundStateSampler {
public:
    GroundSampler(HostState, const RgnSessionGroundSampler&) noexcept;

    rgn::SourceRevision revision() const noexcept override;
    rgn::SearchSourceStatus sample(const rgn::GroundMesh&,
                                   std::uint32_t polygon,
                                   rgn::Vec3 local,
                                   rgn::GroundStateSink&,
                                   rgn::WorkContext&) override;

private:
    const HostState state_;
    const RgnSessionGroundRevision revision_;
    const RgnSessionGroundSample sample_;
};
} // namespace rgn_c
