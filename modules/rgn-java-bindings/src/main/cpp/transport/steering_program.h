// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "steering_recipe.h"

namespace rgn_java::steering_wire {
RgnStatus borrowProgram(const RgnSteeringProgram*, const rgn::SteeringProgram*&) noexcept;
// Internal conversion/publication under the enclosing CallGuard.
RgnStatus copyChoice(const RgnSteeringChoice&, std::optional<rgn::SteeringChoice>&) noexcept;
RgnSteeringProgram* shareProgram(const rgn::SteeringProgram&);
rgn::SteeringStatus observationStatus(RgnStatus, RgnSteeringIssue) noexcept;
// Per-call transport adapter: no selection/authority or persistent observation.
// Wire records and callback/context remain owned by the caller through the call.
class ProgramObservations final : public rgn::SteeringObservationSource {
public:
    ProgramObservations(const RgnSteeringInput&,
                        RgnSteeringDataSource,
                        const rgn::SteeringSettings* = nullptr) noexcept;
    rgn::SteeringRecipeBinding
    acquire(std::size_t, const rgn::SteeringRecipe&, rgn::WorkBudget&) override;
    const RgnSteeringExtendedComposition& current() const noexcept;

private:
    const RgnSteeringInput& input_;
    RgnSteeringDataSource source_;
    RgnSteeringExtendedComposition current_{};
    const rgn::SteeringSettings* expectedSettings_{};
};
} // namespace rgn_java::steering_wire
