#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/recovery_forecast.h>
#include <rgn/motion/control/reservation/recovery_validation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <new>
#include <utility>

#include "cbs_scratch_resource.h"
#include "forecast_point_storage_fixture.h"

using namespace rgn;
using namespace rgn::motion_detail;
namespace {
void verify(float scale) {
    struct LegacyForecast {
        NavigationMotionSchedule metadata;
        ForecastPointStorage packed;
    };
    struct LegacyPrepared {
        NavigationReservationExecution execution;
        MovementState observed;
        LegacyForecast schedule;
        bool canWait;
    };
    static_assert(sizeof(MotionForecast) == sizeof(LegacyForecast));
    static_assert(alignof(MotionForecast) == alignof(LegacyForecast));
    static_assert(sizeof(PreparedMotionForecast) == sizeof(LegacyPrepared));
    Path path;
    path.points = {{{0, 0, 0}}, {{8 * scale, 0, 0}}};
    MovementController controller;
    forecast_test::require(controller.setMotionPlan(MotionPlan::buildConstrained(
                               path, std::make_shared<forecast_test::OpenConstraint>(), .1F)),
                           "catalog forecast fixture plan");
    NavigationReservationRecoveryAgent agent{&controller, {}, {}};
    NavigationReservationInfo stamp;
    auto settings = NavigationReservationRecoverySettings{}.step(.03125F).steps(16).points(65536);
    struct ObservedForecast {
        MotionForecast value;
        MotionForecastLimit limit;
    };
    const auto forecast = [&](std::size_t points, const RecoveryForecast* external = nullptr) {
        MotionForecastLimit limit{MotionForecastLimit::points};
        auto value = forecastRecoveryStorage(
            agent, stamp, settings, points, external, std::pmr::get_default_resource(), &limit);
        return ObservedForecast{std::move(value), limit};
    };
    auto workLimited = forecast(65536);
    forecast_test::require(workLimited.value.metadata.status == PathStatus::budgetExceeded
                               && workLimited.value.metadata.steps == settings.maximumSteps
                               && workLimited.limit == MotionForecastLimit::steps
                               && workLimited.value.points().empty(),
                           "ordinary native work exhaustion is not an optional point refusal");
    auto pointLimited = forecast(4);
    forecast_test::require(pointLimited.value.metadata.status == PathStatus::budgetExceeded
                               && pointLimited.value.metadata.steps == 2
                               && pointLimited.limit == MotionForecastLimit::points
                               && pointLimited.value.points().empty(),
                           "native clamped rollout certifies the point grant as its limit");

    std::size_t calls{};
    RecoveryForecast external{[&](const auto& preview) {
                                  ++calls;
                                  NavigationMotionSchedule result;
                                  result.status = PathStatus::budgetExceeded;
                                  result.steps = preview.maximumSteps;
                                  return result;
                              },
                              true};
    auto preflight = forecast(2, &external);
    forecast_test::require(preflight.limit == MotionForecastLimit::points && calls == 0,
                           "known minimum point refusal precedes foreign prediction");
    auto unknown = forecast(4, &external);
    forecast_test::require(unknown.value.metadata.status == PathStatus::budgetExceeded
                               && unknown.limit == MotionForecastLimit::none && calls == 1,
                           "foreign work/allocator refusal is not relabeled from its step count");
    external.predict = [&](const auto&) {
        NavigationMotionSchedule result;
        result.status = PathStatus::staleVolume;
        return result;
    };
    auto stale = forecast(4, &external);
    forecast_test::require(stale.value.metadata.status == PathStatus::staleVolume
                               && stale.limit == MotionForecastLimit::none,
                           "source refusal retains its original status");

    auto cancellation = std::make_shared<std::atomic_bool>(true);
    settings.cbsSettings.execution.cancellationFlag = cancellation;
    auto cancelled = forecast(2, &external);
    forecast_test::require(cancelled.value.metadata.status == PathStatus::cancelled
                               && cancelled.limit == MotionForecastLimit::none,
                           "cancellation takes priority over point preflight");
    cancellation->store(false);
    external.predict = [&](const auto&) {
        cancellation->store(true);
        NavigationMotionSchedule result;
        result.status = PathStatus::budgetExceeded;
        return result;
    };
    auto afterCallback = forecast(4, &external);
    forecast_test::require(afterCallback.value.metadata.status == PathStatus::cancelled
                               && afterCallback.limit == MotionForecastLimit::none,
                           "post-callback cancellation cannot be converted to optional success");
    settings.cbsSettings.execution = {};

    cbs_test::CbsScratchResource failing;
    MotionForecastLimit allocationLimit{MotionForecastLimit::points};
    failing.failAt = 1;
    bool allocationFailed{};
    try {
        (void)forecastRecoveryStorage(
            agent, stamp, settings, 65536, nullptr, &failing, &allocationLimit);
    } catch (const std::bad_alloc&) {
        allocationFailed = true;
    }
    forecast_test::require(allocationFailed && failing.liveBytes == 0
                               && allocationLimit == MotionForecastLimit::none,
                           "allocation failure propagates without a point-grant receipt");
    settings.steps(8192);
    auto complete = forecast(65536);
    forecast_test::require(complete.value.metadata.status == PathStatus::success
                               && complete.limit == MotionForecastLimit::none
                               && complete.value.points().size() > 2,
                           "successful native forecast carries no exhaustion reason");
    agent.controller = nullptr;
    auto held = forecast(2);
    forecast_test::require(held.value.metadata.status == PathStatus::success
                               && held.value.points().size() == 2
                               && held.limit == MotionForecastLimit::none,
                           "stationary hold fits its exact two-point grant");
}
} // namespace
int main() {
    try {
        for (float scale : {.5F, 1.F, 3.F})
            verify(scale);
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
