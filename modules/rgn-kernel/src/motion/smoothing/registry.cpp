// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/smoothing.h>
#include "builtins.h"
#include "detail/curve_constraints.h"
#include <rgn/support/quota_resource.h>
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
void checkResources(MovementStatus fault, const WorkBudget& work, const QuotaResource& memory) {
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
bool straightReference(const MovementCubicReference& cubic, Vec3 displacement, double tolerance) {
    const auto length = displacement.length();
    const auto direction = displacement.unit();
    if (!direction || !std::isfinite(length))
        return false;
    // A cubic stays in the convex hull of its four controls. Verify each
    // control is within the tolerance capsule around the proposed chord.
    for (const auto control : cubic.controls) {
        const auto projection = dot(control, *direction);
        if (!std::isfinite(projection)
            || !((control - *direction * std::clamp(projection, 0., length)).length() <= tolerance))
            return false;
    }
    return true;
}
struct Selection {
    std::size_t end;
    double cost, time;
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
         QuotaResource& memory,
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
    const SmoothingSettings& settings() const noexcept override {
        return settings_;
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
    void
    append(std::size_t end, double time, double duration, double cost, MovementState terminal) {
        output_.push_back({phases()[position()].model, {}, duration, terminal});
        selected_.push_back({end, cost, time});
    }
    std::optional<double> trialCost(const PreparedMovementPhase& first,
                                    const PreparedMovementPhase& last,
                                    MovementState initial,
                                    MovementState terminal,
                                    double duration,
                                    std::optional<MovementCubicReference>* cubic = nullptr) {
        const auto prepared = prepareMovement(*first.model,
                                              {initial, terminal, input_.request().body, duration},
                                              world_,
                                              checks_,
                                              context_.work,
                                              memory_);
        health();
        if (prepared.status == MovementStatus::refused
            || prepared.status == MovementStatus::unsupported)
            return {};
        if (prepared.status != MovementStatus::ready)
            throw Failure{prepared.status, prepared.refusal};
        require(bool(prepared.candidate), MovementStatus::invalidInput);
        const auto& program = prepared.candidate->program();
        if (!compatible(program, first.candidate.program())
            || program.initialVelocityChange != first.candidate.program().initialVelocityChange
            || program.terminalVelocityChange != last.candidate.program().terminalVelocityChange)
            return {};
        if (cubic) {
            charge();
            *cubic = first.model->cubicReference(*prepared.candidate);
            health();
            if (!*cubic)
                return {};
            for (const auto point : (*cubic)->controls)
                require(point.finite(), MovementStatus::invalidInput);
        }
        return program.cost;
    }
    template <class Operation>
    SmoothingTrial trial(Operation operation) {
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
            require(attemptsRemaining() > 0, MovementStatus::workLimit);
            return {MovementStatus::ready, operation()};
        } catch (Failure failure) {
            fault_ = failure.status;
        } catch (const std::bad_alloc&) {
            fault_ = memory_.exhausted() ? MovementStatus::memoryLimit
                                         : MovementStatus::allocationFailure;
        } catch (...) {
            fault_ = MovementStatus::callbackFailure;
        }
        return {fault_, false};
    }
    std::optional<double> shortcutPrice(std::size_t first, std::size_t end) {
        ++statistics_.attempts;
        const auto& a = phases()[first];
        const auto& b = phases()[end - 1];
        const auto duration = b.end - a.begin;
        require(std::isfinite(duration) && duration > 0 && a.begin + duration == b.end,
                MovementStatus::numericRange);
        return trialCost(
            a, b, a.candidate.request().initial, b.candidate.request().terminal, duration);
    }
    void selectShortcut(std::size_t first, std::size_t end, double cost) {
        const auto& last = phases()[end - 1];
        append(end,
               last.end,
               last.end - phases()[first].begin,
               cost,
               last.candidate.request().terminal);
        ++statistics_.shortcuts;
    }
    SmoothingTrial shortcut(std::size_t end) override {
        return trial([&] {
            const auto first = position();
            require(first < phases().size() && end > first + 1 && end <= windowEnd(),
                    MovementStatus::invalidInput);
            const auto price = shortcutPrice(first, end);
            if (!price || detail::BinaryCost(*price) > sum(first, end))
                return false;
            selectShortcut(first, end, *price);
            return true;
        });
    }
    SmoothingTrial bestShortcut() override {
        return trial([&] {
            const auto first = position();
            const auto window = windowEnd();
            require(window > first + 1, MovementStatus::invalidInput);
            auto best = sum(first, window);
            detail::BinaryCost suffix(0);
            std::size_t selectedEnd = 0;
            double selectedPrice = 0;
            // W phases, E attempted endpoints: O(W+E) exact additions with
            // constant selection storage. A descending scan updates the suffix
            // once per endpoint and breaks ties in favor of the longer shortcut.
            // Allocation inside exact arithmetic and physical checks is additional.
            for (auto end = window; end > first + 1 && attemptsRemaining(); --end) {
                charge();
                if (const auto price = shortcutPrice(first, end)) {
                    const auto total =
                        detail::BinaryCost::sum(detail::BinaryCost(*price), suffix, memory_);
                    if (total && (*total < best || (!selectedEnd && *total == best))) {
                        best = *total;
                        selectedEnd = end;
                        selectedPrice = *price;
                    }
                }
                if (end > first + 2 && attemptsRemaining()) {
                    const auto next = detail::BinaryCost::sum(
                        suffix, phases()[end - 1].candidate.program().cost, memory_);
                    require(bool(next), MovementStatus::numericRange);
                    suffix = *next;
                }
            }
            if (!selectedEnd)
                return false;
            selectShortcut(first, selectedEnd, selectedPrice);
            return true;
        });
    }
    bool reshapingAllowed() const noexcept override {
        return permissions_.allowReshape;
    }
    std::optional<GroundCorridorSurface> groundSurface() const noexcept override {
        return permissions_.ground;
    }
    SmoothingTrial reshapeStraight(std::size_t end, std::span<const SmoothingKnot> knots) override {
        return trial([&] {
            const auto first = position();
            require(reshapingAllowed(), MovementStatus::unsupported);
            require(end > first + 1 && end <= windowEnd() && knots.size() < end - first,
                    MovementStatus::invalidInput);
            ++statistics_.attempts;
            const auto& initial = phases()[first].candidate.request().initial;
            for (auto index = first; index < end; ++index) {
                charge();
                const auto& state = phases()[index].candidate.request().terminal;
                if (state.support != initial.support || state.hostState != initial.hostState) {
                    ++statistics_.rejectedReshapes;
                    return false;
                }
            }
            const bool accepted = applyShape(first, end, knots, nullptr, true);
            if (accepted)
                ++statistics_.reshapes;
            else
                ++statistics_.rejectedReshapes;
            return accepted;
        });
    }
    SmoothingTrial reshape(std::span<const SmoothingKnot> knots) override {
        return reshapeTrial(knots, nullptr);
    }
    SmoothingTrial reshape(std::span<const SmoothingKnot> knots,
                           SmoothingCurveConstraints constraints) override {
        return reshapeTrial(knots, &constraints);
    }
    SmoothingTrial reshapeTrial(std::span<const SmoothingKnot> knots,
                                const SmoothingCurveConstraints* constraints) {
        return trial([&] {
            require(!constraints || nonnegative(constraints->maximumAccelerationError),
                    MovementStatus::invalidSettings);
            require(reshapingAllowed(), MovementStatus::unsupported);
            const auto first = position();
            require(!knots.empty() && knots.size() < windowEnd() - first,
                    MovementStatus::invalidInput);
            ++statistics_.attempts;
            const bool accepted =
                applyShape(first, first + knots.size() + 1, knots, constraints, false);
            if (accepted)
                ++statistics_.reshapes;
            else
                ++statistics_.rejectedReshapes;
            return accepted;
        });
    }
    bool applyShape(std::size_t first,
                    std::size_t end,
                    std::span<const SmoothingKnot> knots,
                    const SmoothingCurveConstraints* constraints,
                    bool straight) {
        // N phases: O(N) selections plus physical and exact cost work.
        // Trial entries use the pass's pre-reserved output and cursor arrays;
        // undo drops only the appended suffix, with no retained trial buffer.
        struct Rollback {
            std::pmr::vector<Selection>& selected;
            std::pmr::vector<MovementPhase>& output;
            std::size_t size;
            bool accepted{};
            ~Rollback() {
                if (!accepted) {
                    selected.resize(size);
                    output.resize(size);
                }
            }
        } rollback{selected_, output_, selected_.size()};
        const auto outputEnd = first + knots.size() + 1;
        const auto endTime = phases()[end - 1].end;
        auto initial = phases()[first].candidate.request().initial;
        const auto original = initial;
        auto time = phases()[first].begin;
        detail::BinaryCost total(0);
        bool changed = outputEnd < end;
        std::optional<Vec3> previousAcceleration;
        for (auto index = first; index < outputEnd; ++index) {
            charge();
            const auto& phase = phases()[index];
            const bool last = index + 1 == outputEnd;
            const auto& lastInput = last ? phases()[end - 1] : phase;
            const auto& oldTerminal = lastInput.candidate.request().terminal;
            auto terminal = oldTerminal;
            double next = lastInput.end;
            if (terminal.support != original.support || terminal.hostState != original.hostState)
                return false;
            if (!last) {
                const auto& knot = knots[index - first];
                terminal.position = knot.position;
                terminal.velocity = knot.velocity;
                next = knot.time;
                require(finite(terminal) && std::isfinite(next), MovementStatus::invalidInput);
                if (next <= time || next >= endTime)
                    return false;
                changed |= terminal != oldTerminal || next != phase.end;
            }
            const auto duration = next - time;
            if (!std::isfinite(duration) || duration <= 0 || time + duration != next)
                return false;
            std::optional<MovementCubicReference> cubic;
            const auto price = trialCost(phase,
                                         lastInput,
                                         initial,
                                         terminal,
                                         duration,
                                         constraints || straight ? &cubic : nullptr);
            if (!price)
                return false;
            if (straight
                && !straightReference(
                    *cubic, terminal.position - initial.position, checks_.positionTolerance))
                return false;
            if (constraints) {
                // One O(1) shared reference check per realized phase; the
                // algebra lives with the family's mechanical constraints.
                const auto checked = smoothing_detail::checkCurveJoin(
                    *cubic,
                    {initial, terminal, input_.request().body, duration},
                    checks_,
                    *constraints,
                    previousAcceleration,
                    index == first,
                    last);
                if (checked.status == MovementStatus::refused)
                    return false;
                require(checked.status == MovementStatus::ready, checked.status);
                previousAcceleration = checked.acceleration;
            }
            const auto sumPrice = detail::BinaryCost::sum(total, *price, memory_);
            require(bool(sumPrice), MovementStatus::numericRange);
            total = *sumPrice;
            append(last ? end : index + 1, next, duration, *price, terminal);
            initial = terminal;
            time = next;
        }
        rollback.accepted = changed && total <= sum(first, end);
        return rollback.accepted;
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
                   phases()[first].end,
                   phases()[first].candidate.request().duration,
                   phases()[first].candidate.program().cost,
                   phases()[first].candidate.request().terminal);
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
        auto expectedState = input_.request().initial;
        double time = 0;
        for (std::size_t i = 0; i < selected_.size(); ++i) {
            charge();
            const auto& oldFirst = phases()[first];
            const auto& oldLast = phases()[selected_[i].end - 1];
            const auto& actual = result.phases()[i];
            const auto& p = actual.candidate.program();
            require(
                actual.model.get() == oldFirst.model.get() && actual.begin == time
                    && actual.end == selected_[i].time
                    && actual.candidate.request().initial == expectedState
                    && actual.candidate.request().terminal == *output_[i].endpoint
                    && p.cost == selected_[i].cost && compatible(p, oldFirst.candidate.program())
                    && p.initialVelocityChange == oldFirst.candidate.program().initialVelocityChange
                    && p.terminalVelocityChange
                           == oldLast.candidate.program().terminalVelocityChange,
                MovementStatus::invalidInput);
            time = selected_[i].time;
            expectedState = *output_[i].endpoint;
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
    QuotaResource& memory_;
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
    const bool validSelection =
        settings.chain.empty()
            ? !settings.strategy.empty()
            : settings.strategy.empty() && settings.chain.size() <= settings.maximumPasses
                  && std::ranges::none_of(settings.chain, &std::string::empty);
    if (settings.maximumSpan < 2 || !validSelection)
        return false;
    const auto selected = [&](std::string_view key) {
        return std::ranges::any_of(settings.strategies(),
                                   [key](std::string_view value) { return value == key; });
    };
    if (!settings.gradient && selected(smoothingAlgorithms::gradientDescent))
        return false;
    if (settings.gradient) {
        const auto& gradient = *settings.gradient;
        if (!nonnegative(gradient.fidelityWeight) || !std::isfinite(gradient.step)
            || gradient.step <= 0 || gradient.step > 1 / (4 + gradient.fidelityWeight)
            || !nonnegative(gradient.maximumDisplacement)
            || !nonnegative(gradient.convergenceDistance) || !gradient.maximumIterations)
            return false;
    }
    return settings.natural ? nonnegative(settings.natural->maximumDisplacement)
                                  && nonnegative(settings.natural->maximumAccelerationError)
                            : !selected(smoothingAlgorithms::naturalCubic);
}
bool smoothingKeysFit(const SmoothingSettings& settings, std::size_t maximum) noexcept {
    return std::ranges::all_of(settings.strategies(),
                               [maximum](const auto& key) { return key.size() <= maximum; });
}
SmoothingRegistry::SmoothingRegistry() {
    functions_.emplace(smoothingAlgorithms::greedyShortcut, smoothing_detail::greedyShortcut);
    functions_.emplace(smoothingAlgorithms::catmullRom, smoothing_detail::catmullRom);
    functions_.emplace(smoothingAlgorithms::gradientDescent, smoothing_detail::gradientDescent);
    functions_.emplace(smoothingAlgorithms::naturalCubic, smoothing_detail::naturalCubic);
    functions_.emplace(smoothingAlgorithms::cubicBSpline, smoothing_detail::cubicBSpline);
    functions_.emplace(smoothingAlgorithms::adaptiveOptimal, smoothing_detail::adaptiveOptimal);
    functions_.emplace(smoothingAlgorithms::adaptiveComfort, smoothing_detail::adaptiveComfort);
    functions_.emplace(smoothingAlgorithms::adaptiveBalanced, smoothing_detail::adaptiveBalanced);
    functions_.emplace(smoothingAlgorithms::groundFunnel, smoothing_detail::groundFunnel);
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
    QuotaResource memory(settings.maximumScratchBytes, upstream);
    const auto query = input.queryRevision();
    const auto source = input.sourceRevision();
    const auto* mesh = permissions.ground ? permissions.ground->mesh : nullptr;
    const auto meshRevision = mesh ? std::optional{mesh->revision()} : std::nullopt;
    const auto healthy = [&] {
        checkResources(fault_, work, memory);
        require(bool(query) == bool(queries), MovementStatus::invalidInput);
        require(input.revision() == report.input && input.sourceRevision() == source
                    && input.queryRevision() == query && world.revision() == source
                    && (!queries || queries->revision() == *query)
                    && (!mesh || mesh->revision() == *meshRevision),
                MovementStatus::stale);
    };
    try {
        healthy();
        require(validSmoothingSettings(settings), MovementStatus::invalidSettings);
        require(!permissions.ground
                    || (mesh && nonnegative(permissions.ground->maximumProjectionDistance)),
                MovementStatus::invalidInput);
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
        report.changed = report.statistics.shortcuts > 0 || report.statistics.reshapes > 0;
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
