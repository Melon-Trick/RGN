// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering_guard.h>
#include <rgn/motion/steering_recipe.h>
#include <functional>
#include <variant>

namespace rgn {
namespace steering_detail {
struct ProgramStorage;
}
struct SteeringProgramLimits {
    std::size_t maximumChoices, maximumBytes; // Choices include the explicit fallback.
};
struct SteeringProgramStatistics {
    std::uint64_t work{};
    // Program table/control block only; inherited guards/recipe payloads excluded.
    std::size_t choices{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
    std::size_t maximumKeyBytes{}; // Largest individual inherited mode key.
};
struct SteeringProgramBinding {
    SteeringStatus status;
    // Retained on a selected recipe's refusal; never try another branch implicitly.
    std::optional<std::size_t> branch;
    std::optional<BoundSteeringComposition> composition;
    std::uint64_t work;
};
// Synchronous observation acquisition, not a selector. Use the supplied recipe
// and grant to produce an owned binding. All input records may be local to this
// call: the binding snapshots them before returning. Its work field is not trusted.
// The source/upstreams outlive the call; serialize a source/grant or use distinct
// sources/grants. No self-reentry. Navigation/execution owners keep their guards.
class SteeringObservationSource {
public:
    virtual ~SteeringObservationSource() = default;
    virtual SteeringRecipeBinding
    acquire(std::size_t branch, const SteeringRecipe&, WorkBudget&) = 0;
};
struct SteeringProgramQuery {
    std::size_t choices; // Includes fallback, without reading inactive inputs.
    std::reference_wrapper<SteeringObservationSource> source;
    std::optional<SteeringGuardTarget> guardTarget{};
};
class SteeringProgramBuilder;
// Immutable, shared conditions and ordered recipes. No agent/world/observation
// or execution authority is retained. Every inherited upstream and this program's
// upstream outlive all copies. Grants and upstream synchronization remain external.
class SteeringProgram {
public:
    [[nodiscard]] SteeringProgramStatistics statistics() const noexcept;
    // Inspection returns shared owners, safe even when this program is temporary.
    [[nodiscard]] std::optional<SteeringGuards> guards() const noexcept;
    [[nodiscard]] std::optional<SteeringRecipe> choice(std::size_t) const noexcept;
    // Exactly one fresh input per choice, including fallback. Only the selected
    // input's contents are read. This call snapshots its pointed-to records;
    // binding is neither freshness certification nor physical admission.
    [[nodiscard]] SteeringProgramBinding bind(std::span<const SteeringComposition>,
                                              const MovementState&,
                                              WorkBudget&,
                                              const SteeringGuardObservation& = {}) const noexcept;
    // Select once, then acquire exactly the selected branch. Source failures,
    // exceptions, exhausted grants and foreign recipe bindings publish no input.
    [[nodiscard]] SteeringProgramBinding bind(const SteeringProgramQuery&,
                                              const MovementState&,
                                              WorkBudget&,
                                              std::optional<SteeringEpoch> = {}) const noexcept;

private:
    friend class SteeringProgramBuilder;
    explicit SteeringProgram(std::shared_ptr<const steering_detail::ProgramStorage>);
    SteeringProgramBinding bindInput(std::span<const SteeringComposition>,
                                     const SteeringProgramQuery*,
                                     const MovementState&,
                                     WorkBudget&,
                                     const SteeringGuardObservation&) const noexcept;
    std::shared_ptr<const steering_detail::ProgramStorage> data_;
};
struct SteeringProgramBuild {
    SteeringStatus status;
    std::optional<SteeringProgram> program;
    SteeringProgramStatistics statistics;
};
// Serialized, single-publication assembly. when acquires a recipe for the next
// guard root; otherwise requires all roots and closes the table exactly once.
// Every recipe/guard is shared immediately, never borrowed from a temporary.
// First refusal is sticky, including reentrance through the allocation upstream.
class SteeringProgramBuilder {
public:
    SteeringProgramBuilder(const SteeringGuards&,
                           SteeringProgramLimits,
                           WorkBudget&,
                           std::pmr::memory_resource&) noexcept;
    // Observe the sticky refusal while composing setup; no work/allocation.
    [[nodiscard]] SteeringStatus status() const noexcept {
        return status_;
    }
    SteeringProgramBuilder(const SteeringProgramBuilder&) = delete;
    SteeringProgramBuilder& operator=(const SteeringProgramBuilder&) = delete;
    SteeringProgramBuilder& when(const SteeringRecipe&) noexcept;
    SteeringProgramBuilder& otherwise(const SteeringRecipe&) noexcept;
    [[nodiscard]] SteeringProgramBuild build() noexcept;

private:
    bool enter() noexcept;
    bool charge() noexcept;
    void allocationFailure() noexcept;
    SteeringProgramBuilder& append(const SteeringRecipe&, bool fallback) noexcept;
    SteeringProgramStatistics statistics() const noexcept;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<steering_detail::ProgramStorage> data_;
    std::uint64_t used_{};
    std::size_t maximumKeyBytes_{};
    SteeringStatus status_{SteeringStatus::ready};
    bool fallback_{}, busy_{}, sealed_{};
};
// A profile owns exactly one alternative. Fresh requests are borrowed only
// through the synchronous call; a program requires a complete choice table.
using SteeringChoice = std::variant<SteeringRecipe, SteeringProgram>;
/** Per-key byte limit for an already-owned choice, without decoding or copying keys. */
[[nodiscard]] bool steeringKeysFit(const SteeringChoice&, std::size_t maximumBytes) noexcept;
struct SteeringProgramInput {
    std::span<const SteeringComposition> choices;
    std::optional<SteeringGuardTarget> guardTarget{};
};
using SteeringRequest =
    std::variant<SteeringComposition, SteeringProgramInput, SteeringProgramQuery>;
[[nodiscard]] SteeringProgramBinding bindSteeringChoice(const SteeringChoice&,
                                                        const SteeringRequest&,
                                                        const MovementState&,
                                                        WorkBudget&,
                                                        std::optional<SteeringEpoch> = {}) noexcept;
} // namespace rgn
