// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_sequence.h>
#include "../support/quota_resource.h"
#include "../support/binary_cost.h"
#include <cmath>
#include <vector>

namespace rgn {
namespace {
struct Failure {
    MovementStatus status;
    MovementRefusal refusal{MovementRefusal::none};
};
void require(bool value, MovementStatus status) {
    if (!value)
        throw Failure{status};
}
bool finite(const MovementState& state) {
    return state.position.finite() && state.velocity.finite();
}
bool valid(MovementRefusal refusal) {
    return static_cast<unsigned>(refusal) <= static_cast<unsigned>(MovementRefusal::endpoint);
}
bool valid(MovementStatus status) {
    switch (status) {
        case MovementStatus::ready:
        case MovementStatus::refused:
        case MovementStatus::unsupported:
        case MovementStatus::invalidInput:
        case MovementStatus::invalidSettings:
        case MovementStatus::stale:
        case MovementStatus::workLimit:
        case MovementStatus::memoryLimit:
        case MovementStatus::allocationFailure:
        case MovementStatus::callbackFailure:
        case MovementStatus::numericRange:
        case MovementStatus::missingData:
        case MovementStatus::phaseLimit:
            return true;
    }
    return false;
}
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
class Sequence final : public MovementSequence {
public:
    Sequence(MovementSequenceRequest request,
             SourceRevision revision,
             SourceRevision source,
             std::optional<SourceRevision> queries,
             std::size_t bytes,
             std::pmr::memory_resource& upstream)
        : request_(request), revision_(revision), source_(source), queries_(queries),
          memory(bytes, upstream), items(&memory) {}
    std::span<const PreparedMovementPhase> phases() const noexcept override {
        return items;
    }
    const MovementSequenceRequest& request() const noexcept override {
        return request_;
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    SourceRevision sourceRevision() const noexcept override {
        return source_;
    }
    std::optional<SourceRevision> queryRevision() const noexcept override {
        return queries_;
    }
    double duration() const noexcept override {
        return time;
    }
    double cost() const noexcept override {
        return objective;
    }
    MovementSequenceRequest request_;
    SourceRevision revision_, source_;
    std::optional<SourceRevision> queries_;
    detail::QuotaResource memory;
    std::pmr::vector<PreparedMovementPhase> items;
    double time{}, objective{};
};
} // namespace
MovementSequenceBuilder&
MovementSequenceBuilder::phases(std::span<const MovementPhase> phases) noexcept {
    phases_ = phases;
    phasesSelected_ = true;
    return *this;
}
MovementSequenceBuilder& MovementSequenceBuilder::checks(MovementChecks checks) noexcept {
    checks_ = checks;
    return *this;
}
MovementSequenceBuilder& MovementSequenceBuilder::limits(MovementSequenceLimits limits) noexcept {
    limits_ = limits;
    return *this;
}
MovementSequencePreparation
MovementSequenceBuilder::prepare(MovementSequenceRequest request,
                                 MovementWorld& world,
                                 MovementEndpointQueries* queries,
                                 SourceRevision revision,
                                 WorkBudget& work,
                                 std::pmr::memory_resource& upstream) const {
    MovementSequencePreparation result{
        MovementStatus::invalidSettings, MovementRefusal::none, {}, {}};
    if (busy_) {
        fault_ = MovementStatus::invalidInput;
        result.status = fault_;
        return result;
    }
    busy_ = true;
    Leave leave{busy_};
    const auto before = work.used();
    detail::QuotaResource scratch(limits_ ? limits_->maximumScratchBytes : 0, upstream);
    WorkContext context{work, scratch};
    std::unique_ptr<Sequence> sequence;
    const auto source = world.revision();
    const auto querySource = queries ? std::optional{queries->revision()} : std::nullopt;
    const auto healthy = [&] {
        require(!work.exhausted(), MovementStatus::workLimit);
        require(!scratch.exhausted() && (!sequence || !sequence->memory.exhausted()),
                MovementStatus::memoryLimit);
        require(!scratch.allocationFailed() && (!sequence || !sequence->memory.allocationFailed()),
                MovementStatus::allocationFailure);
        require(fault_ == MovementStatus::ready, fault_);
        require(world.revision() == source && (!queries || queries->revision() == *querySource),
                MovementStatus::stale);
    };
    try {
        healthy();
        require(phasesSelected_ && checks_ && limits_, MovementStatus::invalidSettings);
        require(std::isfinite(checks_->positionTolerance) && checks_->positionTolerance >= 0
                    && std::isfinite(checks_->velocityTolerance) && checks_->velocityTolerance >= 0,
                MovementStatus::invalidSettings);
        require(finite(request.initial) && finite(request.terminal), MovementStatus::invalidInput);
        require(phases_.size() <= limits_->maximumPhases, MovementStatus::phaseLimit);
        require(work.consume(1), MovementStatus::workLimit);
        sequence = std::make_unique<Sequence>(
            request, revision, source, querySource, limits_->maximumRetainedBytes, upstream);
        std::pmr::vector<SourceRevision> models(&scratch);
        require(phases_.size() <= models.max_size() && phases_.size() <= sequence->items.max_size(),
                MovementStatus::phaseLimit);
        models.reserve(phases_.size());
        sequence->items.reserve(phases_.size());
        // P phases: O(P) own preparation work plus endpoint/model/world costs.
        // Snapshot all model epochs BEFORE callbacks; one final O(P) scan detects
        // mutation of an earlier phase without O(P^2) rescans at every junction.
        // O(P) scratch snapshots + O(P) retained candidates/model references,
        // no world/sample copy. Both allocations and preparation arenas are capped;
        // configured model controls, fixed sequence control and allocator costs separate.
        for (const auto& phase : phases_) {
            require(work.consume(1), MovementStatus::workLimit);
            require(bool(phase.model), MovementStatus::invalidSettings);
            require(std::isfinite(phase.duration) && phase.duration > 0,
                    MovementStatus::invalidSettings);
            require(!(phase.target && phase.endpoint), MovementStatus::invalidSettings);
            require(!phase.endpoint || finite(*phase.endpoint), MovementStatus::invalidInput);
            models.push_back(phase.model->revision());
            healthy();
        }
        auto initial = request.initial;
        detail::BinaryCost objective(0);
        for (std::size_t index = 0; index < phases_.size(); ++index) {
            const auto& phase = phases_[index];
            require(work.consume(1), MovementStatus::workLimit);
            require(phase.model->revision() == models[index], MovementStatus::stale);
            const auto end = sequence->time + phase.duration;
            require(std::isfinite(end) && end > sequence->time, MovementStatus::numericRange);
            auto terminal = phase.endpoint.value_or(request.terminal);
            if (phase.target) {
                if (!queries)
                    throw Failure{MovementStatus::unsupported, MovementRefusal::capability};
                const MovementEndpointContext endpoint{
                    request, initial, index, sequence->time, phase.duration};
                const auto resolved = queries->resolve(*phase.target, endpoint, context);
                healthy();
                require(valid(resolved.status) && valid(resolved.refusal),
                        MovementStatus::invalidInput);
                if (resolved.status != MovementStatus::ready)
                    throw Failure{resolved.status, resolved.refusal};
                require(resolved.refusal == MovementRefusal::none && resolved.state
                            && finite(*resolved.state),
                        MovementStatus::invalidInput);
                terminal = *resolved.state;
            }
            require(phase.model->revision() == models[index], MovementStatus::stale);
            const auto prepared = prepareMovement(*phase.model,
                                                  {initial, terminal, request.body, phase.duration},
                                                  world,
                                                  *checks_,
                                                  work,
                                                  scratch);
            healthy();
            if (prepared.status != MovementStatus::ready)
                throw Failure{prepared.status, prepared.refusal};
            require(prepared.candidate && prepared.candidate->modelRevision() == models[index]
                        && prepared.candidate->sourceRevision() == source,
                    MovementStatus::stale);
            const auto cost =
                detail::BinaryCost::sum(objective, prepared.candidate->program().cost, scratch);
            require(bool(cost), MovementStatus::numericRange);
            sequence->items.push_back({phase.model, *prepared.candidate, sequence->time, end});
            sequence->time = end;
            objective = *cost;
            sequence->objective = objective.rounded();
            initial = terminal;
        }
        if (initial != request.terminal)
            throw Failure{MovementStatus::refused, MovementRefusal::endpoint};
        for (std::size_t index = 0; index < phases_.size(); ++index) {
            require(work.consume(1), MovementStatus::workLimit);
            require(phases_[index].model->revision() == models[index], MovementStatus::stale);
            healthy();
        }
        healthy();
        result.status = MovementStatus::ready;
    } catch (Failure failure) {
        result.status = failure.status;
        result.refusal = failure.refusal;
    } catch (const std::bad_alloc&) {
        result.status = MovementStatus::allocationFailure;
    } catch (...) {
        result.status = MovementStatus::callbackFailure;
    }
    try {
        healthy();
    } catch (Failure failure) {
        result.status = failure.status;
        result.refusal = failure.refusal;
    }
    result.statistics.work = work.used() - before;
    result.statistics.peakScratchBytes = scratch.peak();
    if (sequence) {
        result.statistics.preparedPhases = sequence->items.size();
        result.statistics.peakRetainedBytes = sequence->memory.peak();
    }
    if (result.status == MovementStatus::ready) {
        result.statistics.residentBytes = sequence->memory.resident();
        result.statistics.controlBytes = sizeof(Sequence);
        result.sequence = std::move(sequence);
    }
    if (result.status != MovementStatus::refused && result.status != MovementStatus::unsupported)
        result.refusal = MovementRefusal::none;
    return result;
}
} // namespace rgn
