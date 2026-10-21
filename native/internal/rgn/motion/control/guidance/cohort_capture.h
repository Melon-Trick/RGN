#pragma once

#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/guidance/cohort_certificate.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>

#include <memory>
#include <memory_resource>
#include <optional>
#include <span>
#include <vector>

namespace rgn::guidance_detail {
/// Stable pre-oracle value capture; leases outlive their ordinary identifier
/// and control vectors. No source controller, input span or caller control is
/// retained. Every dynamic array is charged before allocation.
struct CapturedCohortMember {
    explicit CapturedCohortMember(std::pmr::memory_resource* memory) : modes(memory) {}
    StationaryCohortMemberReceipt receipt;
    std::shared_ptr<const TrajectoryConstraint> terrain;
    MovementControllerSettings controller;
    NavigationIncrementalSettings routing;
    Vec3 target;
    float clearance{}, arrivalPrecision{};
    StationaryVisibilityPolicy visibility{};
    std::size_t maximumPairChecks{};
    RetainedMemoryBudget::Reservation identifiers, signals;
    std::optional<NavigationAgentProfile> profile;
    QueryControl execution;
    std::pmr::vector<MovementPredictionMode> modes;
};
/// Owned read-set implementation for one explicit grant. Capture does not call
/// a terrain oracle; sourceStatus subsequently checks all captured generations
/// around foreign code and polls the immutable aggregate controls.
class CapturedStationaryCohort final : public StationaryCohortReadSet {
public:
    explicit CapturedStationaryCohort(std::shared_ptr<RetainedMemoryBudget>);
    [[nodiscard]] MovementPreparationStatus capture(std::span<const StationaryGroundCohortMember>,
                                                    std::span<const NavigationStationaryGroundBody>,
                                                    const StationaryCohortGrant&,
                                                    const QueryControl&);
    [[nodiscard]] PathStatus sourceStatus() const override;
    [[nodiscard]] std::shared_ptr<RetainedMemoryBudget> budget() const noexcept;

    // Resource/leases precede borrowing containers for reverse destruction.
private:
    foundation_detail::OwnedBudgetMemoryResource memory_;
    RetainedMemoryBudget::Reservation groupSignals_;
    [[nodiscard]] MovementPreparationStatus captureMember(const StationaryGroundCohortMember&);
    void captureGroupControl(const QueryControl&);
    void buildViews();

public:
    StationaryCohortGrant grant{};
    QueryControl control;
    std::shared_ptr<StationaryBodies> fixed;
    std::pmr::vector<CapturedCohortMember> members;
    foundation_detail::SharedBudgetVector<StationaryCohortMember> views;
    foundation_detail::SharedBudgetVector<std::size_t> order;
    PathStatus initialCertificate{PathStatus::success};
};
} // namespace rgn::guidance_detail
