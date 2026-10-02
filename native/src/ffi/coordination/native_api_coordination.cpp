#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;

struct RgnCongestion {
    std::shared_ptr<NavigationCongestion> value;
    std::size_t maximumObservations{};
};

namespace {
RgnNavigationStatus evaluateReservation(RgnReservations* value,
                                        uint64_t revision,
                                        uint64_t agent,
                                        float radius,
                                        const RgnTimedPoint* points,
                                        uint64_t count,
                                        RgnReservationConflict* output,
                                        bool commit,
                                        NavigationReservationSchedule* schedule = nullptr) {
    if (!value || !validStructure(output, sizeof(*output)) || !points || count < 2
        || count > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation input/output");
    return protect([&]() -> RgnNavigationStatus {
        // Refuse oversized inputs before allocating the conversion buffer.
        const auto info = value->value->info();
        if (revision != info.revision || revision == 0 || count > value->maximumPoints) {
            output->status = revision != info.revision || revision == 0
                                 ? RGN_RESERVATION_STALE
                                 : RGN_RESERVATION_BUDGET_EXCEEDED;
            output->reserved = 0;
            output->other_agent = 0;
            output->seconds = 0;
            return RGN_NAVIGATION_SUCCESS;
        }
        std::vector<NavigationTimedPoint> converted;
        converted.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i) {
            if (points[i].reserved != 0)
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "reserved timed point field");
            converted.push_back({convert(points[i].position), points[i].seconds});
        }
        NavigationReservationConflict result;
        if (schedule) {
            *schedule = value->value->schedule(revision, agent, radius, converted);
            result = schedule->conflict;
        } else {
            result = commit ? value->value->reserve(revision, agent, radius, converted)
                            : value->value->check(revision, agent, radius, converted);
        }
        output->status = static_cast<uint32_t>(result.status);
        output->reserved = 0;
        output->other_agent = result.otherAgent;
        output->seconds = result.seconds;
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_reservation_trajectory(const RgnNavigationEngine* engine,
                                             const RgnNavigationEngineHandle* agent,
                                             const RgnMovementState* initial,
                                             const RgnMotionScheduleSettings* settings,
                                             RgnTimedPoint* points,
                                             uint64_t capacity,
                                             uint64_t* pointCount,
                                             RgnMovementState* terminal,
                                             uint64_t* steps,
                                             uint32_t* pathStatus) {
    if (!engine || !engine->value || !agent || !validStructure(initial, movementStateSize)
        || !validStructure(settings, offsetof(RgnMotionScheduleSettings, braking))
        || !validStructure(terminal, sizeof(*terminal)) || !pointCount || !steps || !pathStatus
        || (!points && capacity != 0) || settings->reserved != 0 || settings->reserved2 != 0
        || settings->maximum_steps > std::numeric_limits<std::size_t>::max() - 2)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid physical reservation preview");
    *pointCount = 0;
    *steps = 0;
    *pathStatus = RGN_PATH_INVALID_REQUEST;
    if (settings->struct_size != offsetof(RgnMotionScheduleSettings, braking)
        && (settings->struct_size < sizeof(*settings) || settings->braking > 1
            || settings->reserved3 != 0))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid braking settings extension");
    return protect([&]() -> RgnNavigationStatus {
        const auto config = NavigationMotionScheduleSettings{}
                                .start(settings->start_seconds)
                                .step(settings->time_step)
                                .steps(static_cast<std::size_t>(settings->maximum_steps))
                                .hold(settings->goal_hold_seconds)
                                .offset(convert(settings->center_offset))
                                .brake(hasField(settings,
                                                offsetof(RgnMotionScheduleSettings, braking),
                                                sizeof(settings->braking))
                                       && settings->braking != 0);
        const auto result = engine->value->reservationTrajectory(
            agentHandle(*agent), convertMovementState(*initial), config);
        *pathStatus = static_cast<uint32_t>(result.status);
        *steps = result.steps;
        *pointCount = result.points.size();
        if (capacity < result.points.size() || (!points && !result.points.empty()))
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "physical reservation output capacity");
        if (points)
            for (std::size_t i = 0; i < result.points.size(); ++i)
                points[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
        copyMovementState(result.terminal, *terminal);
        return RGN_NAVIGATION_SUCCESS;
    });
}
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_reservation_execution(RgnNavigationEngine* engine,
                                                const RgnNavigationEngineHandle* agent,
                                                const RgnReservations* table,
                                                uint64_t revision,
                                                uint64_t identity,
                                                float radius,
                                                const RgnVec3* center_offset) {
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || (table && !center_offset))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation execution binding");
    return protect([&]() -> RgnNavigationStatus {
        std::optional<NavigationReservationExecution> execution;
        if (table)
            execution = NavigationReservationExecution{}
                            .source(table->value)
                            .owner(revision, identity)
                            .body(radius, convert(*center_offset));
        return engine->value->setReservationExecution(agentHandle(*agent), std::move(execution))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "reservation execution binding refused");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_reservation_execution_status(const RgnNavigationEngine* engine,
                                                   const RgnNavigationEngineHandle* agent,
                                                   RgnReservationConflict* output) {
    if (!engine || !engine->value || !agent || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation execution status");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = engine->value->reservationExecutionStatus(agentHandle(*agent));
        if (!result)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "agent has no reservation execution result");
        output->status = static_cast<uint32_t>(result->status);
        output->reserved = 0;
        output->other_agent = result->otherAgent;
        output->seconds = result->seconds;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_collect(RgnCongestion* value,
                                  uint64_t domain,
                                  uint64_t source,
                                  uint64_t revision,
                                  double seconds,
                                  const RgnCongestionObservation* observations,
                                  uint64_t count) {
    if (!value || (!observations && count != 0))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion frame");
    if (count > value->maximumObservations)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "congestion frame exceeds capacity");
    return protect([&]() -> RgnNavigationStatus {
        std::vector<NavigationCongestionObservation> frame;
        frame.reserve(static_cast<std::size_t>(count));
        for (uint64_t i = 0; i < count; ++i) {
            const auto& row = observations[i];
            frame.push_back({row.id,
                             {convert(row.bounds.min), convert(row.bounds.max)},
                             row.pressure,
                             row.seconds});
        }
        return value->value->collect(
                   {NavDomain::fromValue(domain), source, revision}, seconds, frame)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid or stale congestion frame");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_collect_congestion(RgnNavigationEngine* engine,
                                         RgnCongestion* value,
                                         uint64_t domain,
                                         uint64_t source,
                                         uint64_t revision,
                                         double seconds,
                                         float padding,
                                         float pressure) {
    if (!engine || !engine->value || !value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine traffic source");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->collectCongestion(value->value,
                                                {NavDomain::fromValue(domain), source, revision},
                                                seconds,
                                                padding,
                                                pressure)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "traffic frame rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_congestion(RgnNavigationEngine* engine, const RgnCongestion* congestion) {
    if (!engine || !engine->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion engine");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->setCongestion(congestion ? congestion->value : nullptr)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                          "engine congestion requires an initialized world-scoped source");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_create(const RgnCongestionSettings* settings, RgnCongestion** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null congestion output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || settings->scope > RGN_CONGESTION_WORLD
        || settings->maximum_observations > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion settings");
    const NavigationCongestionSettings config{
        static_cast<std::size_t>(settings->maximum_observations),
        settings->half_life_seconds,
        settings->expiry_seconds,
        settings->blend_factor,
        settings->deadband,
        settings->maximum_penalty,
        static_cast<CongestionScope>(settings->scope)};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion limits");
    return protect([&] {
        *output = new RgnCongestion{std::make_shared<NavigationCongestion>(config),
                                    config.maximumObservations};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_congestion_destroy(RgnCongestion* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_congestion_advance(
    RgnCongestion* value, uint64_t domain, uint64_t source, uint64_t revision, double seconds) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null congestion");
    return protect([&]() -> RgnNavigationStatus {
        return value->value->advance({NavDomain::fromValue(domain), source, revision}, seconds)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion stamp/time");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_congestion_observe(RgnCongestion* value,
                                                                      uint64_t id,
                                                                      const RgnAabb* bounds,
                                                                      float pressure) {
    if (!value || !bounds || id == 0 || !std::isfinite(pressure) || pressure < 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion observation");
    const Aabb box{convert(bounds->min), convert(bounds->max)};
    if (!box.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion bounds");
    return protect([&]() -> RgnNavigationStatus {
        return value->value->observe(id, box, pressure)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_NOT_READY,
                          "congestion uninitialized or capacity exhausted");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_capture(const RgnCongestion* value,
                                  const RgnNavigationQueryPolicy* base,
                                  RgnNavigationQueryPolicy** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null congestion policy output");
    *output = nullptr;
    if (!value || (base && !base->value))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion/base policy");
    return protect([&]() -> RgnNavigationStatus {
        auto policy = value->value->capture(base ? base->value : nullptr);
        if (!policy)
            return fail(RGN_NAVIGATION_NOT_READY, "congestion not initialized");
        *output = new RgnNavigationQueryPolicy{std::move(policy)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_observations(const RgnCongestion* value,
                                       RgnCongestionObservation* output,
                                       uint64_t capacity,
                                       uint64_t* count) {
    if (!value || !count || (capacity > 0 && !output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid congestion observation output");
    return protect([&]() -> RgnNavigationStatus {
        const auto rows = value->value->observations();
        *count = rows.size();
        if (capacity == 0)
            return RGN_NAVIGATION_SUCCESS;
        if (capacity < rows.size())
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "congestion observation capacity");
        for (std::size_t i = 0; i < rows.size(); ++i)
            output[i] = {rows[i].id,
                         {convert(rows[i].bounds.min), convert(rows[i].bounds.max)},
                         rows[i].pressure,
                         0,
                         rows[i].seconds};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_create(
    const RgnReservationSettings* settings, RgnReservations** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null reservations output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings))
        || settings->maximum_agents > std::numeric_limits<std::size_t>::max()
        || settings->maximum_points > std::numeric_limits<std::size_t>::max()
        || settings->maximum_delay_steps >= std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation limits");
    const NavigationReservationSettings config{
        static_cast<std::size_t>(settings->maximum_agents),
        static_cast<std::size_t>(settings->maximum_points),
        settings->delay_step_seconds,
        static_cast<std::size_t>(settings->maximum_delay_steps)};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation limits");
    return protect([&] {
        *output = new RgnReservations{std::make_shared<NavigationReservations>(config),
                                      config.maximumPoints,
                                      config.maximumAgents};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_reservations_destroy(RgnReservations* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_reserve_all(RgnReservations* value,
                                        uint64_t revision,
                                        const RgnReservationRequest* requests,
                                        uint64_t count,
                                        RgnReservationConflict* output) {
    if (!value || !validStructure(output, sizeof(*output)) || (count > 0 && !requests))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation group");
    return protect([&]() -> RgnNavigationStatus {
        NavigationReservationConflict result;
        const auto current = value->value->info();
        std::size_t points{};
        if (revision == 0 || revision != current.revision)
            result.status = ReservationStatus::stale;
        else if (count > value->maximumAgents)
            result.status = ReservationStatus::budgetExceeded;
        else {
            for (uint64_t i = 0; i < count; ++i) {
                const auto& request = requests[i];
                if (request.point_count > value->maximumPoints - points) {
                    result.status = ReservationStatus::budgetExceeded;
                    break;
                }
                if (request.reserved != 0 || (!request.points && request.point_count > 0))
                    return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid group point array");
                points += static_cast<std::size_t>(request.point_count);
            }
            if (result.status == ReservationStatus::success) {
                std::vector<NavigationTimedPoint> storage;
                std::vector<NavigationReservationRequest> converted;
                storage.reserve(points);
                converted.reserve(static_cast<std::size_t>(count));
                for (uint64_t i = 0; i < count; ++i) {
                    const auto& request = requests[i];
                    const auto first = storage.size();
                    for (uint64_t j = 0; j < request.point_count; ++j)
                        storage.push_back(
                            {convert(request.points[j].position), request.points[j].seconds});
                    converted.push_back(
                        {request.agent,
                         request.radius,
                         std::span<const NavigationTimedPoint>{storage}.subspan(
                             first, static_cast<std::size_t>(request.point_count))});
                }
                result = value->value->reserveAll(revision, converted);
            }
        }
        output->status = static_cast<uint32_t>(result.status);
        output->reserved = 0;
        output->other_agent = result.otherAgent;
        output->seconds = result.seconds;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_advance(RgnReservations* value,
                                                                        uint64_t revision,
                                                                        double seconds,
                                                                        uint32_t* status) {
    if (!value || !status)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation clock");
    return protect([&] {
        *status = static_cast<uint32_t>(value->value->advance(revision, seconds));
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_sample(const RgnReservations* value,
                                   uint64_t revision,
                                   uint64_t agent,
                                   double seconds,
                                   RgnReservationSample* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation sample output");
    return protect([&] {
        const auto result = value->value->sample(revision, agent, seconds);
        output->status = static_cast<uint32_t>(result.status);
        output->reserved = output->reserved2 = 0;
        output->position = convert(result.position);
        output->velocity = convert(result.velocity);
        output->next_seconds = result.nextSeconds;
        output->radius = result.radius;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_check_step(const RgnReservations* value,
                                       uint64_t revision,
                                       uint64_t agent,
                                       float radius,
                                       const RgnTimedPoint* from,
                                       const RgnTimedPoint* to,
                                       RgnReservationConflict* output) {
    if (!value || !from || !to || from->reserved != 0 || to->reserved != 0
        || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation step");
    return protect([&] {
        const auto result = value->value->checkStep(revision,
                                                    agent,
                                                    radius,
                                                    {convert(from->position), from->seconds},
                                                    {convert(to->position), to->seconds});
        output->status = static_cast<uint32_t>(result.status);
        output->reserved = 0;
        output->other_agent = result.otherAgent;
        output->seconds = result.seconds;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_release(RgnReservations* value,
                                                                        uint64_t revision,
                                                                        uint64_t agent,
                                                                        uint32_t* status) {
    if (!value || !status)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation release");
    return protect([&] {
        *status = static_cast<uint32_t>(value->value->release(revision, agent));
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_check(RgnReservations* value,
                                  uint64_t revision,
                                  uint64_t agent,
                                  float radius,
                                  const RgnTimedPoint* points,
                                  uint64_t count,
                                  RgnReservationConflict* output) {
    return evaluateReservation(value, revision, agent, radius, points, count, output, false);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_reserve(RgnReservations* value,
                                    uint64_t revision,
                                    uint64_t agent,
                                    float radius,
                                    const RgnTimedPoint* points,
                                    uint64_t count,
                                    RgnReservationConflict* output) {
    return evaluateReservation(value, revision, agent, radius, points, count, output, true);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_info(const RgnReservations* value,
                                                                     RgnReservationInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reservation info output");
    return protect([&] {
        const auto info = value->value->info();
        output->revision = info.revision;
        output->seconds = info.seconds;
        output->agents = info.agents;
        output->points = info.points;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_schedule(RgnReservations* value,
                                     uint64_t revision,
                                     uint64_t agent,
                                     float radius,
                                     const RgnTimedPoint* points,
                                     uint64_t count,
                                     RgnTimedPoint* scheduled,
                                     uint64_t capacity,
                                     uint64_t* scheduled_count,
                                     double* delay_seconds,
                                     uint64_t* attempts,
                                     RgnReservationConflict* output) {
    if (!scheduled || !scheduled_count || !delay_seconds || !attempts
        || count == std::numeric_limits<uint64_t>::max() || capacity < count + 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "schedule output must hold input plus waiting point");
    *scheduled_count = 0;
    *delay_seconds = 0;
    *attempts = 0;
    NavigationReservationSchedule result;
    const auto status =
        evaluateReservation(value, revision, agent, radius, points, count, output, false, &result);
    if (status != RGN_NAVIGATION_SUCCESS)
        return status;
    *scheduled_count = result.points.size();
    *delay_seconds = result.delaySeconds;
    *attempts = result.attempts;
    for (std::size_t i = 0; i < result.points.size(); ++i)
        scheduled[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
    return RGN_NAVIGATION_SUCCESS;
}
}
