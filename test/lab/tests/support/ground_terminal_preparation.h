#pragma once

#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <tuple>
#include <utility>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/command_sequence_choice.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "ground_terminal_candidate.h"

namespace rgn::test_lab::test::ground {
// One completed candidate assessment, not an Admission or execution grant.
// Index identifies the caller's ordered tuple; counts include the independently
// rechecked selected control. The certificate owns its original refusal facts.
// Emitted synchronously AFTER assessment and BEFORE selecting/continuing. The
// borrowed event lasts only through delivery; an observer may retain a copy.
// Observer must not mutate/reenter the source/World/preparer. Throwing aborts
// preparation with its original error and already charged work, without retry.
// No event is invented when preparation itself throws before an assessment.
struct GroundTerminalFamilyAssessment {
    std::size_t familyIndex;
    std::size_t evaluations;
    std::size_t cumulativeEvaluations;
    physics_detail::PhysicsContinuationCertificate certificate;
};
// Same synchronous family facts as preparation; report only, never an admission
// or a retained source. The composing caller owns the stream through delivery.
// Preserve stream/error behavior and observer ordering; no branch/World access.
struct GroundTerminalFamilyReporter {
    std::ostream& output;
    void operator()(const GroundTerminalFamilyAssessment& event) const {
        output << "ground_journey_terminal_family index=" << event.familyIndex
               << " accepted=" << event.certificate.accepted()
               << " cause=" << static_cast<int>(event.certificate.failure)
               << " samples=" << event.evaluations
               << " total_samples=" << event.cumulativeEvaluations << '\n';
    }
};

template <class Observer>
concept GroundTerminalFamilyObserver =
    requires(const Observer& observer, const GroundTerminalFamilyAssessment& event) {
        { observer(event) } -> std::same_as<void>;
    };

// Explicit ordered composition of candidate preparation, BEFORE Admission. No
// case identities, implicit runtime fallback, actual apply or execution retry.
// Every prototype has the SAME positive count/interval, validated before any
// search. Each search reuses the original branch capture and cumulative ledger;
// only a complete certificate selects a candidate. First accepted short-circuits.
// If all certificates refuse, retain the FIRST candidate/refusal plus cumulative
// evaluations. Later factual refusals remain available through ordered events.
// Backend/work/factory/observer errors propagate immediately, never selecting
// another family or refunding work. Caller serializes source/profile/support
// for this call; actual execution must still revalidate source and permission.
//
// For F families, N common steps and E_i evaluations: O(sum(E_i)*N) replay
// orchestration plus each EXISTING search's scalar cost; no new search kernel.
// Caller owns sum(V_i) prototype values; local/result O(max(V_i)) sequence storage
// plus fixed certificates, O(F) template expansion, no own heap allocation.
// Alternative construction/access, backend, observers, allocations/reclamation
// and diagnostics retain their declared costs. No performance gain claimed.
template <physics_detail::LinearPhysicsBranch Branch,
          GroundTerminalFamilyObserver Observer,
          physics_detail::PhysicsControlSequence... Sequences>
    requires(sizeof...(Sequences) > 0)
[[nodiscard]] GroundTerminalCandidate<physics_detail::PhysicsSequenceChoice<Sequences...>>
prepareFirstCertifiedGroundTerminal(Branch& branch,
                                    const GroundTerminalInput& input,
                                    const std::tuple<Sequences...>& prototypes,
                                    const Observer& observer) {
    const bool valid =
        std::apply([](const auto&... sequence) { return (sequence.valid() && ...); }, prototypes);
    if (!valid)
        throw std::invalid_argument("invalid terminal candidate family settings");
    const auto count = std::get<0>(prototypes).size();
    const auto interval = std::get<0>(prototypes).interval();
    const bool sameGrid = std::apply(
        [&](const auto&... sequence) {
            return ((sequence.size() == count && sequence.interval() == interval) && ...);
        },
        prototypes);
    if (!sameGrid || count == 0 || !std::isfinite(interval) || interval <= 0)
        throw std::invalid_argument("terminal candidate families require the same explicit grid");
    using Choice = physics_detail::PhysicsSequenceChoice<Sequences...>;
    std::optional<GroundTerminalCandidate<Choice>> result;
    std::size_t evaluations{};
    const auto assess = [&]<std::size_t Index>() {
        const auto candidate = prepareGroundTerminal(branch, input, std::get<Index>(prototypes));
        if (candidate.evaluations > std::numeric_limits<std::size_t>::max() - evaluations)
            throw std::overflow_error("terminal family evaluation count exhausted");
        evaluations += candidate.evaluations;
        observer(GroundTerminalFamilyAssessment{
            Index, candidate.evaluations, evaluations, candidate.certificate});
        if (!result || candidate.certificate.accepted())
            result.emplace(
                GroundTerminalCandidate<Choice>{Choice::template from<Index>(candidate.sequence),
                                                candidate.certificate,
                                                evaluations});
        else
            result->evaluations = evaluations;
        return !candidate.certificate.accepted();
    };
    [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
        static_cast<void>((assess.template operator()<Indices>() && ...));
    }(std::index_sequence_for<Sequences...>{});
    return *result;
}
} // namespace rgn::test_lab::test::ground
