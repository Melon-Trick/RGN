#include <beyond_the_stars/native_api.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    BtsSteeringIntent settings = BTS_STEERING_INTENT_INIT;
    BtsSteeringObservation observation = BTS_STEERING_OBSERVATION_INIT;
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    BtsVec3 result = {0, 0, 0};
    if (bts_native_get_api(1, &api) != BTS_NAVIGATION_SUCCESS || !api.steering_evaluate)
        return EXIT_FAILURE;
    settings.target.x = 2;
    settings.mode = BTS_STEERING_FLEE;
    if (api.steering_evaluate(&observation, &settings, &result) != BTS_NAVIGATION_SUCCESS
        || result.x >= 0)
        return EXIT_FAILURE;
    for (uint32_t mode = 0; mode <= BTS_STEERING_MATCH_VELOCITY; ++mode) {
        settings.mode = mode;
        if (api.steering_evaluate(&observation, &settings, &result) != BTS_NAVIGATION_SUCCESS
            || !isfinite(result.x) || !isfinite(result.y) || !isfinite(result.z))
            return EXIT_FAILURE;
    }
    settings.mode = 999;
    if (api.steering_evaluate(&observation, &settings, &result) != BTS_NAVIGATION_INVALID_ARGUMENT
        || result.x != 0 || result.y != 0 || result.z != 0)
        return EXIT_FAILURE;
    settings.mode = BTS_STEERING_FLEE;
    settings.struct_size = sizeof(BtsStructureHeader);
    if (api.steering_evaluate(&observation, &settings, &result) != BTS_NAVIGATION_INVALID_ARGUMENT)
        return EXIT_FAILURE;
    settings.struct_size = sizeof(settings);
    settings.clockwise = 2;
    if (api.steering_evaluate(&observation, &settings, &result) != BTS_NAVIGATION_INVALID_ARGUMENT)
        return EXIT_FAILURE;
    puts("C steering dispatch, all modes, output clearing and invalid structures passed");
    return EXIT_SUCCESS;
}
