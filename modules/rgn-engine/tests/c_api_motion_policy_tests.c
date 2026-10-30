#include <rgn/native_api.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_buffer.h"
#include "c_api_test_check.h"

static int accepts(const RgnMovementControllerSettings* settings, int expected) {
    RgnNavigationAgentProfile agent = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementController* controller = NULL;
    RgnNavigationStatus status = rgn_movement_controller_create(&agent, settings, &controller);
    int matched = expected ? status == RGN_NAVIGATION_SUCCESS && controller != NULL
                           : status == RGN_NAVIGATION_INVALID_ARGUMENT && controller == NULL;
    rgn_movement_controller_destroy(controller);
    if (!matched)
        fputs("motion policy acceptance did not match the expected ABI contract\n", stderr);
    return matched;
}

int main(void) {
    const RgnMovementControllerSettings defaults = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    int ok = accepts(&defaults, 1);
    RgnMovementControllerSettings settings = defaults;
    settings.maximum_prediction_steps = 0;
    rgn_test_accumulate(&ok, accepts(&settings, 1));
    settings = defaults;
    settings.struct_size =
        (uint32_t)offsetof(RgnMovementControllerSettings, maximum_prediction_steps);
    RgnMovementControllerSettings* previous =
        rgn_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (!previous)
        return EXIT_FAILURE;
    rgn_test_accumulate(&ok, accepts(previous, 1));
    free(previous);
    settings.struct_size++;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    for (uint32_t mode = RGN_SMOOTHING_LINEAR;
         mode <= RGN_SMOOTHING_GRADIENT_DESCENT_NATURAL_SPLINE;
         ++mode) {
        settings.motion_plan.smoothing.mode = mode;
        rgn_test_accumulate(&ok, accepts(&settings, 1));
    }
    settings = defaults;
    settings.motion_plan.maximum_corridor_triangles = 0;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.maximum_steering_refinements = 0;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.maximum_surface_deviation = NAN;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings.motion_plan.maximum_surface_deviation = -1.0F;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.fitting.maximum_samples = 1;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.fitting.struct_version = UINT32_MAX;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.struct_version = UINT32_MAX;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.struct_size = sizeof(RgnMotionPlanSettings) - 1;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.struct_size = sizeof(RgnMovementControllerSettings) - 1;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.struct_size = (uint32_t)offsetof(RgnMovementControllerSettings, arrival_tolerance);
    previous = rgn_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (!previous)
        return EXIT_FAILURE;
    rgn_test_accumulate(&ok, accepts(previous, 1));
    free(previous);
    const uint32_t prediction_offset =
        (uint32_t)offsetof(RgnMovementControllerSettings, prediction_mode);
    for (++settings.struct_size; settings.struct_size < prediction_offset; ++settings.struct_size)
        rgn_test_accumulate(&ok, accepts(&settings, 0));
    // Old ABI 1.131 has a complete arrival tail and unspecified padding. Allocate
    // exactly its extent, poison that padding and prove it is never a new mode.
    settings.struct_size = prediction_offset;
    settings.reserved_prediction_alignment = UINT32_MAX;
    previous = rgn_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (!previous)
        return EXIT_FAILURE;
    rgn_test_accumulate(&ok, accepts(previous, 1));
    free(previous);
    for (++settings.struct_size; settings.struct_size < sizeof(settings); ++settings.struct_size)
        rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    rgn_test_accumulate(&ok, settings.prediction_mode == RGN_MOVEMENT_PREDICTION_TRACKING);
    settings.prediction_mode = RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX;
    rgn_test_accumulate(&ok, accepts(&settings, 1));
    settings.prediction_mode = -1;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings.prediction_mode = INT32_MAX;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.arrival_tolerance = 2;
    rgn_test_accumulate(&ok, accepts(&settings, 1));
    settings.arrival_tolerance = -1;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings.arrival_tolerance = NAN;
    rgn_test_accumulate(&ok, accepts(&settings, 0));

    // A genuinely shorter allocation catches accidental reads of the omitted tail under Memcheck.
    const size_t prefix_size = offsetof(RgnMovementControllerSettings, motion_plan);
    settings = defaults;
    settings.struct_size = (uint32_t)prefix_size;
    RgnMovementControllerSettings* legacy =
        rgn_test_copy_prefix(&settings, sizeof(settings), prefix_size);
    if (!legacy)
        return EXIT_FAILURE;
    rgn_test_accumulate(&ok, accepts(legacy, 1));
    free(legacy);

    settings = defaults;
    settings.motion_plan.maximum_surface_deviation = 0.0F;
    settings.motion_plan.maximum_corridor_triangles = 1;
    settings.motion_plan.maximum_steering_refinements = 1;
    rgn_test_accumulate(&ok, accepts(&settings, 1));
    settings = defaults;
    settings.motion_plan.smoothing.mode = RGN_SMOOTHING_COMFORT;
    settings.motion_plan.routing.clearance_weight = 3;
    rgn_test_accumulate(&ok, accepts(&settings, 1));
    settings.motion_plan.smoothing.mode = UINT32_MAX;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.smoothing.iterations = 65;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    settings.motion_plan.routing.slope_weight = -1;
    rgn_test_accumulate(&ok, accepts(&settings, 0));
    settings = defaults;
    const size_t old_motion = offsetof(RgnMotionPlanSettings, smoothing);
    const size_t old_controller = offsetof(RgnMovementControllerSettings, motion_plan) + old_motion;
    settings.struct_size = (uint32_t)old_controller;
    settings.motion_plan.struct_size = (uint32_t)old_motion;
    legacy = rgn_test_copy_prefix(&settings, sizeof(settings), old_controller);
    if (!legacy)
        return EXIT_FAILURE;
    rgn_test_accumulate(&ok, accepts(legacy, 1));
    free(legacy);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
