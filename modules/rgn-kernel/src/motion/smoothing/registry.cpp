// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/smoothing.h>
#include "builtins.h"
#include "../../support/quota_resource.h"
#include "../../support/binary_cost.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rgn {
namespace {
struct Failure {
    MovementStatus status;
    MovementRefusal refusal{MovementRefusal::none};
};
void require(bool condition, MovementStatus status) {
    if (!condition)
        throw Failure{status};
}
void checkResources(MovementStatus fault,
                    const WorkBudget& work,
                    const detail::QuotaResource& memory) {
    require(fault == MovementStatus::ready, fault);
    require(!work.exhausted(), MovementStatus::workLimit);
    require(!memory.exhausted(), MovementStatus::memoryLimit);
    require(!memory.allocationFailed(), MovementStatus::allocationFailure);
}
bool known(MovementStatus value) {
    return static_cast<unsigned>(value) <= static_cast<unsigned>(MovementStatus::phaseLimit);
}
bool finite(const MovementState& state) {
    return state.position.finite() && state.velocity.finite();
}
bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}
bool compatible(const MovementProgram& a, const MovementProgram& b) {
    return a.contact == b.contact && a.priority == b.priority && a.extension == b.extension;
}
struct Selection {
    std::size_t end;
    double cost;
};
class Pass final : public SmoothingPass {
public:
    Pass(const MovementSequence& input,
         SmoothingPermissions permissions,
         const SmoothingSettings& settings,
         MovementWorld& world,
         MovementEndpointQueries* queries,
         MovementChecks checks,
         WorkBudget& work,
         detail::QuotaResource& memory,
         MovementStatus& fault,
         SmoothingStatistics& statistics)
        : input_(input), permissions_(permissions), settings_(settings), world_(world),
          queries_(queries), checks_(checks), context_{work, memory}, memory_(memory),
          fault_(fault), statistics_(statistics), source_(world.revision()),
          query_(input.queryRevision()), inputRevision_(input.revision()), models_(&memory),
          epochs_(&memory), ends_(&memory), selected_(&memory), output_(&memory) {}
    std::span<const PreparedMovementPhase> phases() const noexcept override {
        return input_.phases();
    }
    std::size_t position() const noexcept override {
        return selected_.empty() ? 0 : selected_.back().end;
    }
    std::size_t windowEnd() const noexcept override {
        const auto first = position();
        return first < ends_.size() ? first + std::min(ends_[first] - first, settings_.maximumSpan)
                                    : first;
    }
    std::size_t attemptsRemaining() const noexcept override {
        return settings_.maximumAttempts - statistics_.attempts;
    }
    void health() {
        checkResources(fault_, context_.work, memory_);
        require(bool(query_) == bool(queries_), MovementStatus::invalidInput);
        require(input_.revision() == inputRevision_ && input_.sourceRevision() == source_
                    && input_.queryRevision() == query_ && world_.revision() == source_
                    && (!queries_ || queries_->revision() == *query_),
                MovementStatus::stale);
    }
    void charge() {
        require(context_.work.consume(1), MovementStatus::workLimit);
        health();
    }
    detail::BinaryCost sum(std::size_t first, std::size_t end) {
        detail::BinaryCost cost(0);
        for (auto i = first; i < end; ++i) {
            charge();
            const auto next =
                detail::BinaryCost::sum(cost, phases()[i].candidate.program().cost, memory_);
            require(bool(next), MovementStatus::numericRange);
            cost = *next;
        }
        return cost;
    }
    void epochs() {
        for (std::size_t i = 0; i < phases().size(); ++i) {
            charge();
            require(phases()[i].model->revision() == epochs_[i], MovementStatus::stale);
        }
    }
    void initialize(MovementSequenceLimits limits) {
        health();
        require(bool(query_) == bool(queries_), MovementStatus::invalidInput);
        require(permissions_.input == inputRevision_, MovementStatus::stale);
        require(input_.sourceRevision() == source_, MovementStatus::stale);
        require(phases().size() <= limits.maximumPhases, MovementStatus::phaseLimit);
        require(permissions_.models.size() <= settings_.maximumModels
                    && permissions_.fixedJunctions.size() <= settings_.maximumFixedJunctions,
                MovementStatus::phaseLimit);
        require(phases().size() <= epochs_.max_size() && phases().size() <= ends_.max_size()
                    && phases().size() <= selected_.max_size()
                    && phases().size() <= output_.max_size()
                    && permissions_.models.size() <= models_.max_size(),
                MovementStatus::phaseLimit);
        require(nonnegative(checks_.positionTolerance) && nonnegative(checks_.velocityTolerance),
                MovementStatus::invalidSettings);
        const auto& request = input_.request();
        require(finite(request.initial) && finite(request.terminal), MovementStatus::invalidInput);
        require(nonnegative(input_.duration()) && nonnegative(input_.cost()),
                MovementStatus::invalidInput);
        models_.reserve(permissions_.models.size());
        for (const auto& model : permissions_.models) {
            charge();
            require(bool(model), MovementStatus::invalidInput);
            models_.push_back(model.get());
        }
        const auto less = [this](const MovementModel* a, const MovementModel* b) {
            charge();
            return std::less<const MovementModel*>{}(a, b);
        };
        std::sort(models_.begin(), models_.end(), less);
        for (std::size_t i = 1; i < models_.size(); ++i) {
            charge();
            require(models_[i] != models_[i - 1], MovementStatus::invalidInput);
        }
        std::size_t previous{};
        for (const auto index : permissions_.fixedJunctions) {
            charge();
            require(index > previous && index < phases().size(), MovementStatus::invalidInput);
            previous = index;
        }
        epochs_.reserve(phases().size());
        ends_.resize(phases().size());
        selected_.reserve(phases().size());
        output_.reserve(phases().size());
        auto state = request.initial;
        double time{};
        for (const auto& phase : phases()) {
            charge();
            require(bool(phase.model), MovementStatus::invalidInput);
            const auto& r = phase.candidate.request();
            require(finite(r.initial) && finite(r.terminal) && r.initial == state
                        && r.body.value == request.body.value,
                    MovementStatus::invalidInput);
            require(phase.begin == time && std::isfinite(r.duration) && r.duration > 0
                        && phase.end == time + r.duration && phase.end > time,
                    MovementStatus::invalidInput);
            require(nonnegative(phase.candidate.program().cost), MovementStatus::invalidInput);
            require(phase.candidate.sourceRevision() == source_
                        && phase.candidate.modelRevision() == phase.model->revision(),
                    MovementStatus::stale);
            epochs_.push_back(phase.model->revision());
            state = r.terminal;
            time = phase.end;
        }
        require(state == request.terminal && time == input_.duration(),
                MovementStatus::invalidInput);
        require(sum(0, phases().size()).rounded() == input_.cost(), MovementStatus::invalidInput);
        // P phases, M models and F fences: O(M log(M+1) + P log(M+1) + P
        // + F) setup time, O(P+M) scratch. One backwards pass caches eligible
        // run ends rather than repeatedly scanning runs for every failed trial.
        // Shared input/model/world storage is not copied; callbacks, allocators
        // and exact price arithmetic are additional costs. All arrays are capped.
        auto fence = permissions_.fixedJunctions.size();
        for (auto i = phases().size(); i-- > 0;) {
            charge();
            const auto& a = phases()[i];
            ends_[i] = i + 1;
            const bool fixed = fence && permissions_.fixedJunctions[fence - 1] == i + 1;
            if (fixed)
                --fence;
            if (i + 1 == phases().size() || fixed)
                continue;
            const auto& b = phases()[i + 1];
            if (a.model.get() == b.model.get()
                && std::binary_search(models_.begin(), models_.end(), a.model.get(), less)
                && a.candidate.program().terminalVelocityChange == Vec3{}
                && b.candidate.program().initialVelocityChange == Vec3{}
                && compatible(a.candidate.program(), b.candidate.program()))
                ends_[i] = ends_[i + 1];
        }
        epochs();
        health();
    }
    void append(std::size_t end, double duration, double cost) {
        const auto first = position();
        const auto& phase = phases()[first];
        output_.push_back(
            {phase.model, {}, duration, phases()[end - 1].candidate.request().terminal});
        selected_.push_back({end, cost});
    }
    SmoothingTrial shortcut(std::size_t end) override {
        if (active_) {
            fault_ = MovementStatus::invalidInput;
            return {fault_, false};
        }
        active_ = true;
        struct Leave {
            bool& active;
            ~Leave() {
                active = false;
            }
        } leave{active_};
        try {
            charge();
            const auto first = position();
            require(first < phases().size() && end > first + 1 && end <= windowEnd(),
                    MovementStatus::invalidInput);
            require(attemptsRemaining() > 0, MovementStatus::workLimit);
            ++statistics_.attempts;
            const auto& a = phases()[first];
            const auto& b = phases()[end - 1];
            const auto duration = b.end - a.begin;
            require(std::isfinite(duration) && duration > 0 && a.begin + duration == b.end,
                    MovementStatus::numericRange);
            const auto prepared = prepareMovement(*a.model,
                                                  {a.candidate.request().initial,
                                                   b.candidate.request().terminal,
                                                   input_.request().body,
                                                   duration},
                                                  world_,
                                                  checks_,
                                                  context_.work,
                                                  memory_);
            health();
            if (prepared.status == MovementStatus::refused
                || prepared.status == MovementStatus::unsupported)
                return {MovementStatus::ready, false};
            if (prepared.status != MovementStatus::ready)
                throw Failure{prepared.status, prepared.refusal};
            require(bool(prepared.candidate), MovementStatus::invalidInput);
            const auto& program = prepared.candidate->program();
            if (!compatible(program, a.candidate.program())
                || program.initialVelocityChange != a.candidate.program().initialVelocityChange
                || program.terminalVelocityChange != b.candidate.program().terminalVelocityChange)
                return {MovementStatus::ready, false};
            const auto price = sum(first, end);
            if (detail::BinaryCost(program.cost) > price)
                return {MovementStatus::ready, false};
            append(end, duration, program.cost);
            ++statistics_.shortcuts;
            return {MovementStatus::ready, true};
        } catch (Failure failure) {
            fault_ = failure.status;
            return {fault_, false};
        } catch (const std::bad_alloc&) {
            fault_ = memory_.exhausted() ? MovementStatus::memoryLimit
                                         : MovementStatus::allocationFailure;
            return {fault_, false};
        } catch (...) {
            fault_ = MovementStatus::callbackFailure;
            return {fault_, false};
        }
    }
    MovementStatus keep() override {
        if (active_) {
            fault_ = MovementStatus::invalidInput;
            return fault_;
        }
        try {
            charge();
            const auto first = position();
            require(first < phases().size(), MovementStatus::invalidInput);
            if (!attemptsRemaining() && windowEnd() > first + 1)
                statistics_.attemptLimited = true;
            append(first + 1,
                   phases()[first].candidate.request().duration,
                   phases()[first].candidate.program().cost);
            return MovementStatus::ready;
        } catch (Failure failure) {
            fault_ = failure.status;
        } catch (const std::bad_alloc&) {
            fault_ = memory_.exhausted() ? MovementStatus::memoryLimit
                                         : MovementStatus::allocationFailure;
        } catch (...) {
            fault_ = MovementStatus::callbackFailure;
        }
        return fault_;
    }
    void verify(const MovementSequence& result, std::span<std::size_t> mappedFences) {
        require(result.phases().size() == selected_.size(), MovementStatus::invalidInput);
        std::size_t first{}, fence{};
        for (std::size_t i = 0; i < selected_.size(); ++i) {
            charge();
            const auto& oldFirst = phases()[first];
            const auto& oldLast = phases()[selected_[i].end - 1];
            const auto& actual = result.phases()[i];
            const auto& p = actual.candidate.program();
            require(
                actual.model.get() == oldFirst.model.get() && actual.begin == oldFirst.begin
                    && actual.end == oldLast.end
                    && actual.candidate.request().initial == oldFirst.candidate.request().initial
                    && actual.candidate.request().terminal == oldLast.candidate.request().terminal
                    && p.cost == selected_[i].cost && compatible(p, oldFirst.candidate.program())
                    && p.initialVelocityChange == oldFirst.candidate.program().initialVelocityChange
                    && p.terminalVelocityChange
                           == oldLast.candidate.program().terminalVelocityChange,
                MovementStatus::invalidInput);
            first = selected_[i].end;
            // The sorted boundary list can be overwritten in place: each
            // entry is read once before replacement. This adds O(P) time
            // within the existing verification and O(1) local storage.
            if (fence < mappedFences.size() && permissions_.fixedJunctions[fence] == first) {
                mappedFences[fence] = i + 1;
                ++fence;
            }
        }
        require(fence == mappedFences.size() && first == phases().size()
                    && result.duration() == input_.duration(),
                MovementStatus::invalidInput);
        epochs();
        health();
    }
    std::span<const MovementPhase> output() const noexcept {
        return output_;
    }

private:
    const MovementSequence& input_;
    SmoothingPermissions permissions_;
    const SmoothingSettings& settings_;
    MovementWorld& world_;
    MovementEndpointQueries* queries_;
    MovementChecks checks_;
    WorkContext context_;
    detail::QuotaResource& memory_;
    MovementStatus& fault_;
    SmoothingStatistics& statistics_;
    SourceRevision source_;
    std::optional<SourceRevision> query_;
    SourceRevision inputRevision_;
    bool active_{};
    std::pmr::vector<const MovementModel*> models_;
    std::pmr::vector<SourceRevision> epochs_;
    std::pmr::vector<std::size_t> ends_;
    std::pmr::vector<Selection> selected_;
    std::pmr::vector<MovementPhase> output_;
};
}
bool validSmoothingSettings(const SmoothingSettings& settings) noexcept {
    return settings.maximumSpan >= 2
           && (settings.chain.empty()
                   ? !settings.strategy.empty()
                   : settings.strategy.empty() && settings.chain.size() <= settings.maximumPasses
                         && std::ranges::none_of(settings.chain, &std::string::empty));
}
bool smoothingKeysFit(const SmoothingSettings& settings, std::size_t maximum) noexcept {
    return std::ranges::all_of(settings.strategies(),
                               [maximum](const auto& key) { return key.size() <= maximum; });
}
SmoothingRegistry::SmoothingRegistry() {
    functions_.emplace(smoothingAlgorithms::greedyShortcut, smoothing_detail::greedyShortcut);
}
bool SmoothingRegistry::add(std::string key, SmoothingFunction function) {
    if (busy_) {
        fault_ = MovementStatus::invalidInput;
        return false;
    }
    return !key.empty() && function
           && functions_.emplace(std::move(key), std::move(function)).second;
}
SmoothingPreparation SmoothingRegistry::prepare(const MovementSequence& input,
                                                SmoothingPermissions permissions,
                                                const SmoothingSettings& settings,
                                                MovementWorld& world,
                                                MovementEndpointQueries* queries,
                                                MovementChecks checks,
                                                MovementSequenceLimits limits,
                                                SourceRevision revision,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& upstream) const {
    SmoothingPreparation result;
    auto& report = result.report;
    report.input = input.revision();
    report.output = revision;
    report.permissions = permissions.revision;
    if (busy_) {
        fault_ = MovementStatus::invalidInput;
        report.status = fault_;
        return result;
    }
    busy_ = true;
    fault_ = MovementStatus::ready;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    const auto before = work.used();
    detail::QuotaResource memory(settings.maximumScratchBytes, upstream);
    const auto query = input.queryRevision();
    const auto source = input.sourceRevision();
    const auto healthy = [&] {
        checkResources(fault_, work, memory);
        require(bool(query) == bool(queries), MovementStatus::invalidInput);
        require(input.revision() == report.input && input.sourceRevision() == source
                    && input.queryRevision() == query && world.revision() == source
                    && (!queries || queries->revision() == *query),
                MovementStatus::stale);
    };
    try {
        healthy();
        require(validSmoothingSettings(settings), MovementStatus::invalidSettings);
        require(revision != report.input, MovementStatus::invalidInput);
        require(permissions.input == report.input, MovementStatus::stale);
        const auto strategies = settings.strategies();
        for (const auto& key : strategies) {
            require(work.consume(1), MovementStatus::workLimit);
            if (!functions_.contains(key))
                throw Failure{MovementStatus::unsupported, MovementRefusal::capability};
        }
        report.inputCost = input.cost();
        {
            // P live input/output phases and F protected junctions. Keep at
            // most two private stage sequences during a handover. Their
            // variable storage and the O(F) ordinal map share the pass
            // scratch quota. Sequence control objects remain fixed overhead.
            // No trajectory copy or O(number of passes) retained history.
            std::pmr::vector<std::size_t> mapped(&memory);
            if (strategies.size() > 1) {
                require(permissions.fixedJunctions.size() <= settings.maximumFixedJunctions
                            && permissions.fixedJunctions.size() <= mapped.max_size(),
                        MovementStatus::phaseLimit);
                mapped.resize(permissions.fixedJunctions.size());
            }
            std::unique_ptr<MovementSequence> intermediate;
            for (const auto& key : strategies) {
                const auto& current = intermediate ? *intermediate : input;
                const bool last = report.statistics.completedPasses + 1 == strategies.size();
                auto prepared = [&] {
                    Pass pass(current,
                              permissions,
                              settings,
                              world,
                              queries,
                              checks,
                              work,
                              memory,
                              fault_,
                              report.statistics);
                    pass.initialize(limits);
                    {
                        std::pmr::monotonic_buffer_resource local(&memory);
                        WorkContext context{work, local};
                        const auto status = functions_.find(key)->second(pass, context);
                        pass.health();
                        require(known(status), MovementStatus::invalidInput);
                        require(status == MovementStatus::ready, status);
                    }
                    require(pass.position() == current.phases().size(),
                            MovementStatus::invalidInput);
                    pass.epochs();
                    pass.health();
                    auto stageLimits = limits;
                    const auto scratchRemaining = settings.maximumScratchBytes - memory.resident();
                    stageLimits.maximumScratchBytes =
                        std::min(limits.maximumScratchBytes, scratchRemaining);
                    stageLimits.maximumRetainedBytes =
                        last ? std::min(limits.maximumRetainedBytes, settings.maximumOutputBytes)
                             : scratchRemaining;
                    // Only the final stage escapes. Earlier materializations
                    // use the reserved output stamp privately and borrow the
                    // enclosing scratch resource until their retirement.
                    auto stage = MovementSequenceBuilder()
                                     .phases(pass.output())
                                     .checks(checks)
                                     .limits(stageLimits)
                                     .prepare(current.request(),
                                              world,
                                              queries,
                                              revision,
                                              work,
                                              last ? upstream : memory);
                    if (last) {
                        report.statistics.sequence = stage.statistics;
                        report.statistics.peakScratchBytes =
                            memory.resident() + stage.statistics.peakScratchBytes;
                    }
                    pass.health();
                    if (stage.status != MovementStatus::ready)
                        throw Failure{stage.status, stage.refusal};
                    require(bool(stage.sequence), MovementStatus::invalidInput);
                    pass.verify(*stage.sequence,
                                last ? std::span<std::size_t>{} : std::span(mapped));
                    return std::move(stage.sequence);
                }();
                ++report.statistics.completedPasses;
                if (last) {
                    result.sequence = std::move(prepared);
                } else {
                    intermediate = std::move(prepared);
                    permissions.input = intermediate->revision();
                    permissions.fixedJunctions = mapped;
                }
                healthy();
            }
        }
        // Retirement may invoke host/allocator callbacks. Check the actual
        // final epochs after all private storage has been released.
        healthy();
        require(work.consume(result.sequence->phases().size()), MovementStatus::workLimit);
        for (const auto& phase : result.sequence->phases())
            require(phase.model->revision() == phase.candidate.modelRevision(),
                    MovementStatus::stale);
        healthy();
        report.status = MovementStatus::ready;
        report.changed = report.statistics.shortcuts > 0;
        report.outputCost = result.sequence->cost();
    } catch (Failure failure) {
        report.status = failure.status;
        report.refusal = failure.refusal;
    } catch (const std::bad_alloc&) {
        report.status = MovementStatus::allocationFailure;
    } catch (...) {
        report.status = MovementStatus::callbackFailure;
    }
    try {
        healthy();
    } catch (Failure failure) {
        report.status = failure.status;
        report.refusal = failure.refusal;
    }
    report.statistics.work = work.used() - before;
    report.statistics.peakScratchBytes =
        std::max(report.statistics.peakScratchBytes, memory.peak());
    if (report.status != MovementStatus::ready) {
        result.sequence.reset();
        report.changed = false;
        report.statistics.sequence.residentBytes = report.statistics.sequence.controlBytes = 0;
    }
    if (report.status != MovementStatus::refused && report.status != MovementStatus::unsupported)
        report.refusal = MovementRefusal::none;
    return result;
}
} // namespace rgn
