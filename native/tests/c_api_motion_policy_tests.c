#include <beyond_the_stars/native_api.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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
    settings.motion_plan.maximum_corridor_triangles = 0;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.motion_plan.maximum_steering_refinements = 0;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.motion_plan.maximum_surface_deviation = NAN;
    ok &= accepts(&settings, 0);
    settings.motion_plan.maximum_surface_deviation = -1.0F;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.motion_plan.fitting.maximum_samples = 1;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.motion_plan.fitting.struct_version = UINT32_MAX;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.motion_plan.struct_version = UINT32_MAX;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.motion_plan.struct_size = sizeof(BtsMotionPlanSettings) - 1;
    ok &= accepts(&settings, 0);
    settings = defaults;
    settings.struct_size = sizeof(BtsMovementControllerSettings) - 1;
    ok &= accepts(&settings, 0);

    // A genuinely shorter allocation catches accidental reads of the omitted tail under Memcheck.
    const size_t prefix_size = offsetof(BtsMovementControllerSettings, motion_plan);
    BtsMovementControllerSettings* legacy = malloc(prefix_size);
    if (!legacy)
        return EXIT_FAILURE;
    legacy->struct_size = (uint32_t)prefix_size;
    legacy->struct_version = defaults.struct_version;
    legacy->waypoint_tolerance = defaults.waypoint_tolerance;
    legacy->look_ahead_distance = defaults.look_ahead_distance;
    legacy->slowdown_distance = defaults.slowdown_distance;
    legacy->minimum_progress_distance = defaults.minimum_progress_distance;
    legacy->stall_timeout_seconds = defaults.stall_timeout_seconds;
    legacy->maximum_progress_sample_seconds = defaults.maximum_progress_sample_seconds;
    ok &= accepts(legacy, 1);
    free(legacy);

    settings = defaults;
    settings.motion_plan.maximum_surface_deviation = 0.0F;
    settings.motion_plan.maximum_corridor_triangles = 1;
    settings.motion_plan.maximum_steering_refinements = 1;
    ok &= accepts(&settings, 1);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
