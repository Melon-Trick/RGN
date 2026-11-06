// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/formation_snapshot.h"
#include "../detail/vector_mean.h"

namespace rgn {
SteeringOffsetResult resolveFormationCenter(const NeighborSource& source,
                                            FormationMembers members,
                                            FormationEpoch expected,
                                            WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}};
    const auto status = steering_detail::validateFormationSnapshot(
        source.description(), members.formation, members.population, expected);
    if (status != SteeringStatus::ready)
        return {status, {}};
    if (members.indices.empty())
        return {SteeringStatus::missingFormationTarget, {}};
    const auto actors = source.observations();
    if (members.indices.size() > actors.size())
        return {SteeringStatus::invalidInput, {}};

    // O(M) work, one credit per member, O(1) local memory and no allocation.
    // No scan of nonmembers, allocation or second pass. The host can share the
    // returned value across actors. Snapshot construction is separate.
    steering_detail::VectorMean position, velocity;
    std::optional<std::size_t> previous;
    for (const auto index : members.indices) {
        if (!work.consume(1))
            return {SteeringStatus::workLimit, {}};
        if (index >= actors.size() || (previous && index <= *previous))
            return {SteeringStatus::invalidInput, {}};
        const auto& member = actors[index];
        if (!member.observation.body.value || !member.observation.state.position.finite())
            return {SteeringStatus::invalidInput, {}};
        if (member.observation.time != expected.steering.time)
            return {SteeringStatus::staleTarget, {}};
        if (member.knowledge == NeighborKnowledge::positionOnly)
            return {SteeringStatus::missingTargetMotion, {}};
        if (member.knowledge != NeighborKnowledge::linearVelocity
            || !member.observation.state.velocity.finite())
            return {SteeringStatus::invalidInput, {}};
        position.offer(member.observation.state.position);
        velocity.offer(member.observation.state.velocity);
        previous = index;
    }
    const auto epoch = expected.steering;
    return {
        SteeringStatus::ready,
        SteeringTargetObservation{*position.value,
                                  SteeringTargetMotion{*velocity.value,
                                                       epoch.frame,
                                                       expected.formation,
                                                       epoch.time,
                                                       epoch.time,
                                                       SteeringTargetTimeModel::instantaneous}}};
}
} // namespace rgn
