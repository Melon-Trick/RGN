// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "steering_recipe.h"

namespace rgn_java::steering_wire {
RgnStatus borrowProgram(const RgnSteeringProgram*, const rgn::SteeringProgram*&) noexcept;
// Internal conversion/publication under the enclosing CallGuard.
RgnStatus copyChoice(const RgnSteeringChoice&, std::optional<rgn::SteeringChoice>&) noexcept;
RgnSteeringProgram* shareProgram(const rgn::SteeringProgram&);
rgn::SteeringStatus observationStatus(RgnStatus, RgnSteeringIssue) noexcept;
// Closed wire alternatives only; fixed descriptor copies, never owned callbacks.
// Null input is absence. The modern source asks for data, not a caller-sized table.
class ProgramSource {
public:
    ProgramSource() = default;
    ProgramSource(const RgnSteeringProgramObservations*) noexcept;
    ProgramSource(const RgnSteeringDataSource*) noexcept;
    explicit operator bool() const noexcept;
    bool validCount() const noexcept;
    bool callable() const noexcept;
    std::size_t choices(const rgn::SteeringProgram&) const noexcept;
    RgnStatus acquire(std::size_t,
                      const rgn::SteeringRecipe&,
                      std::uint64_t,
                      std::uint64_t*,
                      RgnSteeringIssue*,
                      RgnSteeringExtendedComposition*) const;

private:
    std::variant<std::monostate, RgnSteeringProgramObservations, RgnSteeringDataSource> value_;
};
// Per-call transport adapter: no selection/authority or persistent observation.
// Wire records and callback/context remain owned by the caller through the call.
class ProgramObservations final : public rgn::SteeringObservationSource {
public:
    ProgramObservations(const RgnSteeringInput&,
                        ProgramSource,
                        const rgn::SteeringSettings* = nullptr) noexcept;
    rgn::SteeringRecipeBinding
    acquire(std::size_t, const rgn::SteeringRecipe&, rgn::WorkBudget&) override;
    const RgnSteeringExtendedComposition& current() const noexcept;

private:
    const RgnSteeringInput& input_;
    ProgramSource source_;
    RgnSteeringExtendedComposition current_{};
    const rgn::SteeringSettings* expectedSettings_{};
};
} // namespace rgn_java::steering_wire
