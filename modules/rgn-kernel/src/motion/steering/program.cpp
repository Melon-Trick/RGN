// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering_program.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include <algorithm>

namespace rgn {
namespace steering_detail {
struct ProgramStorage {
    ProgramStorage(const SteeringGuards& source, std::pmr::memory_resource& memory)
        : guards(source), choices(&memory) {}
    SteeringGuards guards;
    std::pmr::vector<SteeringRecipe> choices;
    SteeringProgramStatistics statistics{};
};
}
namespace {
std::size_t maximumKeyBytes(const SteeringRecipe& recipe) noexcept {
    const auto axes = recipe.axes();
    std::size_t maximum = 0;
    for (const auto key :
         {axes.radial, axes.tangential, axes.linear, axes.normal, axes.facing, axes.drive})
        if (key)
            maximum = std::max(maximum, key->size());
    return maximum;
}
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
}
bool steeringKeysFit(const SteeringChoice& choice, std::size_t maximumBytes) noexcept {
    // Six fixed axes or a cached immutable program maximum: O(1) time and
    // temporary space, without key decoding, allocation or refcount operations.
    if (const auto* recipe = std::get_if<SteeringRecipe>(&choice))
        return maximumKeyBytes(*recipe) <= maximumBytes;
    const auto* program = std::get_if<SteeringProgram>(&choice);
    return program && program->statistics().maximumKeyBytes <= maximumBytes;
}
SteeringProgram::SteeringProgram(std::shared_ptr<const steering_detail::ProgramStorage> data)
    : data_(std::move(data)) {}
SteeringProgramStatistics SteeringProgram::statistics() const noexcept {
    return data_ ? data_->statistics : SteeringProgramStatistics{};
}
std::optional<SteeringGuards> SteeringProgram::guards() const noexcept {
    return data_ ? std::optional{data_->guards} : std::nullopt;
}
std::optional<SteeringRecipe> SteeringProgram::choice(std::size_t index) const noexcept {
    return data_ && index < data_->choices.size() ? std::optional{data_->choices[index]}
                                                  : std::nullopt;
}
SteeringProgramBinding
SteeringProgram::bind(std::span<const SteeringComposition> inputs,
                      const MovementState& observed,
                      WorkBudget& work,
                      const SteeringGuardObservation& observation) const noexcept {
    return bindInput(inputs, nullptr, observed, work, observation);
}
SteeringProgramBinding SteeringProgram::bind(const SteeringProgramQuery& query,
                                             const MovementState& observed,
                                             WorkBudget& work,
                                             std::optional<SteeringEpoch> epoch) const noexcept {
    return bindInput({}, &query, observed, work, {query.guardTarget, epoch});
}
SteeringProgramBinding
SteeringProgram::bindInput(std::span<const SteeringComposition> inputs,
                           const SteeringProgramQuery* query,
                           const MovementState& observed,
                           WorkBudget& work,
                           const SteeringGuardObservation& observation) const noexcept {
    const auto before = work.used();
    // O(1) local ownership pin: acquisition may retire the calling program's
    // other owners. No payload/table copy or allocation; refcount costs extra.
    const auto data = data_;
    const auto count = query ? query->choices : inputs.size();
    if (!data || count != data->choices.size())
        return {SteeringStatus::invalidInput, {}, {}, 0};
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}, {}, 0};
    const auto& guards = data->guards;
    const auto selected = selectSteeringBranch(
        guards.view(), guards.conditions(), guards.conditions(), observed, work, observation);
    if (!selected.branch)
        return {selected.status, {}, {}, work.used() - before};
    // N guard nodes and K explicitly supplied key characters: O(N + K) time,
    // O(1) inline scratch and no allocation, irrespective of choice count.
    // The canonical selector validates every guard; only one recipe snapshots
    // its observation records. Inherited refcount work, later strategy work and
    // physical admission/execution are excluded. No per-agent table/AST copy.
    const auto& recipe = data->choices[*selected.branch];
    SteeringRecipeBinding bound{SteeringStatus::ready, {}, 0};
    if (query) {
        const auto failed = [&](SteeringStatus status) {
            return SteeringProgramBinding{status, selected.branch, {}, work.used() - before};
        };
        if (!work.consume(1))
            return failed(SteeringStatus::workLimit);
        try {
            // One chosen acquisition, O(1) dispatch/identity check and scratch.
            // No C-choice snapshot table. Source work/allocations are additional:
            // it must use this grant and its own explicitly bounded memory.
            bound = query->source.get().acquire(*selected.branch, recipe, work);
        } catch (const std::bad_alloc&) {
            bound = {SteeringStatus::allocationFailure, {}, 0};
        } catch (...) {
            bound = {SteeringStatus::callbackFailure, {}, 0};
        }
        if (work.exhausted())
            return failed(SteeringStatus::workLimit);
        if (static_cast<unsigned>(bound.status)
                > static_cast<unsigned>(SteeringStatus::insufficientTrail)
            || bool(bound.composition) != (bound.status == SteeringStatus::ready)
            || (bound.composition && bound.composition->data_ != recipe.data_))
            return failed(SteeringStatus::invalidInput);
    } else {
        bound = recipe.bind(inputs[*selected.branch], work);
    }
    return {bound.status, selected.branch, std::move(bound.composition), work.used() - before};
}
bool SteeringProgramBuilder::charge() noexcept {
    if (!work_.consume(1)) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::workLimit;
        return false;
    }
    ++used_;
    return true;
}
void SteeringProgramBuilder::allocationFailure() noexcept {
    if (status_ == SteeringStatus::ready)
        status_ = memory_ && memory_->exhausted() ? SteeringStatus::memoryLimit
                                                  : SteeringStatus::allocationFailure;
}
SteeringProgramBuilder::SteeringProgramBuilder(const SteeringGuards& guards,
                                               SteeringProgramLimits limits,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& upstream) noexcept
    : work_(work) {
    if (!charge())
        return;
    if (!guards.data_) {
        status_ = SteeringStatus::invalidInput;
        return;
    }
    // Avoid conditions + 1 overflow; even an empty forest requires a fallback.
    if (guards.conditions() >= limits.maximumChoices) {
        status_ = SteeringStatus::termLimit;
        return;
    }
    try {
        memory_ = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        data_ = std::allocate_shared<steering_detail::ProgramStorage>(
            SharedResourceAllocator<steering_detail::ProgramStorage>(memory_), guards, *memory_);
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        status_ = SteeringStatus::callbackFailure;
    }
}
bool SteeringProgramBuilder::enter() noexcept {
    if (sealed_ || busy_) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::invalidInput;
        return false;
    }
    if (status_ != SteeringStatus::ready)
        return false;
    busy_ = true;
    return true;
}
SteeringProgramBuilder& SteeringProgramBuilder::append(const SteeringRecipe& recipe,
                                                       bool fallback) noexcept {
    if (!enter())
        return *this;
    Leave leave{busy_};
    const auto count = data_->choices.size();
    if (!recipe.data_ || fallback_
        || (fallback ? count != data_->guards.conditions() : count >= data_->guards.conditions())) {
        status_ = SteeringStatus::invalidInput;
        return *this;
    }
    if (!charge())
        return *this;
    try {
        // C acquisitions: amortized O(C) time and O(C) retained handles, no
        // copies of guard nodes or recipe key payloads. Vector old+new capacity
        // shares one explicit quota. Upstream and atomic ownership costs extra.
        data_->choices.push_back(recipe);
        // Six fixed axes: O(1) time/space per acquisition; no character scan.
        // Cache the immutable aggregate for O(1) key-limit preflight later,
        // excluding shared-control and upstream costs. No payload is copied.
        maximumKeyBytes_ = std::max(maximumKeyBytes_, maximumKeyBytes(recipe));
        fallback_ = fallback;
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::callbackFailure;
    }
    return *this;
}
SteeringProgramBuilder& SteeringProgramBuilder::when(const SteeringRecipe& recipe) noexcept {
    return append(recipe, false);
}
SteeringProgramBuilder& SteeringProgramBuilder::otherwise(const SteeringRecipe& recipe) noexcept {
    return append(recipe, true);
}
SteeringProgramStatistics SteeringProgramBuilder::statistics() const noexcept {
    return {used_,
            data_ ? data_->choices.size() : 0,
            memory_ ? memory_->resident() : 0,
            memory_ ? memory_->peak() : 0,
            memory_ ? sizeof(QuotaResource) : 0,
            maximumKeyBytes_};
}
SteeringProgramBuild SteeringProgramBuilder::build() noexcept {
    if (busy_ || sealed_) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::invalidInput;
        return {status_, {}, statistics()};
    }
    busy_ = true;
    Leave leave{busy_};
    sealed_ = true;
    if (status_ == SteeringStatus::ready && !fallback_)
        status_ = SteeringStatus::invalidInput;
    if (status_ == SteeringStatus::ready)
        charge();
    if (status_ != SteeringStatus::ready) {
        data_.reset();
        return {status_, {}, statistics()};
    }
    // O(1) publication; cardinality and ownership were established at acquisition.
    data_->statistics = statistics();
    auto result = SteeringProgramBuild{status_, SteeringProgram(data_), data_->statistics};
    data_.reset();
    return result;
}
SteeringProgramBinding bindSteeringChoice(const SteeringChoice& choice,
                                          const SteeringRequest& request,
                                          const MovementState& observed,
                                          WorkBudget& work,
                                          std::optional<SteeringEpoch> epoch) noexcept {
    if (const auto* recipe = std::get_if<SteeringRecipe>(&choice)) {
        const auto* input = std::get_if<SteeringComposition>(&request);
        if (!input)
            return {SteeringStatus::invalidInput, {}, {}, 0};
        auto bound = recipe->bind(*input, work);
        return {bound.status, {}, std::move(bound.composition), bound.work};
    }
    const auto* program = std::get_if<SteeringProgram>(&choice);
    if (const auto* query = std::get_if<SteeringProgramQuery>(&request))
        return program ? program->bind(*query, observed, work, epoch)
                       : SteeringProgramBinding{SteeringStatus::invalidInput, {}, {}, 0};
    const auto* input = std::get_if<SteeringProgramInput>(&request);
    return program && input
               ? program->bind(input->choices, observed, work, {input->guardTarget, epoch})
               : SteeringProgramBinding{SteeringStatus::invalidInput, {}, {}, 0};
}
} // namespace rgn
