// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <memory>
#include <memory_resource>
#include <optional>
#include <string>
#include <string_view>

namespace rgn {
class QuotaResource;
namespace steering_detail {
struct RecipeStorage;
}
struct SteeringRecipeLimits {
    std::size_t maximumKeyBytes,
        maximumBytes; // Total live key characters; requested allocation bytes.
};
struct SteeringRecipeStatistics {
    std::uint64_t work{};
    std::size_t keyBytes{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
};
struct SteeringRecipeAxes {
    std::optional<std::string_view> radial, tangential, linear, normal, facing, drive;
    bool normalVelocity{};
};
class SteeringRecipeBuilder;
struct SteeringRecipeBinding;
// Owns only immutable mode keys. No observation, body or execution authority.
// The allocation upstream outlives all copies and bindings of this recipe.
class SteeringRecipe {
public:
    [[nodiscard]] SteeringRecipeAxes axes() const& noexcept;
    SteeringRecipeAxes axes() const&& = delete;
    [[nodiscard]] SteeringRecipeStatistics statistics() const noexcept;
    // Inputs borrow only through this call. Keys may be absent/empty or match;
    // an input cannot replace an axis. Scalar parameters and all observations
    // are copied, never refreshed or certified physically by a successful bind.
    [[nodiscard]] SteeringRecipeBinding bind(const SteeringComposition&,
                                             WorkBudget&) const noexcept;

private:
    friend class SteeringRecipeBuilder;
    friend class SteeringProgramBuilder;
    friend class SteeringProgram;
    explicit SteeringRecipe(std::shared_ptr<const steering_detail::RecipeStorage>);
    std::shared_ptr<const steering_detail::RecipeStorage> data_;
};
// An inline snapshot: no allocation or input pointer retained. view creates the
// canonical borrowed composition pointing into THIS object. Recreate the view
// after a move/copy; it must not outlive the bound object. Runtime freshness,
// capabilities, profile limits and feasibility stay with the existing services.
class BoundSteeringComposition {
public:
    [[nodiscard]] SteeringComposition view() const& noexcept;
    SteeringComposition view() const&& = delete;

private:
    friend class SteeringRecipe;
    friend class SteeringProgram;
    BoundSteeringComposition(std::shared_ptr<const steering_detail::RecipeStorage>,
                             const SteeringComposition&) noexcept;
    std::shared_ptr<const steering_detail::RecipeStorage> data_;
    SteeringComposition values_;
    std::optional<SteeringTargetMotion> targetMotion_, facingTargetMotion_;
    std::optional<SteeringFacingObservation> facing_, attitude_;
    std::optional<SteeringDisplacementPrediction> prediction_;
    std::optional<SteeringAngularVelocityTarget> angularVelocity_;
    std::optional<SteeringFrameObservation> orbitFrame_;
};
struct SteeringRecipeBinding {
    SteeringStatus status;
    std::optional<BoundSteeringComposition> composition;
    std::uint64_t work;
};
struct SteeringRecipeBuild {
    SteeringStatus status;
    std::optional<SteeringRecipe> recipe;
    SteeringRecipeStatistics statistics;
};
// Serialized setup with explicit shared grant. Setters own key bytes at once,
// including temporary strings; build publishes once and seals the builder.
// Names are extensible registry keys, not a closed enum of steering behaviors.
// build checks registration/axis without calling or retaining the registry.
// Observation/profile/physical checks remain mandatory at use time.
class SteeringRecipeBuilder {
public:
    SteeringRecipeBuilder(SteeringRecipeLimits, WorkBudget&, std::pmr::memory_resource&) noexcept;
    // Observe the sticky refusal while composing setup; no work/allocation.
    [[nodiscard]] SteeringStatus status() const noexcept {
        return status_;
    }
    SteeringRecipeBuilder(const SteeringRecipeBuilder&) = delete;
    SteeringRecipeBuilder& operator=(const SteeringRecipeBuilder&) = delete;
    SteeringRecipeBuilder& radial(std::string_view) noexcept;
    SteeringRecipeBuilder& tangential(std::string_view) noexcept;
    SteeringRecipeBuilder& linear(std::string_view) noexcept;
    SteeringRecipeBuilder& normal(std::string_view) noexcept;
    SteeringRecipeBuilder& facing(std::string_view) noexcept;
    SteeringRecipeBuilder& drive(std::string_view) noexcept;
    SteeringRecipeBuilder& normalVelocity() noexcept;
    SteeringRecipeBuild build(const SteeringRegistry&) noexcept;

private:
    using Key = std::pmr::string steering_detail::RecipeStorage::*;
    SteeringRecipeBuilder& key(Key, std::string_view) noexcept;
    bool enter() noexcept;
    bool charge(std::size_t = 1) noexcept;
    void allocationFailure() noexcept;
    SteeringRecipeStatistics statistics() const noexcept;
    SteeringRecipeLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<steering_detail::RecipeStorage> data_;
    std::uint64_t used_{};
    std::size_t keyBytes_{};
    SteeringStatus status_{SteeringStatus::ready};
    bool busy_{}, sealed_{};
};
} // namespace rgn
