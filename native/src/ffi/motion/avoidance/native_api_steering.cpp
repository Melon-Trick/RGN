#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/intent/steering_intent.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <optional>
#include <string_view>

extern "C" RgnNavigationStatus RGN_NATIVE_CALL rgn_steering_evaluate(
    const RgnSteeringObservation* observation, const RgnSteeringIntent* settings, RgnVec3* output) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing steering output");
    *output = {};
    if (!validStructure(observation, sizeof(*observation))
        || !validStructure(settings, sizeof(*settings)) || settings->clockwise > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid steering structures");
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
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid steering observation or policy");
    *output = convert(*value);
    return RGN_NAVIGATION_SUCCESS;
}
