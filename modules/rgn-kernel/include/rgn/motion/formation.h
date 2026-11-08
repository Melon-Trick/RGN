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
    friend bool operator==(const FormationEpoch&, const FormationEpoch&) = default;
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
struct FormationMemberAssignment {
    SourceRevision formation, population;
    // Size of the full snapshot-ordered table. The host supplies only its
    // entry at bodyIndex under the declared assignment revision.
    std::size_t count;
    FormationSlot slot;
};
struct FormationPlacementRequest {
    FormationEpoch epoch;
    FormationAssignments assignments;
    // Host candidates in strictly increasing nonzero identity order.
    std::span<const FormationSlot> candidates;
    std::size_t bodyIndex;
    MovementObservation observed;
    // Nonnegative world length. Expand the translated current AABB on each axis.
    double clearance;
};
struct FormationPlacement {
    std::uint64_t slot;
    SteeringTargetObservation target;
    FormationEpoch epoch;
    SourceRevision population, world;
    MovementBody body;
    std::uint64_t observationVersion;

    // Check against the current immutable views before publishing an assignment.
    // The caller owns serialized publication and physical trajectory admission.
    [[nodiscard]] bool matches(FormationEpoch current,
                               SourceRevision currentPopulation,
                               const MovementObservation& observation) const noexcept {
        return epoch == current && population == currentPopulation && world == observation.source
               && body.value == observation.body.value && observationVersion == observation.version
               && epoch.steering.time == observation.time;
    }
};
struct FormationPlacementResult {
    NeighborStatus status;
    // Ready without a placement means all declared candidates were unavailable.
    std::optional<FormationPlacement> placement;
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
[[nodiscard]] SteeringOffsetResult resolveAssignedFormationMember(const NeighborSource&,
                                                                  const SteeringFrameObservation&,
                                                                  FormationMemberAssignment,
                                                                  std::size_t bodyIndex,
                                                                  MovementBody,
                                                                  FormationEpoch,
                                                                  WorkBudget&) noexcept;
// Only endpoint occupancy at the sampled epoch, for translation of the
// current envelope. Rotation, travel and future separation need host proof.
[[nodiscard]] FormationPlacementResult selectFreeFormationSlot(const NeighborSource&,
                                                               const SteeringFrameObservation&,
                                                               const FormationPlacementRequest&,
                                                               WorkBudget&) noexcept;
} // namespace rgn
