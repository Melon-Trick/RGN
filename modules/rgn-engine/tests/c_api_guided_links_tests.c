#include <rgn/native_api.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"

struct CollisionState {
    int mode;
    int stamps;
    int sweeps;
};

static RgnNavigationStatus RGN_NATIVE_CALL collision_stamp(void* context,
                                                           RgnTrajectoryConstraintStamp* output) {
    struct CollisionState* state = context;
    ++state->stamps;
    if (state->mode == 1)
        return RGN_NAVIGATION_INTERNAL_ERROR;
    output->domain = 7;
    output->source = 9;
    output->revision = state->mode == 6 ? (uint64_t)state->stamps : 1;
    return RGN_NAVIGATION_SUCCESS;
}

static RgnNavigationStatus RGN_NATIVE_CALL collision_contains(void* context,
                                                              const RgnVec3* point,
                                                              uint32_t* allowed) {
    const struct CollisionState* state = context;
    if (state->mode == 2)
        return RGN_NAVIGATION_INTERNAL_ERROR;
    *allowed = isfinite(point->x) && isfinite(point->y) && isfinite(point->z);
    return RGN_NAVIGATION_SUCCESS;
}

static RgnNavigationStatus RGN_NATIVE_CALL collision_sweep(
    void* context, const RgnVec3* from, const RgnVec3* to, float radius, uint32_t* allowed) {
    struct CollisionState* state = context;
    ++state->sweeps;
    if (state->mode == 3)
        return RGN_NAVIGATION_INTERNAL_ERROR;
    *allowed = state->mode == 5 ? 2U
                                : (uint32_t)(state->mode != 4 && radius == 0.2F && from->y == 1.0F
                                             && to->y == 1.0F);
    return RGN_NAVIGATION_SUCCESS;
}

int main(void) {
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    RgnNavigationEngineCreateInfo settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine = NULL;
    RgnNavigationVolume* left = NULL;
    RgnNavigationVolume* right = NULL;
    RgnNavigationEngineRegionInfo from = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnNavigationEngineRegionInfo to = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    int ok =
        rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS
        && api.engine_connect_guided_regions != NULL
        && rgn_navigation_engine_create(&settings, &engine) == RGN_NAVIGATION_SUCCESS
        && rgn_navigation_volume_create_empty((RgnAabb){{0, 0, 0}, {2, 2, 2}}, 0.5F, 1000, &left)
               == RGN_NAVIGATION_SUCCESS
        && rgn_navigation_volume_create_empty((RgnAabb){{4, 0, 0}, {6, 2, 2}}, 0.5F, 1000, &right)
               == RGN_NAVIGATION_SUCCESS
        && rgn_navigation_engine_add_volume(engine, left, &from) == RGN_NAVIGATION_SUCCESS
        && rgn_navigation_engine_add_volume(engine, right, &to) == RGN_NAVIGATION_SUCCESS;
    if (ok) {
        RgnVec3 points[] = {{1, 1, 1}, {3, 1, 1}, {5, 1, 1}};
        RgnNavigationConnection link = RGN_NAVIGATION_CONNECTION_INIT;
        link.from_region = from.handle;
        link.to_region = to.handle;
        link.entry = points[0];
        link.exit = points[2];
        link.motion = RGN_NAVIGATION_TRANSITION_GUIDED;
        link.maximum_speed = 5;
        link.action = 123;
        link.bidirectional = 1;
        link.guide_points = points;
        link.guide_point_count = 3;
        struct CollisionState state = {0};
        RgnTrajectoryConstraint collision = RGN_TRAJECTORY_CONSTRAINT_INIT;
        collision.user_data = &state;
        collision.stamp = collision_stamp;
        collision.contains = collision_contains;
        collision.permits_segment = collision_sweep;
        uint64_t id = 0;
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                    == RGN_NAVIGATION_SUCCESS
                                && id != 0 && state.sweeps == 4);
        const uint64_t first = id;
        for (int mode = 1; mode <= 6; ++mode) {
            state.mode = mode;
            state.stamps = 0;
            id = 99;
            const RgnNavigationStatus status =
                api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id);
            rgn_test_accumulate(&ok,
                                status
                                        == ((mode <= 3 || mode == 5)
                                                ? RGN_NAVIGATION_INTERNAL_ERROR
                                                : RGN_NAVIGATION_INVALID_ARGUMENT)
                                    && id == 0);
        }
        state.mode = 0;
        collision.struct_size = sizeof(RgnStructureHeader);
        id = 99;
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                    == RGN_NAVIGATION_INVALID_ARGUMENT
                                && id == 0);
        collision.struct_size = sizeof(collision);
        collision.contains = NULL;
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
        collision.contains = collision_contains;
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, NAN, &id)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, NULL)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
        link.exit.x = 4.5F;
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
        link.exit = points[2];
        rgn_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                    == RGN_NAVIGATION_SUCCESS
                                && id == first + 1);
        RgnNavigationEngine* limited = NULL;
        settings.maximum_retained_bytes = 8192;
        rgn_test_accumulate(
            &ok, rgn_navigation_engine_create(&settings, &limited) == RGN_NAVIGATION_SUCCESS);
        if (limited) {
            RgnNavigationEngineRegionInfo limited_from = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
            RgnNavigationEngineRegionInfo limited_to = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
            rgn_test_accumulate(&ok,
                                rgn_navigation_engine_add_volume(limited, left, &limited_from)
                                        == RGN_NAVIGATION_SUCCESS
                                    && rgn_navigation_engine_add_volume(limited, right, &limited_to)
                                           == RGN_NAVIGATION_SUCCESS);
            link.from_region = limited_from.handle;
            link.to_region = limited_to.handle;
            RgnVec3 oversized_rail[1024];
            for (size_t point = 0; point < 1024; ++point)
                oversized_rail[point] = (RgnVec3){1.0F + 4.0F * (float)point / 1023.0F, 1, 1};
            link.guide_points = oversized_rail;
            link.guide_point_count = 1024;
            id = 99;
            rgn_test_accumulate(&ok,
                                api.engine_connect_regions(limited, &link, &id)
                                        == RGN_NAVIGATION_OUT_OF_MEMORY
                                    && id == 0);
            rgn_navigation_engine_destroy(limited);
        }
        limited = NULL;
        settings.maximum_retained_bytes = 0;
        const RgnNavigationStatus empty_status = rgn_navigation_engine_create(&settings, &limited);
        rgn_test_accumulate(&ok,
                            (empty_status == RGN_NAVIGATION_OUT_OF_MEMORY && limited == NULL)
                                || (empty_status == RGN_NAVIGATION_SUCCESS && limited != NULL));
        if (limited) {
            RgnNavigationEngineRegionInfo denied = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
            rgn_test_accumulate(&ok,
                                rgn_navigation_engine_add_volume(limited, left, &denied)
                                    == RGN_NAVIGATION_BUDGET_EXCEEDED);
            rgn_navigation_engine_destroy(limited);
        }
    }
    rgn_navigation_engine_destroy(engine);
    rgn_navigation_volume_destroy(left);
    rgn_navigation_volume_destroy(right);
    if (!ok)
        fputs("guided-link host callback ABI contract failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
