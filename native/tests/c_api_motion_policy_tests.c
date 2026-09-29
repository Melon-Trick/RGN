#include <beyond_the_stars/native_api.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_buffer.h"
#include "c_api_test_check.h"

static int accepts(const BtsMovementControllerSettings* settings, int expected) {
    BtsNavigationAgentProfile agent = BTS_NAVIGATION_AGENT_PROFILE_INIT;
    BtsMovementController* controller = NULL;
    BtsNavigationStatus status = bts_movement_controller_create(&agent, settings, &controller);
    int matched = expected ? status == BTS_NAVIGATION_SUCCESS && controller != NULL
                           : status == BTS_NAVIGATION_INVALID_ARGUMENT && controller == NULL;
    bts_movement_controller_destroy(controller);
    if (!matched)
        fputs("motion policy acceptance did not match the expected ABI contract\n", stderr);
    return matched;
}

int main(void) {
    const BtsMovementControllerSettings defaults = BTS_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    int ok = accepts(&defaults, 1);
    BtsMovementControllerSettings settings = defaults;
    settings.maximum_prediction_steps = 0;
    bts_test_accumulate(&ok, accepts(&settings, 1));
    settings = defaults;
    settings.struct_size =
        (uint32_t)offsetof(BtsMovementControllerSettings, maximum_prediction_steps);
    BtsMovementControllerSettings* previous =
        bts_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (!previous)
        return EXIT_FAILURE;
    bts_test_accumulate(&ok, accepts(previous, 1));
    free(previous);
    settings.struct_size++;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    for (uint32_t mode = BTS_SMOOTHING_LINEAR;
         mode <= BTS_SMOOTHING_GRADIENT_DESCENT_NATURAL_SPLINE;
         ++mode) {
        settings.motion_plan.smoothing.mode = mode;
        bts_test_accumulate(&ok, accepts(&settings, 1));
    }
    settings = defaults;
    settings.motion_plan.maximum_corridor_triangles = 0;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.maximum_steering_refinements = 0;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.maximum_surface_deviation = NAN;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings.motion_plan.maximum_surface_deviation = -1.0F;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.fitting.maximum_samples = 1;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.fitting.struct_version = UINT32_MAX;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.struct_version = UINT32_MAX;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.struct_size = sizeof(BtsMotionPlanSettings) - 1;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.struct_size = sizeof(BtsMovementControllerSettings) - 1;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.struct_size = (uint32_t)offsetof(BtsMovementControllerSettings, arrival_tolerance);
    previous = bts_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (!previous)
        return EXIT_FAILURE;
    bts_test_accumulate(&ok, accepts(previous, 1));
    free(previous);
    for (++settings.struct_size; settings.struct_size < sizeof(settings); ++settings.struct_size)
        bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.arrival_tolerance = 2;
    bts_test_accumulate(&ok, accepts(&settings, 1));
    settings.arrival_tolerance = -1;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings.arrival_tolerance = NAN;
    bts_test_accumulate(&ok, accepts(&settings, 0));

    // A genuinely shorter allocation catches accidental reads of the omitted tail under Memcheck.
    const size_t prefix_size = offsetof(BtsMovementControllerSettings, motion_plan);
    settings = defaults;
    settings.struct_size = (uint32_t)prefix_size;
    BtsMovementControllerSettings* legacy =
        bts_test_copy_prefix(&settings, sizeof(settings), prefix_size);
    if (!legacy)
        return EXIT_FAILURE;
    bts_test_accumulate(&ok, accepts(legacy, 1));
    free(legacy);

    settings = defaults;
    settings.motion_plan.maximum_surface_deviation = 0.0F;
    settings.motion_plan.maximum_corridor_triangles = 1;
    settings.motion_plan.maximum_steering_refinements = 1;
    bts_test_accumulate(&ok, accepts(&settings, 1));
    settings = defaults;
    settings.motion_plan.smoothing.mode = BTS_SMOOTHING_COMFORT;
    settings.motion_plan.routing.clearance_weight = 3;
    bts_test_accumulate(&ok, accepts(&settings, 1));
    settings.motion_plan.smoothing.mode = UINT32_MAX;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.smoothing.iterations = 65;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.routing.slope_weight = -1;
    bts_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    const size_t old_motion = offsetof(BtsMotionPlanSettings, smoothing);
    const size_t old_controller = offsetof(BtsMovementControllerSettings, motion_plan) + old_motion;
    settings.struct_size = (uint32_t)old_controller;
    settings.motion_plan.struct_size = (uint32_t)old_motion;
    legacy = bts_test_copy_prefix(&settings, sizeof(settings), old_controller);
    if (!legacy)
        return EXIT_FAILURE;
    bts_test_accumulate(&ok, accepts(legacy, 1));
    free(legacy);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
