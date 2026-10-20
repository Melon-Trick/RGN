#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h>
#include <rgn/ffi/motion/native_api_schedule_shared.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/preparation/entry.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>

struct RgnPreparedMovement {
    std::shared_ptr<rgn::RetainedMemoryBudget> budget;
    rgn::PreparedMovementController value;
};
using namespace rgn;
using namespace rgn::ffi_detail;
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_prepare(const RgnMovementController* controller,
                                const RgnMovementState* initial,
                                const RgnMovementPreparationSettings* settings,
                                RgnPreparedMovement** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null movement preparation output");
    *output = nullptr;
    if (!controller || !controller->value || !validStructure(initial, movementStateSize)
        || !validStructure(settings, sizeof(*settings)) || !settings->modes || !settings->mode_count
        || settings->mode_count
               > std::numeric_limits<std::size_t>::max() / sizeof(RgnMovementPredictionMode))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid movement preparation request");
    return protect([&]() -> RgnNavigationStatus {
        const auto schedule = settings->schedule
                                  ? motionScheduleSettings(settings->schedule)
                                  : std::optional{NavigationMotionScheduleSettings{}};
        const auto control = executionControl(settings->control);
        if (!schedule || !control)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid preparation execution settings");
        const std::span ids{settings->modes, static_cast<std::size_t>(settings->mode_count)};
        auto prepared =
            motion_detail::MovementPreparationAccess::prepare(*controller->value,
                                                              convertMovementState(*initial),
                                                              std::as_bytes(ids),
                                                              *schedule,
                                                              *control);
        auto owner = std::make_unique<RgnPreparedMovement>();
        if (prepared)
            owner->budget = control->memoryBudget;
        owner->value = std::move(prepared);
        *output = owner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_movement_preparation_destroy(RgnPreparedMovement* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_preparation_info(
    const RgnPreparedMovement* prepared, RgnMovementPreparationInfo* output) {
    if (!prepared || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid preparation information output");
    const auto& diagnostics = prepared->value.diagnostics();
    RgnMovementPreparationInfo info = RGN_MOVEMENT_PREPARATION_INFO_INIT;
    info.status = static_cast<RgnMovementPreparationStatus>(diagnostics.status);
    info.has_selected_mode = diagnostics.selected ? 1U : 0U;
    if (diagnostics.selected)
        info.selected_mode = static_cast<RgnMovementPredictionMode>(*diagnostics.selected);
    info.has_refusal = diagnostics.refusal ? 1U : 0U;
    if (diagnostics.refusal)
        info.refusal = static_cast<RgnTrajectorySegmentStatus>(*diagnostics.refusal);
    info.attempts = diagnostics.attempts;
    info.physical_steps = diagnostics.physicalSteps;
    info.segment_queries = diagnostics.segmentQueries;
    info.forecast_steps = prepared->value.forecastSteps();
    info.point_count = prepared->value.pointCount();
    copyMovementState(prepared->value.terminal(), info.terminal);
    *output = info;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_preparation_points(const RgnPreparedMovement* prepared,
                                RgnTimedPoint* points,
                                uint64_t capacity,
                                uint64_t* count) {
    if (!prepared || !count || (capacity && !points)
        || capacity > std::numeric_limits<std::size_t>::max() / sizeof(RgnTimedPoint))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid preparation point output");
    const auto size = prepared->value.pointCount();
    *count = static_cast<uint64_t>(size);
    if (!points && !capacity)
        return RGN_NAVIGATION_SUCCESS;
    if (capacity < size)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "preparation output capacity too small");
    for (std::size_t index = 0; index < size; ++index) {
        const auto point = *prepared->value.point(index);
        points[index] = {convert(point.position), RGN_NATIVE_RESERVED_ZERO, point.seconds};
    }
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_preparation_controller(
    const RgnPreparedMovement* prepared, RgnMovementController** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null prepared controller output");
    *output = nullptr;
    if (!prepared || !prepared->value.controller())
        return fail(RGN_NAVIGATION_NOT_READY, "preparation has no controller");
    return protect([&]() -> RgnNavigationStatus {
        RetainedMemoryBudget::Reservation storage;
        const auto bytes =
            motion_detail::controllerIdentifierStorage(prepared->value.controller()->agent());
        constexpr auto metadata = sizeof(MovementController) + sizeof(RgnMovementController)
                                  + sizeof(RetainedMemoryBudget::Reservation);
        if (!bytes || *bytes > std::numeric_limits<std::size_t>::max() - metadata)
            throw foundation_detail::MemoryBudgetExceeded{};
        if (prepared->budget) {
            auto admitted = prepared->budget->tryReserve(*bytes + metadata);
            if (!admitted)
                throw foundation_detail::MemoryBudgetExceeded{};
            storage = std::move(*admitted);
        }
        auto owner = std::make_unique<RgnMovementController>();
        auto snapshot = snapshotMotionController(*prepared->value.controller());
        if (!snapshot)
            return fail(RGN_NAVIGATION_NOT_READY, "prepared controller snapshot unavailable");
        owner->value = std::make_unique<MovementController>(std::move(*snapshot));
        if (prepared->budget)
            owner->preparationStorage =
                std::make_unique<RetainedMemoryBudget::Reservation>(std::move(storage));
        *output = owner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // extern "C"
