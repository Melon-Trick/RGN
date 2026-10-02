#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/ffi/coordination/native_api_traffic_shared.h>
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>
using namespace rgn;
using namespace rgn::ffi_detail;
RgnNavigationStatus RGN_NATIVE_CALL
rgn_traffic_compare_forecasts(const RgnTrafficForecast* current,
                              const RgnTrafficForecast* candidate,
                              const RgnNavigationQueryPolicy* traffic,
                              const RgnTrafficSettings* settings,
                              const RgnExecutionControl* execution,
                              RgnTrafficInfo* output) {
    const auto config = trafficSettings(settings);
    const auto control = executionControl(execution);
    if (!config || !control || !traffic || !traffic->value
        || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid traffic forecast comparison");
    const std::array inputs{current, candidate};
    std::size_t bytes{};
    for (const auto* input : inputs) {
        if (!validStructure(input, sizeof(*input)) || input->reserved
            || input->path_status > RGN_PATH_TIMED_OUT || !input->schedule
            || input->schedule->point_offset || input->schedule->point_count != input->point_count
            || !validStructure(&input->schedule->terminal, movementStateSize)
            || (input->point_count && !input->points) || (input->stamp_count && !input->stamps)
            || (input->path_status == RGN_PATH_SUCCESS
                && (input->point_count < 2 || input->stamp_count != input->point_count - 1))
            || (input->path_status != RGN_PATH_SUCCESS
                && (input->point_count || input->stamp_count)))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid traffic forecast buffers");
        if (input->point_count > config->maximumForecastSteps + 2
            || input->schedule->steps > config->maximumForecastSteps)
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "traffic forecast work budget");
        constexpr auto perPoint = sizeof(NavigationTimedPoint) + sizeof(TrajectoryConstraintStamp);
        if (input->point_count > (std::numeric_limits<std::size_t>::max() - bytes) / perPoint)
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "traffic forecast storage overflow");
        bytes += static_cast<std::size_t>(input->point_count) * perPoint;
    }
    return protect([&]() -> RgnNavigationStatus {
        NavigationTrafficResult result;
        result.decision = NavigationTrafficDecision::failed;
        result.status = query_detail::interruptionStatus(*control);
        if (result.status != PathStatus::success) {
            copyTraffic(result, *output);
            return RGN_NAVIGATION_SUCCESS;
        }
        std::optional<RetainedMemoryBudget::Reservation> memory;
        if (control->memoryBudget) {
            memory = control->memoryBudget->tryReserve(bytes);
            if (!memory) {
                result.status = PathStatus::budgetExceeded;
                copyTraffic(result, *output);
                return RGN_NAVIGATION_SUCCESS;
            }
        }
        std::array<NavigationMotionSchedule, 2> schedules;
        std::array<std::vector<TrajectoryConstraintStamp>, 2> stamps;
        for (std::size_t a = 0; a < inputs.size(); ++a) {
            const auto& input = *inputs[a];
            auto& schedule = schedules[a];
            schedule.status = static_cast<PathStatus>(input.path_status);
            schedule.steps = static_cast<std::size_t>(input.schedule->steps);
            schedule.terminal = convertMovementState(input.schedule->terminal);
            schedule.points.reserve(static_cast<std::size_t>(input.point_count));
            stamps[a].reserve(static_cast<std::size_t>(input.stamp_count));
            for (std::size_t i = 0; i < input.point_count; ++i) {
                result.status = query_detail::interruptionStatus(*control);
                if (result.status != PathStatus::success) {
                    copyTraffic(result, *output);
                    return RGN_NAVIGATION_SUCCESS;
                }
                if (input.points[i].reserved)
                    return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid timed point padding");
                schedule.points.push_back(
                    {convert(input.points[i].position), input.points[i].seconds});
                if (i < input.stamp_count)
                    stamps[a].push_back({NavDomain::fromValue(input.stamps[i].domain),
                                         input.stamps[i].source,
                                         input.stamps[i].revision});
            }
        }
        result = compareTrafficForecasts(
            {schedules[0], stamps[0], current->maximum_speed, convert(current->destination)},
            {schedules[1], stamps[1], candidate->maximum_speed, convert(candidate->destination)},
            *traffic->value,
            *config,
            *control);
        copyTraffic(result, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
