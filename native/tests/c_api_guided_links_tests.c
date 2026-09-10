#include <beyond_the_stars/native_api.h>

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

static BtsNavigationStatus BTS_NATIVE_CALL collision_stamp(void* context,
                                                           BtsTrajectoryConstraintStamp* output) {
    struct CollisionState* state = context;
    ++state->stamps;
    if (state->mode == 1)
        return BTS_NAVIGATION_INTERNAL_ERROR;
    output->domain = 7;
    output->source = 9;
    output->revision = state->mode == 6 ? (uint64_t)state->stamps : 1;
    return BTS_NAVIGATION_SUCCESS;
}

static BtsNavigationStatus BTS_NATIVE_CALL collision_contains(void* context,
                                                              const BtsVec3* point,
                                                              uint32_t* allowed) {
    const struct CollisionState* state = context;
    if (state->mode == 2)
        return BTS_NAVIGATION_INTERNAL_ERROR;
    *allowed = isfinite(point->x) && isfinite(point->y) && isfinite(point->z);
    return BTS_NAVIGATION_SUCCESS;
}

static BtsNavigationStatus BTS_NATIVE_CALL collision_sweep(
    void* context, const BtsVec3* from, const BtsVec3* to, float radius, uint32_t* allowed) {
    struct CollisionState* state = context;
    ++state->sweeps;
    if (state->mode == 3)
        return BTS_NAVIGATION_INTERNAL_ERROR;
    *allowed = state->mode == 5 ? 2U
                                : (uint32_t)(state->mode != 4 && radius == 0.2F && from->y == 1.0F
                                             && to->y == 1.0F);
    return BTS_NAVIGATION_SUCCESS;
}

int main(void) {
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    BtsNavigationEngineCreateInfo settings = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine = NULL;
    BtsNavigationVolume* left = NULL;
    BtsNavigationVolume* right = NULL;
    BtsNavigationEngineRegionInfo from = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
    BtsNavigationEngineRegionInfo to = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
    int ok =
        bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) == BTS_NAVIGATION_SUCCESS
        && api.engine_connect_guided_regions != NULL
        && bts_navigation_engine_create(&settings, &engine) == BTS_NAVIGATION_SUCCESS
        && bts_navigation_volume_create_empty((BtsAabb){{0, 0, 0}, {2, 2, 2}}, 0.5F, 1000, &left)
               == BTS_NAVIGATION_SUCCESS
        && bts_navigation_volume_create_empty((BtsAabb){{4, 0, 0}, {6, 2, 2}}, 0.5F, 1000, &right)
               == BTS_NAVIGATION_SUCCESS
        && bts_navigation_engine_add_volume(engine, left, &from) == BTS_NAVIGATION_SUCCESS
        && bts_navigation_engine_add_volume(engine, right, &to) == BTS_NAVIGATION_SUCCESS;
    if (ok) {
        BtsVec3 points[] = {{1, 1, 1}, {3, 1, 1}, {5, 1, 1}};
        BtsNavigationConnection link = BTS_NAVIGATION_CONNECTION_INIT;
        link.from_region = from.handle;
        link.to_region = to.handle;
        link.entry = points[0];
        link.exit = points[2];
        link.motion = BTS_NAVIGATION_TRANSITION_GUIDED;
        link.maximum_speed = 5;
        link.action = 123;
        link.bidirectional = 1;
        link.guide_points = points;
        link.guide_point_count = 3;
        struct CollisionState state = {0};
        BtsTrajectoryConstraint collision = BTS_TRAJECTORY_CONSTRAINT_INIT;
        collision.user_data = &state;
        collision.stamp = collision_stamp;
        collision.contains = collision_contains;
        collision.permits_segment = collision_sweep;
        uint64_t id = 0;
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                    == BTS_NAVIGATION_SUCCESS
                                && id != 0 && state.sweeps == 4);
        const uint64_t first = id;
        for (int mode = 1; mode <= 6; ++mode) {
            state.mode = mode;
            state.stamps = 0;
            id = 99;
            const BtsNavigationStatus status =
                api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id);
            bts_test_accumulate(&ok,
                                status
                                        == ((mode <= 3 || mode == 5)
                                                ? BTS_NAVIGATION_INTERNAL_ERROR
                                                : BTS_NAVIGATION_INVALID_ARGUMENT)
                                    && id == 0);
        }
        state.mode = 0;
        collision.struct_size = sizeof(BtsStructureHeader);
        id = 99;
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                    == BTS_NAVIGATION_INVALID_ARGUMENT
                                && id == 0);
        collision.struct_size = sizeof(collision);
        collision.contains = NULL;
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                == BTS_NAVIGATION_INVALID_ARGUMENT);
        collision.contains = collision_contains;
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, NAN, &id)
                                == BTS_NAVIGATION_INVALID_ARGUMENT);
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, NULL)
                                == BTS_NAVIGATION_INVALID_ARGUMENT);
        link.exit.x = 4.5F;
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                == BTS_NAVIGATION_INVALID_ARGUMENT);
        link.exit = points[2];
        bts_test_accumulate(&ok,
                            api.engine_connect_guided_regions(engine, &link, &collision, 0.2F, &id)
                                    == BTS_NAVIGATION_SUCCESS
                                && id == first + 1);
        BtsNavigationEngine* limited = NULL;
        settings.maximum_retained_bytes = 8192;
        bts_test_accumulate(
            &ok, bts_navigation_engine_create(&settings, &limited) == BTS_NAVIGATION_SUCCESS);
        if (limited) {
            BtsNavigationEngineRegionInfo limited_from = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
            BtsNavigationEngineRegionInfo limited_to = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
            bts_test_accumulate(&ok,
                                bts_navigation_engine_add_volume(limited, left, &limited_from)
                                        == BTS_NAVIGATION_SUCCESS
                                    && bts_navigation_engine_add_volume(limited, right, &limited_to)
                                           == BTS_NAVIGATION_SUCCESS);
            link.from_region = limited_from.handle;
            link.to_region = limited_to.handle;
            BtsVec3 oversized_rail[1024];
            for (size_t point = 0; point < 1024; ++point)
                oversized_rail[point] = (BtsVec3){1.0F + 4.0F * (float)point / 1023.0F, 1, 1};
            link.guide_points = oversized_rail;
            link.guide_point_count = 1024;
            id = 99;
            bts_test_accumulate(&ok,
                                api.engine_connect_regions(limited, &link, &id)
                                        == BTS_NAVIGATION_OUT_OF_MEMORY
                                    && id == 0);
            bts_navigation_engine_destroy(limited);
        }
        limited = NULL;
        settings.maximum_retained_bytes = 0;
        const BtsNavigationStatus empty_status = bts_navigation_engine_create(&settings, &limited);
        bts_test_accumulate(&ok,
                            (empty_status == BTS_NAVIGATION_OUT_OF_MEMORY && limited == NULL)
                                || (empty_status == BTS_NAVIGATION_SUCCESS && limited != NULL));
        if (limited) {
            BtsNavigationEngineRegionInfo denied = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
            bts_test_accumulate(&ok,
                                bts_navigation_engine_add_volume(limited, left, &denied)
                                    == BTS_NAVIGATION_BUDGET_EXCEEDED);
            bts_navigation_engine_destroy(limited);
        }
    }
    bts_navigation_engine_destroy(engine);
    bts_navigation_volume_destroy(left);
    bts_navigation_volume_destroy(right);
    if (!ok)
        fputs("guided-link host callback ABI contract failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
