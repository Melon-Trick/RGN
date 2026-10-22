#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/guidance/cohort_capture.h>
#include <rgn/motion/control/guidance/cohort_certificate.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

namespace rgn {
namespace {
MovementPreparationStatus statusOf(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::success:
            return MovementPreparationStatus::success;
        case PathStatus::noPath:
            return MovementPreparationStatus::noPath;
        case PathStatus::budgetExceeded:
            return MovementPreparationStatus::budgetExceeded;
        case PathStatus::staleVolume:
            return MovementPreparationStatus::staleSource;
        case PathStatus::cancelled:
            return MovementPreparationStatus::cancelled;
        case PathStatus::timedOut:
            return MovementPreparationStatus::timedOut;
        default:
            return MovementPreparationStatus::invalidRequest;
    }
}
} // namespace
struct PreparedStationaryGroundCohort::Implementation {
    guidance_detail::CapturedStationaryCohort captured;
    std::optional<guidance_detail::StationaryContinuousCertificate> certificate;
    std::optional<guidance_detail::StationarySerialPreparation> producer;
    double commonEnd{};
    explicit Implementation(std::shared_ptr<RetainedMemoryBudget> budget)
        : captured(std::move(budget)) {}
    [[nodiscard]] MovementPreparationStatus prepare() {
        // Every request/profile/mode/control is already captured. Capability
        // checks may throw; none can change the frozen configuration of a peer.
        for (const auto& member : captured.members)
            requireStationaryGroundCompute(member.visibility, member.routing);
        certificate.emplace(captured.views,
                            *captured.fixed,
                            captured.grant.trackingMargin,
                            captured.grant.forecast.startSeconds,
                            captured.grant.maximumCertificateChecks,
                            captured.control,
                            captured);
        captured.initialCertificate = certificate->certifyInitial();
        if (captured.initialCertificate != PathStatus::success)
            return statusOf(captured.initialCertificate);
        // Constructor admission invokes no world callback. Only this allocation
        // phase translates its resource exceptions; later foreign errors propagate.
        try {
            producer.emplace(captured.views,
                             captured.grant.forecast,
                             captured.grant.trackingMargin,
                             *certificate,
                             captured.budget());
        } catch (const std::bad_alloc&) {
            return MovementPreparationStatus::budgetExceeded;
        } catch (const std::length_error&) {
            return MovementPreparationStatus::budgetExceeded;
        }
        return MovementPreparationStatus::success;
    }
    void observe(StationaryCohortPreparationInfo& info) const noexcept {
        info.certificateChecks = certificate ? certificate->checks() : 0;
        info.physicalSteps = producer ? producer->physicalSteps() : 0;
        info.initialConflict = certificate ? certificate->initialConflict() : std::nullopt;
        info.observedAdmittedBytes = captured.budget()->used();
    }
    [[nodiscard]] guidance_detail::StationaryCohortOccupation
    occupation(std::size_t member) const noexcept {
        return guidance_detail::StationaryCohortOccupation::moving(
            producer->candidates()[member], captured.grant.forecast.startSeconds, commonEnd);
    }
    void seal() noexcept {
        commonEnd = captured.grant.forecast.startSeconds;
        for (const auto& candidate : producer->candidates())
            commonEnd = std::max(commonEnd, candidate.point(candidate.pointCount() - 1)->seconds);
        // N immutable forecasts: one O(N) reduction, O(1) retained scalar. All
        // later full-occupation reads are O(1), without rescanning peers for each
        // of P copied/read knots. Point access/allocation/reclamation and source
        // checks remain separate; this is a metadata invariant, no CPU gain claim.
    }
};
PreparedStationaryGroundCohort::operator bool() const noexcept {
    return implementation_ && info_.status == MovementPreparationStatus::success;
}
const StationaryCohortPreparationInfo& PreparedStationaryGroundCohort::info() const noexcept {
    return info_;
}
std::optional<StationaryCohortGrant> PreparedStationaryGroundCohort::grant() const noexcept {
    return implementation_ ? std::optional{implementation_->captured.grant} : std::nullopt;
}
std::optional<StationaryCohortMemberReceipt>
PreparedStationaryGroundCohort::member(std::size_t index) const noexcept {
    if (!*this || index >= info_.members)
        return std::nullopt;
    auto receipt = implementation_->captured.members[index].receipt;
    receipt.pairChecks = implementation_->producer->preparationChecks(index);
    receipt.expandedNodes = implementation_->producer->expandedNodes(index);
    return receipt;
}
std::optional<std::size_t> PreparedStationaryGroundCohort::order(std::size_t index) const noexcept {
    return *this && index < info_.members ? std::optional{implementation_->captured.order[index]}
                                          : std::nullopt;
}
PreparedMovementController
PreparedStationaryGroundCohort::candidate(std::size_t index) const noexcept {
    return *this && index < info_.members ? implementation_->producer->candidates()[index]
                                          : PreparedMovementController{};
}
std::size_t PreparedStationaryGroundCohort::pointCount(std::size_t index) const noexcept {
    return *this && index < info_.members ? implementation_->occupation(index).size() : 0;
}
std::optional<NavigationTimedPoint>
PreparedStationaryGroundCohort::point(std::size_t member, std::size_t point) const noexcept {
    if (!*this || member >= info_.members)
        return std::nullopt;
    const auto occupation = implementation_->occupation(member);
    return point < occupation.size() ? std::optional{occupation[point]} : std::nullopt;
}
MovementPreparationStatus PreparedStationaryGroundCohort::sourceStatus() const {
    return *this ? statusOf(implementation_->captured.sourceStatus()) : info_.status;
}
PreparedStationaryGroundCohort
prepareStationaryGroundCohort(std::span<const StationaryGroundCohortMember> requests,
                              std::span<const NavigationStationaryGroundBody> fixed,
                              const StationaryCohortGrant& grant,
                              const QueryControl& execution) {
    PreparedStationaryGroundCohort result;
    if (!execution.memoryBudget)
        return result;
    const auto interrupted = query_detail::interruptionStatus(execution);
    if (interrupted != PathStatus::success) {
        result.info_.status = statusOf(interrupted);
        return result;
    }
    std::shared_ptr<PreparedStationaryGroundCohort::Implementation> owner;
    // Pre-oracle capture: metadata and every ordinary copied payload are admitted.
    // O(N log N+B+I+M+F) time/O(N+B+I+M+F) dynamic storage, as documented by
    // CapturedStationaryCohort. No caller request is read after this phase.
    // World callbacks, search, fitting, physical prediction, certificate arithmetic,
    // allocation/reclamation and preexisting geometry retain their own costs.
    try {
        owner = std::allocate_shared<PreparedStationaryGroundCohort::Implementation>(
            foundation_detail::SharedBudgetAllocator<
                PreparedStationaryGroundCohort::Implementation>(execution.memoryBudget.get()),
            execution.memoryBudget);
        result.info_.status = owner->captured.capture(requests, fixed, grant, execution);
    } catch (const std::bad_alloc&) {
        result.info_.status = MovementPreparationStatus::budgetExceeded;
        return result;
    } catch (const std::length_error&) {
        result.info_.status = MovementPreparationStatus::budgetExceeded;
        return result;
    }
    if (result.info_.status != MovementPreparationStatus::success)
        return result;
    result.info_.status = owner->prepare();
    if (result.info_.status == MovementPreparationStatus::success) {
        const auto prepared =
            coordination_detail::prepareSerialCohort(*owner->producer,
                                                     owner->captured.members.size(),
                                                     owner->captured.grant.maximumOrders,
                                                     owner->captured.order,
                                                     owner->captured.control);
        result.info_.status = statusOf(prepared.status);
        result.info_.orders = prepared.orders;
        result.info_.candidates = prepared.candidates;
        result.info_.certificates = prepared.certificates;
        result.info_.exhaustedOrderSpace = prepared.exhaustedOrderSpace;
    }
    owner->observe(result.info_);
    if (result.info_.status == MovementPreparationStatus::success) {
        owner->seal();
        result.info_.members = owner->captured.members.size();
        result.info_.beginSeconds = owner->captured.grant.forecast.startSeconds;
        result.info_.endSeconds = owner->commonEnd;
        result.implementation_ = std::move(owner);
    }
    return result;
}
} // namespace rgn
