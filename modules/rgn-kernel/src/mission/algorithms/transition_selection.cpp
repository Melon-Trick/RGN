// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/instance_storage.h"

namespace rgn::mission_detail {
namespace {
class ObservationSource final : public ConditionSource {
public:
    ObservationSource(MissionObservation& observation, const MissionObservationView& view)
        : observation_(observation), view_(view) {}

    ConditionReading read(PredicateId id, WorkContext& context) override {
        return observation_.read(id, view_, context);
    }

private:
    MissionObservation& observation_;
    const MissionObservationView& view_;
};

ConditionTruth matchValue(const TransitionEntry& entry,
                          const InstanceStorage& instance,
                          const MissionEvent& event) noexcept {
    if (!entry.transition.match)
        return ConditionTruth::trueValue;
    const auto& expected = entry.transition.match->equals;
    if (entry.matchFact) {
        const auto& fact = instance.facts[*entry.matchFact];
        if (!fact)
            return ConditionTruth::unknown;
        return *fact == expected ? ConditionTruth::trueValue : ConditionTruth::falseValue;
    }
    return event.value == expected ? ConditionTruth::trueValue : ConditionTruth::falseValue;
}
OrderedSelection selectFromState(std::size_t state,
                                 const InstanceStorage& instance,
                                 const MissionEvent& event,
                                 ObservationSource& source,
                                 WorkContext& context,
                                 std::size_t& peakScratchBytes) noexcept {
    const auto& transitions = instance.machine->transitions;
    // T transitions and K candidates for this key: O(log T + K) dispatch
    // time and O(1) index/snapshot scratch. Predicate evaluation adds O(V)
    // for visited condition nodes and peak O(D) for the deepest visited
    // condition. The host's reads are metered separately in that same context.
    if (!context.work.consume(2 * std::bit_width(transitions.size()) + 1))
        return {DecisionStatus::workLimit, {}};
    const auto key = std::pair{instance.machine->states[state].id, event.id};
    const auto candidates = std::ranges::equal_range(transitions, key, {}, &TransitionEntry::key);
    const auto first = static_cast<std::size_t>(candidates.begin() - transitions.begin());
    const auto last = static_cast<std::size_t>(candidates.end() - transitions.begin());
    return selectOrdered(first, last, [&](auto index) {
        if (!context.work.consume(1))
            return ConditionReading{DecisionStatus::workLimit, {}};
        const auto& candidate = transitions[index];
        const auto truth = matchValue(candidate, instance, event);
        if (truth != ConditionTruth::trueValue || !candidate.transition.guard)
            return ConditionReading{DecisionStatus::ready, truth};
        const auto evaluated =
            candidate.transition.guard->evaluate(source, context, {instance.maximumScratchBytes});
        peakScratchBytes = std::max(peakScratchBytes, evaluated.statistics.peakScratchBytes);
        return evaluated.result;
    });
}
}

TransitionSelection selectTransition(const InstanceStorage& instance,
                                     const MissionObservationView& view,
                                     MissionObservation& observation,
                                     WorkContext& context) noexcept {
    ObservationSource source(observation, view);
    std::size_t peakScratchBytes{};
    // For H active states, T transitions and K visited candidates, lookup
    // and scan cost O(H log T + K). The leaf and its nearest ancestors are
    // examined lazily with constant scratch outside guard evaluation.
    for (auto state = instance.active; state != noState; state = instance.machine->parent(state)) {
        const auto selected =
            selectFromState(state, instance, view.event, source, context, peakScratchBytes);
        if (selected.status != DecisionStatus::ready || selected.index)
            return {selected, peakScratchBytes};
    }
    return {{DecisionStatus::ready, {}}, peakScratchBytes};
}
}
