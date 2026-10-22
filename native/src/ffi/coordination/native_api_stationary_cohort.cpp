#include <rgn/ffi/abi/stationary_cohort_dispatch.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h>
#include <rgn/ffi/motion/native_api_schedule_shared.h>
#include <rgn/ffi/planning/native_incremental.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

struct RgnPreparedStationaryCohort {
    std::shared_ptr<rgn::RetainedMemoryBudget> budget;
    rgn::PreparedStationaryGroundCohort value;
};
namespace {
using namespace rgn;
using namespace rgn::ffi_detail;
template <class T>
using Buffer = foundation_detail::SharedBudgetVector<T>;
struct MemberTransport {
    explicit MemberTransport(const RetainedMemoryBudget* budget)
        : modes(foundation_detail::SharedBudgetAllocator<MovementPredictionMode>(budget)) {}
    QueryControl control;
    Buffer<MovementPredictionMode> modes;
};
struct Capture {
    Buffer<MemberTransport> members;
    Buffer<StationaryGroundCohortMember> requests;
    Buffer<NavigationStationaryGroundBody> fixed;
    explicit Capture(const RetainedMemoryBudget* budget)
        : members(foundation_detail::SharedBudgetAllocator<MemberTransport>(budget)),
          requests(foundation_detail::SharedBudgetAllocator<StationaryGroundCohortMember>(budget)),
          fixed(foundation_detail::SharedBudgetAllocator<NavigationStationaryGroundBody>(budget)) {}
    RgnNavigationStatus read(const StridedStructureArray<RgnStationaryCohortMember>& input,
                             std::size_t count,
                             const StridedStructureArray<RgnStationaryGroundBody>& bodies,
                             std::size_t fixedCount,
                             const RetainedMemoryBudget* budget) {
        members.reserve(count);
        requests.reserve(count);
        fixed.reserve(fixedCount);
        for (std::size_t i = 0; i < count; ++i) {
            const auto* row = input.at(i);
            if (!row || !validStructure(row, sizeof(*row)) || !row->configuration
                || !row->configuration->value || !row->terrain || !row->terrain->value
                || !validStructure(&row->initial, movementStateSize)
                || row->mode_count > std::numeric_limits<std::size_t>::max()
                || row->maximum_pair_checks > std::numeric_limits<std::size_t>::max()
                || (row->mode_count && !row->modes))
                return RGN_NAVIGATION_INVALID_ARGUMENT;
            auto execution = executionControl(row->control);
            auto routing = incrementalSettings(row->routing);
            if (!execution || !routing)
                return RGN_NAVIGATION_INVALID_ARGUMENT;
            members.emplace_back(budget);
            auto& member = members.back();
            member.control = std::move(*execution);
            member.modes.reserve(static_cast<std::size_t>(row->mode_count));
            for (std::size_t m = 0; m < row->mode_count; ++m) {
                std::int32_t identity{};
                std::memcpy(&identity, row->modes + m, sizeof(identity));
                member.modes.push_back(static_cast<MovementPredictionMode>(identity));
            }
            requests.push_back(
                {.identity = row->identity,
                 .revision = row->intention_revision,
                 .configuration = *row->configuration->value,
                 .terrain = row->terrain->value,
                 .expectedSource = {NavDomain::fromValue(row->expected_source.domain),
                                    row->expected_source.source,
                                    row->expected_source.revision},
                 .initial = convertMovementState(row->initial),
                 .centerOffset = convert(row->center_offset),
                 .target = convert(row->target),
                 .bodyRadius = row->body_radius,
                 .clearanceRadius = row->clearance_radius,
                 .arrivalPrecision = row->arrival_precision,
                 .routing = std::move(*routing),
                 .visibility = static_cast<StationaryVisibilityPolicy>(row->visibility_policy),
                 .maximumPairChecks = static_cast<std::size_t>(row->maximum_pair_checks),
                 .modes = member.modes,
                 .execution = member.control});
        }
        for (std::size_t i = 0; i < fixedCount; ++i) {
            const auto* body = bodies.at(i);
            if (!body || !validStructure(body, sizeof(*body)))
                return RGN_NAVIGATION_INVALID_ARGUMENT;
            fixed.push_back({convert(body->position),
                             convert(body->velocity),
                             convert(body->acceleration),
                             convert(body->center_offset),
                             body->radius});
        }
        return RGN_NAVIGATION_SUCCESS;
    }
};
void writeForecast(const NavigationMotionScheduleSettings& value,
                   RgnMotionScheduleSettings& result) {
    result = RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    result.start_seconds = value.startSeconds;
    result.time_step = value.timeStep;
    result.maximum_steps = value.maximumSteps;
    result.goal_hold_seconds = value.goalHoldSeconds;
    result.center_offset = convert(value.centerOffset);
    result.braking = value.braking ? 1U : 0U;
}
RgnNavigationStatus retainResult(PreparedStationaryGroundCohort value,
                                 const std::shared_ptr<RetainedMemoryBudget>& budget,
                                 RgnPreparedStationaryCohort** output) {
    auto owner = std::make_unique<RgnPreparedStationaryCohort>();
    owner->budget = budget;
    owner->value = std::move(value);
    *output = owner.release();
    return RGN_NAVIGATION_SUCCESS;
}
} // namespace
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_prepare(const RgnStationaryCohortMember* input,
                              std::uint64_t count,
                              std::uint64_t stride,
                              const RgnStationaryGroundBody* fixed,
                              std::uint64_t fixedCount,
                              std::uint64_t fixedStride,
                              const RgnStationaryCohortGrant* grant,
                              const RgnExecutionControl* control,
                              RgnPreparedStationaryCohort** output) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null cohort output");
    *output = nullptr;
    constexpr auto maximum = std::numeric_limits<std::size_t>::max();
    if (!validStructure(grant, sizeof(*grant)) || count > maximum || stride > maximum
        || fixedCount > maximum || fixedStride > maximum || grant->maximum_bodies > maximum
        || grant->maximum_orders > maximum || grant->maximum_certificate_checks > maximum)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort extent/grant");
    return protect([&]() -> RgnNavigationStatus {
        const auto execution = executionControl(control);
        const auto forecast = grant->forecast ? motionScheduleSettings(grant->forecast)
                                              : std::optional{NavigationMotionScheduleSettings{}};
        if (!execution || !execution->memoryBudget || !forecast)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "explicit cohort ledger required");
        const StationaryCohortGrant requested{
            static_cast<std::size_t>(grant->maximum_bodies),
            static_cast<std::size_t>(grant->maximum_orders),
            static_cast<std::size_t>(grant->maximum_certificate_checks),
            grant->tracking_margin,
            *forecast};
        const StridedStructureArray<RgnStationaryCohortMember> rows(
            input, static_cast<std::size_t>(count), static_cast<std::size_t>(stride));
        const StridedStructureArray<RgnStationaryGroundBody> bodies(
            fixed, static_cast<std::size_t>(fixedCount), static_cast<std::size_t>(fixedStride));
        if (!rows.valid() || !bodies.valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort arrays");
        // Ungranted declarations must not allocate arrays proportional to an
        // unbounded caller count. Forward to the owning native validator with
        // empty spans: it checks these ceilings before reading any member/body.
        // O(1) transport work/storage, excluding native owner admission and ABI
        // facade allocation/reclamation. No default, quota or fallback is added.
        if (!requested.maximumBodies || !requested.maximumOrders
            || !requested.maximumCertificateChecks)
            return retainResult(prepareStationaryGroundCohort({}, {}, requested, *execution),
                                execution->memoryBudget,
                                output);
        if (count > requested.maximumBodies || fixedCount > requested.maximumBodies - count)
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "cohort body capacity exceeded");
        Capture capture(execution->memoryBudget.get());
        // N requests, B bodies, M mode identities: O(N+B+M) transport time/storage,
        // admitted before every allocation and before any world callback. The native
        // owner freezes its own generation while both copies coexist on the SAME
        // ledger. No type-punned enum span, graph/physics copy or algorithm lives here.
        // Oracle work, native capture, allocation/reclamation and ABI facades are separate.
        try {
            const auto status = capture.read(rows,
                                             static_cast<std::size_t>(count),
                                             bodies,
                                             static_cast<std::size_t>(fixedCount),
                                             execution->memoryBudget.get());
            if (status != RGN_NAVIGATION_SUCCESS)
                return fail(status, "invalid cohort member/body transport");
        } catch (const std::bad_alloc&) {
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "cohort transport admission refused");
        } catch (const std::length_error&) {
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "cohort transport extent refused");
        }
        return retainResult(
            prepareStationaryGroundCohort(capture.requests, capture.fixed, requested, *execution),
            execution->memoryBudget,
            output);
    });
}
extern "C" void RGN_NATIVE_CALL rgn_stationary_cohort_destroy(RgnPreparedStationaryCohort* value) {
    delete value;
}
extern "C" RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_info(
    const RgnPreparedStationaryCohort* owner, RgnStationaryCohortInfo* output) {
    using namespace rgn::ffi_detail;
    if (!owner || !validStructure(output, offsetof(RgnStationaryCohortInfo, has_initial_conflict)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort information output");
    const auto& value = owner->value.info();
    auto result = rgn_stationary_cohort_info_init();
    result.status = static_cast<RgnMovementPreparationStatus>(value.status);
    result.exhausted_order_space = value.exhaustedOrderSpace ? 1U : 0U;
    result.members = value.members;
    result.orders = value.orders;
    result.candidates = value.candidates;
    result.certificates = value.certificates;
    result.physical_steps = value.physicalSteps;
    result.certificate_checks = value.certificateChecks;
    result.observed_admitted_bytes = value.observedAdmittedBytes;
    result.begin_seconds = value.beginSeconds;
    result.end_seconds = value.endSeconds;
    if (const auto grant = owner->value.grant()) {
        result.has_grant = 1;
        result.maximum_bodies = grant->maximumBodies;
        result.maximum_orders = grant->maximumOrders;
        result.maximum_certificate_checks = grant->maximumCertificateChecks;
        result.tracking_margin = grant->trackingMargin;
        writeForecast(grant->forecast, result.forecast);
    }
    if (output->struct_size >= sizeof(result) && value.initialConflict) {
        const auto& conflict = *value.initialConflict;
        result.has_initial_conflict = 1;
        result.first_fixed = conflict.firstFixed ? 1U : 0U;
        result.first_index = conflict.firstIndex;
        result.second_fixed = conflict.secondFixed ? 1U : 0U;
        result.second_index = conflict.secondIndex;
    }
    writeStructurePrefix(output, result);
    return RGN_NAVIGATION_SUCCESS;
}
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_member(const RgnPreparedStationaryCohort* owner,
                             std::uint64_t index,
                             RgnStationaryCohortReceipt* output) {
    using namespace rgn::ffi_detail;
    if (!owner || !validStructure(output, sizeof(*output)) || index >= owner->value.info().members)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort member index/output");
    const auto value = *owner->value.member(static_cast<std::size_t>(index));
    auto result = rgn_stationary_cohort_receipt_init();
    result.identity = value.identity;
    result.intention_revision = value.revision;
    copyMovementState(value.initial, result.initial);
    result.center_offset = convert(value.centerOffset);
    result.body_radius = value.bodyRadius;
    result.source = {value.source.domain.value(), value.source.source, value.source.revision};
    result.pair_checks = value.pairChecks;
    result.expanded_nodes = value.expandedNodes;
    *output = result;
    return RGN_NAVIGATION_SUCCESS;
}
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_order(const RgnPreparedStationaryCohort* owner,
                            std::uint64_t* output,
                            std::uint64_t capacity,
                            std::uint64_t* written) {
    using namespace rgn::ffi_detail;
    if (!owner || !written || (capacity && !output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort order output");
    *written = owner->value.info().members;
    if (!output && capacity == 0)
        return RGN_NAVIGATION_SUCCESS;
    if (capacity < *written)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "insufficient cohort order capacity");
    for (std::size_t i = 0; i < *written; ++i)
        output[i] = *owner->value.order(i);
    return RGN_NAVIGATION_SUCCESS;
}
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_points(const RgnPreparedStationaryCohort* owner,
                             std::uint64_t member,
                             RgnTimedPoint* output,
                             std::uint64_t capacity,
                             std::uint64_t* written) {
    using namespace rgn::ffi_detail;
    if (!owner || !written || member >= owner->value.info().members || (capacity && !output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort point output");
    *written = owner->value.pointCount(static_cast<std::size_t>(member));
    if (!output && capacity == 0)
        return RGN_NAVIGATION_SUCCESS;
    if (capacity < *written)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "insufficient cohort point capacity");
    for (std::size_t i = 0; i < *written; ++i) {
        const auto point = *owner->value.point(static_cast<std::size_t>(member), i);
        output[i] = {convert(point.position), RGN_NATIVE_RESERVED_ZERO, point.seconds};
    }
    return RGN_NAVIGATION_SUCCESS;
}
extern "C" RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_candidate(
    const RgnPreparedStationaryCohort* owner, std::uint64_t member, RgnPreparedMovement** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null cohort candidate output");
    *output = nullptr;
    if (!owner || member >= owner->value.info().members)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort candidate index");
    return protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnPreparedMovement>();
        result->budget = owner->budget;
        result->value = owner->value.candidate(static_cast<std::size_t>(member));
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
extern "C" RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_source_status(
    const RgnPreparedStationaryCohort* owner, RgnMovementPreparationStatus* output) {
    using namespace rgn::ffi_detail;
    if (!owner || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cohort source status output");
    return protect([&]() -> RgnNavigationStatus {
        *output = static_cast<RgnMovementPreparationStatus>(owner->value.sourceStatus());
        return RGN_NAVIGATION_SUCCESS;
    });
}

namespace rgn::ffi_detail {
void bindStationaryCohort(RgnNativeApi& api) noexcept {
    api.stationary_cohort_prepare = &rgn_stationary_cohort_prepare;
    api.stationary_cohort_destroy = &rgn_stationary_cohort_destroy;
    api.stationary_cohort_info = &rgn_stationary_cohort_info;
    api.stationary_cohort_member = &rgn_stationary_cohort_member;
    api.stationary_cohort_order = &rgn_stationary_cohort_order;
    api.stationary_cohort_points = &rgn_stationary_cohort_points;
    api.stationary_cohort_candidate = &rgn_stationary_cohort_candidate;
    api.stationary_cohort_source_status = &rgn_stationary_cohort_source_status;
}
} // namespace rgn::ffi_detail
