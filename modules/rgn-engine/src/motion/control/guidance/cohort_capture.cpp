#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/guidance/cohort_capture.h>
#include <rgn/motion/control/guidance/cohort_certificate.h>
#include <rgn/motion/control/guidance/preparation_support.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rgn::guidance_detail {
namespace {
using Signal = execution_detail::CancellationSignal;
RetainedMemoryBudget::Reservation admit(const RetainedMemoryBudget& budget, std::size_t bytes) {
    auto lease = budget.tryReserve(bytes);
    if (!lease)
        throw foundation_detail::MemoryBudgetExceeded{};
    return std::move(*lease);
}
std::size_t signalBytes(std::size_t count) {
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(Signal))
        throw foundation_detail::MemoryBudgetExceeded{};
    return count * sizeof(Signal);
}
void addCount(std::size_t& total, std::size_t count) {
    if (count > std::numeric_limits<std::size_t>::max() - total)
        throw foundation_detail::MemoryBudgetExceeded{};
    total += count;
}
bool compatibleLedger(const QueryControl& control,
                      const std::shared_ptr<RetainedMemoryBudget>& budget) noexcept {
    return !control.observer && (!control.memoryBudget || control.memoryBudget == budget);
}
} // namespace
CapturedStationaryCohort::CapturedStationaryCohort(std::shared_ptr<RetainedMemoryBudget> budget)
    : memory_(std::move(budget)),
      members(memory_.get() ? static_cast<std::pmr::memory_resource*>(memory_.get())
                            : std::pmr::new_delete_resource()),
      views(
          foundation_detail::SharedBudgetAllocator<StationaryCohortMember>(memory_.budget().get())),
      order(foundation_detail::SharedBudgetAllocator<std::size_t>(memory_.budget().get())) {}
