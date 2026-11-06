// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>
#include <rgn/motion/steering.h>

namespace rgn {
// The formation revision covers the roster, frame definition and assignments.
// The steering epoch identifies the sampled pose and world coordinates.
struct FormationEpoch {
    SteeringEpoch steering;
    SourceRevision formation;
};
struct FormationMembers {
    SourceRevision formation, population;
    // Complete host roster as strictly increasing indices in the snapshot.
    std::span<const std::size_t> indices;
};
struct FormationSlot {
    // Zero means unassigned. The offset uses the formation's forward/left/up.
    std::uint64_t identity;
    Vec3 offset;
};
struct FormationAssignments {
    SourceRevision formation, population;
    // Immutable host table. One entry per snapshot observation in the same order.
    std::span<const FormationSlot> slots;
};

// One shared center per roster and epoch. A member with unknown velocity
// prevents a kinematic center. The result retains no borrowed inputs.
[[nodiscard]] SteeringOffsetResult resolveFormationCenter(const NeighborSource&,
                                                          FormationMembers,
                                                          FormationEpoch,
                                                          WorkBudget&) noexcept;
[[nodiscard]] SteeringOffsetResult resolveFormationSlot(const SteeringFrameObservation&,
                                                        FormationSlot,
                                                        SourceRevision slotFormation,
                                                        FormationEpoch,
                                                        WorkBudget&) noexcept;
// Changes to an assignment require a new formation revision. The caller
// supplies its current epoch and body; a previous view cannot replace an
// already admitted phase. These targets are preferences without actuation.
[[nodiscard]] SteeringOffsetResult resolveAssignedFormationSlot(const NeighborSource&,
                                                                const SteeringFrameObservation&,
                                                                FormationAssignments,
                                                                std::size_t bodyIndex,
                                                                MovementBody,
                                                                FormationEpoch,
                                                                WorkBudget&) noexcept;
} // namespace rgn
