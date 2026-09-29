#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/intent/steering_intent.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <optional>
#include <string_view>

extern "C" BtsNavigationStatus BTS_NATIVE_CALL bts_steering_evaluate(
    const BtsSteeringObservation* observation, const BtsSteeringIntent* settings, BtsVec3* output) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing steering output");
    *output = {};
    if (!validStructure(observation, sizeof(*observation))
        || !validStructure(settings, sizeof(*settings)) || settings->clockwise > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid steering structures");
    SteeringIntentSettings intent;
    intent.mode = static_cast<SteeringMode>(settings->mode);
    intent.target = convert(settings->target);
    intent.targetVelocity = convert(settings->target_velocity);
    intent.up = convert(settings->up);
    intent.maximumSpeed = settings->maximum_speed;
    intent.stoppingDistance = settings->stopping_distance;
    intent.slowingDistance = settings->slowing_distance;
    intent.safeDistance = settings->safe_distance;
    intent.predictionSeconds = settings->prediction_seconds;
    intent.orbitRadius = settings->orbit_radius;
    intent.responseSeconds = settings->response_seconds;
    intent.clockwise = settings->clockwise != 0;
    const auto value = SteeringIntent::evaluate({convert(observation->position),
                                                 convert(observation->velocity),
                                                 convert(observation->forward)},
                                                intent);
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid steering observation or policy");
    *output = convert(*value);
    return BTS_NAVIGATION_SUCCESS;
}