std::shared_ptr<RetainedMemoryBudget> CapturedStationaryCohort::budget() const noexcept {
    return memory_.budget();
}
MovementPreparationStatus
CapturedStationaryCohort::captureMember(const StationaryGroundCohortMember& source) {
    // MotionPlan::clearanceRadius is the constraint's EXTRA clearance. Ground
    // may already bake the profile radius into its retained navigation snapshot,
    // so zero/sub-profile extra clearance is valid. Preserve that oracle contract
    // independently of the enclosing reservation body, which still bounds the
    // profile. No terrain sweep radius, body radius or tracking margin is changed.
    if (!source.identity || !source.revision || !source.configuration.valid() || !source.terrain
        || !source.initial.valid() || source.initial.velocity != Vec3{}
        || source.initial.acceleration != Vec3{} || !source.centerOffset.finite()
        || !(source.initial.position + source.centerOffset).finite() || !source.target.finite()
        || !std::isfinite(source.bodyRadius)
        || source.bodyRadius < source.configuration.agent().radius
        || !std::isfinite(source.bodyRadius + grant.trackingMargin)
        || !std::isfinite(source.clearanceRadius) || source.clearanceRadius < 0
        || !std::isfinite(source.arrivalPrecision) || source.arrivalPrecision <= 0
        || !source.maximumPairChecks || source.modes.empty() || !source.routing.valid()
        || !validStationaryVisibilityPolicy(source.visibility)
        || (source.routing.memoryBudget && source.routing.memoryBudget != budget())
        || !compatibleLedger(source.execution, budget()))
        return MovementPreparationStatus::invalidRequest;
    if (source.expectedSource.domain != navigation_domains::ground
        || !source.configuration.agent().supports(navigation_domains::ground))
        return MovementPreparationStatus::unsupportedPlan;
    const auto settings =
        motion_detail::ControllerPreparationAccess::settings(source.configuration);
    if (source.arrivalPrecision > settings.effectiveArrivalTolerance())
        return MovementPreparationStatus::invalidRequest;
    const auto identifiers =
        motion_detail::controllerIdentifierStorage(source.configuration.agent());
    if (!identifiers)
        return MovementPreparationStatus::budgetExceeded;
    members.emplace_back(memory_.get());
    auto& target = members.back();
    target.receipt = {source.identity,
                      source.revision,
                      source.initial,
                      source.centerOffset,
                      source.bodyRadius,
                      source.expectedSource};
    target.terrain = source.terrain;
    target.controller = settings;
    target.routing = source.routing;
    target.routing.memoryBudget = budget();
    target.target = source.target;
    target.clearance = source.clearanceRadius;
    target.arrivalPrecision = source.arrivalPrecision;
    target.visibility = source.visibility;
    target.maximumPairChecks = source.maximumPairChecks;
    target.identifiers = admit(*budget(), *identifiers);
    target.profile.emplace(source.configuration.agent());
    target.signals =
        admit(*budget(), signalBytes(source.execution.runtimeCancellationFlags.size()));
    target.execution = source.execution;
    target.execution.memoryBudget = budget();
    target.modes.assign(source.modes.begin(), source.modes.end());
    for (const auto mode : target.modes)
        if (!validMovementPredictionMode(mode))
            return MovementPreparationStatus::invalidRequest;
    return MovementPreparationStatus::success;
}
void CapturedStationaryCohort::captureGroupControl(const QueryControl& source) {
    std::size_t count = source.runtimeCancellationFlags.size();
    for (const auto& member : members) {
        addCount(count, member.execution.runtimeCancellationFlags.size());
        addCount(count, member.execution.cancellationFlag ? 1 : 0);
    }
    groupSignals_ = admit(*budget(), signalBytes(count));
    control.cancellationFlag = source.cancellationFlag;
    control.deadline = source.deadline;
    control.memoryBudget = budget();
    control.runtimeCancellationFlags.reserve(count);
    control.runtimeCancellationFlags.insert(control.runtimeCancellationFlags.end(),
                                            source.runtimeCancellationFlags.begin(),
                                            source.runtimeCancellationFlags.end());
    for (const auto& member : members) {
        control.deadline = std::min(control.deadline, member.execution.deadline);
        if (member.execution.cancellationFlag)
            control.runtimeCancellationFlags.push_back(member.execution.cancellationFlag);
        control.runtimeCancellationFlags.insert(control.runtimeCancellationFlags.end(),
                                                member.execution.runtimeCancellationFlags.begin(),
                                                member.execution.runtimeCancellationFlags.end());
    }
}
void CapturedStationaryCohort::buildViews() {
    views.reserve(members.size());
    for (const auto& member : members) {
        const auto& receipt = member.receipt;
        const auto& initial = receipt.initial;
        views.push_back({{member.terrain,
                          fixed,
                          {initial.position,
                           initial.velocity,
                           initial.acceleration,
                           receipt.centerOffset,
                           receipt.bodyRadius},
                          member.target,
                          member.clearance,
                          member.arrivalPrecision,
                          member.controller,
                          member.routing,
                          member.visibility,
                          grant.maximumBodies,
                          member.maximumPairChecks,
                          member.execution,
                          control,
                          budget()},
                         *member.profile,
                         initial,
                         member.modes});
    }
}
MovementPreparationStatus
CapturedStationaryCohort::capture(std::span<const StationaryGroundCohortMember> sources,
                                  std::span<const NavigationStationaryGroundBody> observations,
                                  const StationaryCohortGrant& requested,
                                  const QueryControl& execution) {
    if (!members.empty() || fixed || !views.empty() || !budget() || sources.empty()
        || !compatibleLedger(execution, budget()) || execution.memoryBudget != budget()
        || !requested.maximumBodies || !requested.maximumOrders
        || !requested.maximumCertificateChecks || !std::isfinite(requested.trackingMargin)
        || requested.trackingMargin < 0 || !requested.forecast.valid() || requested.forecast.braking
        || requested.forecast.centerOffset != Vec3{})
        return MovementPreparationStatus::invalidRequest;
    if (sources.size() > requested.maximumBodies
        || observations.size() > requested.maximumBodies - sources.size())
        return MovementPreparationStatus::budgetExceeded;
    grant = requested;
    // N members, B fixed bodies, I identifiers, M modes and F signal slots:
    // O(N log N+B+I+M+F) capture/identity validation, O(N+B+I+M+F)
    // admitted storage and O(N) temporary identity storage. All metadata, old/new
    // copies and signal arrays coexist under the SAME ledger. No world callback
    // or reclamation is invoked. Allocators/destruction retain their own costs;
    // shared geometry is retained, not deep-copied. No CPU gain is claimed.
    try {
        members.reserve(sources.size());
        std::pmr::vector<std::uint64_t> identities(memory_.get());
        identities.reserve(sources.size());
        for (const auto& source : sources) {
            const auto status = captureMember(source);
            if (status != MovementPreparationStatus::success)
                return status;
            identities.push_back(source.identity);
        }
        std::ranges::sort(identities);
        if (std::adjacent_find(identities.begin(), identities.end()) != identities.end())
            return MovementPreparationStatus::invalidRequest;
        fixed = std::allocate_shared<StationaryBodies>(
            foundation_detail::SharedBudgetAllocator<StationaryBodies>(budget().get()),
            foundation_detail::SharedBudgetAllocator<NavigationStationaryGroundBody>(
                budget().get()));
        fixed->assign(observations.begin(), observations.end());
        for (const auto& body : *fixed)
            if (!validStationaryCohortBody(body))
                return MovementPreparationStatus::invalidRequest;
        captureGroupControl(execution);
        order.resize(members.size());
        buildViews();
    } catch (const std::bad_alloc&) {
        return MovementPreparationStatus::budgetExceeded;
    } catch (const std::length_error&) {
        return MovementPreparationStatus::budgetExceeded;
    }
    return MovementPreparationStatus::success;
}
PathStatus CapturedStationaryCohort::sourceStatus() const {
    if (members.empty() || !fixed || views.size() != members.size())
        return PathStatus::invalidRequest;
    const auto before = query_detail::interruptionStatus(control);
    if (before != PathStatus::success)
        return before;
    for (const auto& member : members) {
        if (member.terrain->stamp() != member.receipt.source)
            return PathStatus::staleVolume;
        const auto after = query_detail::interruptionStatus(control);
        if (after != PathStatus::success)
            return after;
    }
    return initialCertificate;
}
} // namespace rgn::guidance_detail
