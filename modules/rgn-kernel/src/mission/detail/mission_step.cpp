// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "mission_step.h"

namespace rgn::mission_detail {
PreparedMissionStep prepareMissionStep(const InstanceStorage& instance,
                                       const MissionObservationView& view,
                                       MissionObservation& observation,
                                       std::size_t firedTimer,
                                       WorkContext& context) noexcept {
    const auto [selection, scratch] = selectTransition(instance, view, observation, context);
    PreparedMissionStep prepared{selection.status,
                                 selection.index ? &instance.machine->transitions[*selection.index]
                                                 : nullptr,
                                 {},
                                 scratch};
    if (prepared.status != DecisionStatus::ready)
        return prepared;
    const auto* transition = prepared.transition;
    const auto writes = transition ? transition->lastWrite - transition->firstWrite : 0;
    if (!context.work.consume(writes + 1)) {
        prepared.status = DecisionStatus::workLimit;
        return prepared;
    }
    if (transition) {
        prepared.stateChange = prepareStateChange(instance, *transition, context.work);
        if (!prepared.stateChange) {
            prepared.status = DecisionStatus::workLimit;
            return prepared;
        }
    }
    prepared.status =
        prepareTimers(instance, prepared.stateChange, firedTimer, view.time, context.work);
    return prepared;
}

void publishMissionStep(InstanceStorage& instance,
                        const PreparedMissionStep& prepared,
                        std::size_t firedTimer,
                        MissionTime time) noexcept {
    // W prevalidated writes: O(W) time and O(1) scratch. Fixed-size value
    // copies cannot throw, and no callback runs after this commit boundary.
    if (const auto* transition = prepared.transition) {
        for (auto index = transition->firstWrite; index < transition->lastWrite; ++index) {
            const auto& write = instance.machine->writes[index];
            instance.facts[write.slot] = write.write.value;
        }
        commitStateChange(instance, *prepared.stateChange);
    }
    commitTimers(instance, prepared.stateChange, firedTimer, time);
    instance.time = time;
}
}
