// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/path_following.h>

namespace rgn::navigation_detail {
bool validOrientedFollowing(const PathFollowingSettings&,
                            std::span<const double> weights,
                            const PathSteeringAxes&,
                            bool usesProgram = false) noexcept;
MovementStatus validateFollowingAxes(const PathSteeringAxes&,
                                     const SteeringRegistry&,
                                     std::size_t maximumKeyBytes,
                                     WorkBudget&) noexcept;

struct OrientedPreference {
    MovementStatus status;
    std::optional<SteeringPhaseTarget> target;
    Vec3 translationTarget{};
};

class OrientedFollowing {
public:
    OrientedFollowing(SteeringFollowingWorld&,
                      SourceRevision frame,
                      const PathSteeringAxes&,
                      std::pmr::memory_resource&);
    void evaluate(PathFollowingEvaluation&,
                  const MovementPhaseContext&,
                  const MovementRequest& guide,
                  bool editable,
                  const SteeringRegistry&,
                  const SteeringSettings&,
                  WorkContext&) const;
    OrientedPreference prefer(const MovementObservation&,
                              double duration,
                              const SteeringRegistry&,
                              const SteeringSettings&,
                              WorkContext&,
                              std::optional<Vec3> guideTarget = {}) const;
    MovementEndpointResult resolve(const SteeringLocomotionInput&, WorkContext&) const;
    SteeringPhaseTarget proof(const MovementObservation&, const SteeringSettings&) const;

private:
    SteeringFollowingWorld& world_;
    SourceRevision frame_;
    std::pmr::string radial_, tangential_, facing_;
    std::optional<Vec3> tangentNormal_, facingNormal_, reversalAxis_;
    PathFacingTarget facingTarget_;
};
}
