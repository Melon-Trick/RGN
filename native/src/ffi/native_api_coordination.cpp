#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsCongestion {
    std::shared_ptr<NavigationCongestion> value;
};
struct BtsReservations {
    NavigationReservations value;
    std::size_t maximumPoints{};
};

namespace {
BtsNavigationStatus evaluateReservation(BtsReservations* value,
                                        uint64_t revision,
                                        uint64_t agent,
                                        float radius,
                                        const BtsTimedPoint* points,
                                        uint64_t count,
                                        BtsReservationConflict* output,
                                        bool commit,
                                        NavigationReservationSchedule* schedule = nullptr) {
    if (!value || !validStructure(output, sizeof(*output)) || !points || count < 2
        || count > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation input/output");
    return protect([&]() -> BtsNavigationStatus {
        // Refuse oversized inputs before allocating the conversion buffer.
        const auto info = value->value.info();
        if (revision != info.revision || revision == 0 || count > value->maximumPoints) {
            output->status = revision != info.revision || revision == 0
                                 ? BTS_RESERVATION_STALE
                                 : BTS_RESERVATION_BUDGET_EXCEEDED;
            output->reserved = 0;
            output->other_agent = 0;
            output->seconds = 0;
            return BTS_NAVIGATION_SUCCESS;
        }
        std::vector<NavigationTimedPoint> converted;
        converted.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i) {
            if (points[i].reserved != 0)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "reserved timed point field");
            converted.push_back({convert(points[i].position), points[i].seconds});
        }
        NavigationReservationConflict result;
        if (schedule) {
            *schedule = value->value.schedule(revision, agent, radius, converted);
            result = schedule->conflict;
        } else {
            result = commit ? value->value.reserve(revision, agent, radius, converted)
                            : value->value.check(revision, agent, radius, converted);
        }
        output->status = static_cast<uint32_t>(result.status);
        output->reserved = 0;
        output->other_agent = result.otherAgent;
        output->seconds = result.seconds;
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_set_congestion(BtsNavigationEngine* engine, const BtsCongestion* congestion) {
    if (!engine || !engine->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion engine");
    return protect([&]() -> BtsNavigationStatus {
        return engine->value->setCongestion(congestion ? congestion->value : nullptr)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                          "engine congestion requires an initialized world-scoped source");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_congestion_create(const BtsCongestionSettings* settings, BtsCongestion** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null congestion output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || settings->scope > BTS_CONGESTION_WORLD
        || settings->maximum_observations > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion settings");
    const NavigationCongestionSettings config{
        static_cast<std::size_t>(settings->maximum_observations),
        settings->half_life_seconds,
        settings->expiry_seconds,
        settings->blend_factor,
        settings->deadband,
        settings->maximum_penalty,
        static_cast<CongestionScope>(settings->scope)};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion limits");
    return protect([&] {
        *output = new BtsCongestion{std::make_shared<NavigationCongestion>(config)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_congestion_destroy(BtsCongestion* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_advance(
    BtsCongestion* value, uint64_t domain, uint64_t source, uint64_t revision, double seconds) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null congestion");
    return protect([&]() -> BtsNavigationStatus {
        return value->value->advance({NavDomain::fromValue(domain), source, revision}, seconds)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion stamp/time");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_observe(BtsCongestion* value,
                                                                      uint64_t id,
                                                                      const BtsAabb* bounds,
                                                                      float pressure) {
    if (!value || !bounds || id == 0 || !std::isfinite(pressure) || pressure < 0)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion observation");
    const Aabb box{convert(bounds->min), convert(bounds->max)};
    if (!box.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion bounds");
    return protect([&]() -> BtsNavigationStatus {
        return value->value->observe(id, box, pressure)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_NOT_READY,
                          "congestion uninitialized or capacity exhausted");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_congestion_capture(const BtsCongestion* value,
                                  const BtsNavigationQueryPolicy* base,
                                  BtsNavigationQueryPolicy** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null congestion policy output");
    *output = nullptr;
    if (!value || (base && !base->value))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion/base policy");
    return protect([&]() -> BtsNavigationStatus {
        auto policy = value->value->capture(base ? base->value : nullptr);
        if (!policy)
            return fail(BTS_NAVIGATION_NOT_READY, "congestion not initialized");
        *output = new BtsNavigationQueryPolicy{std::move(policy)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_congestion_observations(const BtsCongestion* value,
                                       BtsCongestionObservation* output,
                                       uint64_t capacity,
                                       uint64_t* count) {
    if (!value || !count || (capacity > 0 && !output))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid congestion observation output");
    return protect([&]() -> BtsNavigationStatus {
        const auto rows = value->value->observations();
        *count = rows.size();
        if (capacity == 0)
            return BTS_NAVIGATION_SUCCESS;
        if (capacity < rows.size())
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "congestion observation capacity");
        for (std::size_t i = 0; i < rows.size(); ++i)
            output[i] = {rows[i].id,
                         {convert(rows[i].bounds.min), convert(rows[i].bounds.max)},
                         rows[i].pressure,
                         0,
                         rows[i].seconds};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_create(
    const BtsReservationSettings* settings, BtsReservations** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null reservations output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings))
        || settings->maximum_agents > std::numeric_limits<std::size_t>::max()
        || settings->maximum_points > std::numeric_limits<std::size_t>::max()
        || settings->maximum_delay_steps >= std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation limits");
    const NavigationReservationSettings config{
        static_cast<std::size_t>(settings->maximum_agents),
        static_cast<std::size_t>(settings->maximum_points),
        settings->delay_step_seconds,
        static_cast<std::size_t>(settings->maximum_delay_steps)};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation limits");
    return protect([&] {
        *output = new BtsReservations{NavigationReservations{config}, config.maximumPoints};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_reservations_destroy(BtsReservations* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_advance(BtsReservations* value,
                                                                        uint64_t revision,
                                                                        double seconds,
                                                                        uint32_t* status) {
    if (!value || !status)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation clock");
    return protect([&] {
        *status = static_cast<uint32_t>(value->value.advance(revision, seconds));
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_release(BtsReservations* value,
                                                                        uint64_t revision,
                                                                        uint64_t agent,
                                                                        uint32_t* status) {
    if (!value || !status)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation release");
    return protect([&] {
        *status = static_cast<uint32_t>(value->value.release(revision, agent));
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_reservations_check(BtsReservations* value,
                                  uint64_t revision,
                                  uint64_t agent,
                                  float radius,
                                  const BtsTimedPoint* points,
                                  uint64_t count,
                                  BtsReservationConflict* output) {
    return evaluateReservation(value, revision, agent, radius, points, count, output, false);
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_reservations_reserve(BtsReservations* value,
                                    uint64_t revision,
                                    uint64_t agent,
                                    float radius,
                                    const BtsTimedPoint* points,
                                    uint64_t count,
                                    BtsReservationConflict* output) {
    return evaluateReservation(value, revision, agent, radius, points, count, output, true);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_info(const BtsReservations* value,
                                                                     BtsReservationInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reservation info output");
    return protect([&] {
        const auto info = value->value.info();
        output->revision = info.revision;
        output->seconds = info.seconds;
        output->agents = info.agents;
        output->points = info.points;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_reservations_schedule(BtsReservations* value,
                                     uint64_t revision,
                                     uint64_t agent,
                                     float radius,
                                     const BtsTimedPoint* points,
                                     uint64_t count,
                                     BtsTimedPoint* scheduled,
                                     uint64_t capacity,
                                     uint64_t* scheduled_count,
                                     double* delay_seconds,
                                     uint64_t* attempts,
                                     BtsReservationConflict* output) {
    if (!scheduled || !scheduled_count || !delay_seconds || !attempts
        || count == std::numeric_limits<uint64_t>::max() || capacity < count + 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "schedule output must hold input plus waiting point");
    *scheduled_count = 0;
    *delay_seconds = 0;
    *attempts = 0;
    NavigationReservationSchedule result;
    const auto status =
        evaluateReservation(value, revision, agent, radius, points, count, output, false, &result);
    if (status != BTS_NAVIGATION_SUCCESS)
        return status;
    *scheduled_count = result.points.size();
    *delay_seconds = result.delaySeconds;
    *attempts = result.attempts;
    for (std::size_t i = 0; i < result.points.size(); ++i)
        scheduled[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
    return BTS_NAVIGATION_SUCCESS;
}
}
