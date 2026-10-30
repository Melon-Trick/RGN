#include <rgn/native_api.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    RgnSteeringIntent settings = RGN_STEERING_INTENT_INIT;
    RgnSteeringObservation observation = RGN_STEERING_OBSERVATION_INIT;
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    RgnVec3 result = {0, 0, 0};
    if (rgn_native_get_api(1, &api) != RGN_NAVIGATION_SUCCESS || !api.steering_evaluate)
        return EXIT_FAILURE;
    settings.target.x = 2;
    settings.mode = RGN_STEERING_FLEE;
    if (api.steering_evaluate(&observation, &settings, &result) != RGN_NAVIGATION_SUCCESS
        || result.x >= 0)
        return EXIT_FAILURE;
    for (uint32_t mode = 0; mode <= RGN_STEERING_MATCH_VELOCITY; ++mode) {
        settings.mode = mode;
        if (api.steering_evaluate(&observation, &settings, &result) != RGN_NAVIGATION_SUCCESS
            || !isfinite(result.x) || !isfinite(result.y) || !isfinite(result.z))
            return EXIT_FAILURE;
    }
    settings.mode = 999;
    if (api.steering_evaluate(&observation, &settings, &result) != RGN_NAVIGATION_INVALID_ARGUMENT
        || result.x != 0 || result.y != 0 || result.z != 0)
        return EXIT_FAILURE;
    settings.mode = RGN_STEERING_FLEE;
    settings.struct_size = sizeof(RgnStructureHeader);
    if (api.steering_evaluate(&observation, &settings, &result) != RGN_NAVIGATION_INVALID_ARGUMENT)
        return EXIT_FAILURE;
    settings.struct_size = sizeof(settings);
    settings.clockwise = 2;
    if (api.steering_evaluate(&observation, &settings, &result) != RGN_NAVIGATION_INVALID_ARGUMENT)
        return EXIT_FAILURE;
    puts("C steering dispatch, all modes, output clearing and invalid structures passed");
    return EXIT_SUCCESS;
}
