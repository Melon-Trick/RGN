// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering_field.h>

namespace rgn {
struct SteeringSurfacePlane {
    Vec3 point, normal; // World coordinates and oriented normal.
};
struct SteeringSurfaceReference {
    SteeringFieldObservation observed;
    std::optional<SteeringSurfacePlane> plane;
};
struct TerrainFollowingSettings {
    Vec3 elevationAxis;
    double clearance, minimumAlignment; // Length along axis and positive cosine in (0, 1].
};
struct SteeringSurfaceResult {
    SteeringStatus status;
    std::optional<SteeringPlaneRequest> normal;
};
struct ClimbSupportSample {
    SteeringSurfaceSample surface;
    // Host authorization of a particular model revision on this support.
    std::optional<SourceRevision> movement;
};

// Local tangent-plane preference. Compose with a base velocity to supply
// tangential travel. Refresh from the next observation. Physical clearance
// of the body and feasibility of the fallback remain the host's checks.
[[nodiscard]] SteeringSurfaceResult followSurface(const SteeringSurfaceReference&,
                                                  const SteeringFieldObservation& current,
                                                  double signedDistance,
                                                  WorkBudget&) noexcept;
[[nodiscard]] SteeringSurfaceResult followTerrain(const SteeringSurfaceReference&,
                                                  const SteeringFieldObservation& current,
                                                  const TerrainFollowingSettings&,
                                                  WorkBudget&) noexcept;
// Apply with the authorized movement under this exact observation. The
// projection supplies no attachment or change of support by itself.
[[nodiscard]] SteeringFieldResult climbDirection(const SteeringVectorSample&,
                                                 const ClimbSupportSample&,
                                                 const SteeringFieldObservation& current,
                                                 SourceRevision movement,
                                                 WorkBudget&) noexcept;
} // namespace rgn
