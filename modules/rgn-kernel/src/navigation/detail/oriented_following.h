// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/path_following.h>

namespace rgn::navigation_detail {
MovementStatus validateFollowingAxes(const PathSteeringAxes&,
                                     const SteeringRegistry&,
                                     std::size_t maximumKeyBytes,
                                     WorkBudget&) noexcept;

class OrientedFollowing {
public:
    OrientedFollowing(SteeringFollowingWorld&, const PathSteeringAxes&, std::pmr::memory_resource&);
    void evaluate(PathFollowingEvaluation&,
                  const MovementPhaseContext&,
                  const MovementRequest& guide,
                  bool editable,
                  const SteeringRegistry&,
                  const SteeringSettings&,
                  WorkContext&) const;

private:
    SteeringFollowingWorld& world_;
    std::pmr::string radial_, tangential_, facing_;
    std::optional<Vec3> tangentNormal_, facingNormal_, reversalAxis_;
};
}
