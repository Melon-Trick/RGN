// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/volume_movement.h>

namespace rgn {
class RegionalGeometryLease;

struct RegionalGeometryBuild {
    SearchSourceStatus status;
    std::shared_ptr<MovementSource> source;
};

// The returned source owns its geometry. Sample callbacks are borrowed for
// construction only. The caller's resource outlives the returned source.
RegionalGeometryBuild buildRegionalGroundSource(std::unique_ptr<GroundMesh>,
                                                GroundStateSampler&,
                                                std::span<const MovementState> anchors,
                                                std::span<const MovementChoice>,
                                                MovementBody,
                                                GroundMovementSettings,
                                                GroundMovementLimits,
                                                SourceRevision,
                                                WorkBudget&,
                                                std::pmr::memory_resource&);
RegionalGeometryBuild buildRegionalVolumeSource(std::unique_ptr<Volume>,
                                                MovementState entry,
                                                MovementState exit,
                                                std::span<const VolumeMovementVariant>,
                                                std::span<const MovementChoice>,
                                                MovementBody,
                                                VolumeMovementLimits,
                                                SourceRevision,
                                                WorkBudget&,
                                                std::pmr::memory_resource&);

// Cached detail stays pinned through the returned source. Movement state and
// sampled data are still built under the requesting body's private grant.
RegionalGeometryBuild buildRegionalGroundSource(RegionalGeometryLease,
                                                GroundStateSampler&,
                                                std::span<const MovementState> anchors,
                                                std::span<const MovementChoice>,
                                                MovementBody,
                                                GroundMovementSettings,
                                                GroundMovementLimits,
                                                SourceRevision,
                                                WorkBudget&,
                                                std::pmr::memory_resource&);
RegionalGeometryBuild buildRegionalVolumeSource(RegionalGeometryLease,
                                                MovementState entry,
                                                MovementState exit,
                                                std::span<const VolumeMovementVariant>,
                                                std::span<const MovementChoice>,
                                                MovementBody,
                                                VolumeMovementLimits,
                                                SourceRevision,
                                                WorkBudget&,
                                                std::pmr::memory_resource&);
}
