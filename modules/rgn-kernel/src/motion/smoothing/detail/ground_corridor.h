// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_sequence.h>
#include <rgn/world/ground.h>
#include <vector>

namespace rgn::smoothing_detail {
struct GroundPortal {
    Vec3 left, right;
};

long double turnXZ(Vec3 apex, Vec3 a, Vec3 b) noexcept;

// Reuses its buffers across windows. The prepared phases stay in world space;
// the output portals use the mesh's local frame and are borrowed until trace.
class GroundCorridor {
public:
    GroundCorridor(const GroundMesh&, WorkContext&);
    MovementStatus trace(std::span<const PreparedMovementPhase>, double maximumProjectionDistance);
    std::span<const GroundPortal> portals() const noexcept {
        return portals_;
    }

private:
    const GroundMesh& mesh_;
    WorkContext& context_;
    std::pmr::vector<GroundPortal> portals_;
    std::pmr::vector<std::size_t> visited_;
};
}
