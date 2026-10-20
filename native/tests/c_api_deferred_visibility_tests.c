#include <rgn/native_api.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Oracle {
    unsigned calls;
} Oracle;
static RgnNavigationStatus RGN_NATIVE_CALL contains(void* data,
                                                    const RgnVec3* point,
                                                    uint32_t* yes) {
    (void)data;
    (void)point;
    *yes = 1;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL stamp(void* data, RgnTrajectoryConstraintStamp* value) {
    (void)data;
    value->domain = RGN_NAVIGATION_DOMAIN_GROUND;
    value->source = 1;
    value->revision = 1;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL
sweep(void* data, const RgnVec3* from, const RgnVec3* to, float radius, uint32_t* permitted) {
    (void)from;
    (void)to;
    (void)radius;
    ++((Oracle*)data)->calls;
    *permitted = 1;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnVec3 point(float x, float y, float scale, unsigned turn) {
    unsigned i;
    RgnVec3 p;
    for (i = 0; i < turn; ++i) {
        float old = x;
        x = -y;
        y = old;
    }
    p.x = 32 + x * scale;
    p.y = -16 + y * scale;
    p.z = 4;
    return p;
}
static int variant(float scale, unsigned turn, unsigned reversed, unsigned algorithm) {
    RgnStationaryGroundBody mover = RGN_STATIONARY_GROUND_BODY_INIT, obstacles[8];
    RgnStationaryGroundQuery query = RGN_STATIONARY_GROUND_QUERY_INIT;
    RgnStationaryGroundWork work = RGN_STATIONARY_GROUND_WORK_INIT;
    RgnStationaryGroundInfo info = RGN_STATIONARY_GROUND_INFO_INIT;
    RgnIncrementalSettings routing = RGN_INCREMENTAL_SETTINGS_INIT;
    RgnTrajectoryConstraint terrain = RGN_TRAJECTORY_CONSTRAINT_INIT;
    RgnRetainedBudget* budget = NULL;
    RgnVec3 output[64];
    Oracle oracle = {0};
    unsigned i;
    int result = 0;
    if (rgn_navigation_retained_budget_create(1048576, &budget) != RGN_NAVIGATION_SUCCESS)
        return 1;
    mover.position = point(reversed ? 5.F : -5.F, 0, scale, turn);
    mover.radius = .25F * scale;
    for (i = 0; i < 8; ++i) {
        unsigned slot = reversed ? 7 - i : i;
        obstacles[slot] = RGN_STATIONARY_GROUND_BODY_INIT;
        obstacles[slot].position = point(i ? 12 + (float)i * 4 : 0, i ? 20.F : 0, scale, turn);
        obstacles[slot].radius = .5F * scale;
    }
    query.mover = &mover;
    query.target = point(reversed ? -5.F : 5.F, 0, scale, turn);
    query.clearance_radius = .25F * scale;
    query.seed_deviation = .1F * scale;
    query.maximum_bodies = 9;
    query.maximum_pair_checks = 64;
    query.visibility_policy = RGN_STATIONARY_VISIBILITY_DEFERRED;
    routing.maximum_nodes = 64;
    routing.maximum_portals = 4096;
    routing.maximum_expansions = 4096;
    routing.algorithm = algorithm;
    routing.memory_budget = budget;
    terrain.user_data = &oracle;
    terrain.stamp = stamp;
    terrain.contains = contains;
    terrain.permits_segment = sweep;
    if (rgn_navigation_stationary_ground_propose(&query,
                                                 obstacles,
                                                 8,
                                                 sizeof obstacles[0],
                                                 &terrain,
                                                 &routing,
                                                 NULL,
                                                 &work,
                                                 output,
                                                 64,
                                                 &info)
            != RGN_NAVIGATION_SUCCESS
        || info.status != RGN_PATH_SUCCESS || info.written < 2 || work.pair_checks > 64)
        result = 2;
    if (!result)
        printf("C deferred scale=%g turn=%u reversed=%u algorithm=%u pairs=%llu expanded=%llu\n",
               (double)scale,
               turn,
               reversed,
               algorithm,
               (unsigned long long)work.pair_checks,
               (unsigned long long)info.expanded_nodes);
    /* Absent/partial fields end inside the optional tail. Invalid partial bytes
       cannot override the default; the exact complete field needs no ABI padding. */
    for (size_t tail = 0; tail <= sizeof query.visibility_policy && !result; ++tail) {
        size_t prefix = offsetof(RgnStationaryGroundQuery, visibility_policy);
        unsigned char* legacy = (unsigned char*)malloc(prefix + tail);
        if (!legacy)
            result = 3;
        else {
            memcpy(legacy, &query, prefix);
            memset(legacy + prefix, 0xff, tail);
            if (tail == sizeof query.visibility_policy)
                memcpy(legacy + prefix, &query.visibility_policy, tail);
            const uint32_t legacy_size = (uint32_t)(prefix + tail);
            memcpy(legacy, &legacy_size, sizeof legacy_size);
            work = RGN_STATIONARY_GROUND_WORK_INIT;
            if (rgn_navigation_stationary_ground_propose((const RgnStationaryGroundQuery*)legacy,
                                                         obstacles,
                                                         8,
                                                         sizeof obstacles[0],
                                                         &terrain,
                                                         &routing,
                                                         NULL,
                                                         &work,
                                                         output,
                                                         64,
                                                         &info)
                    != RGN_NAVIGATION_SUCCESS
                || info.status
                       != (tail == sizeof query.visibility_policy ? RGN_PATH_SUCCESS
                                                                  : RGN_PATH_BUDGET_EXCEEDED)
                || work.pair_checks > 64
                || (tail < sizeof query.visibility_policy && work.pair_checks != 64))
                result = 4;
            free(legacy);
        }
    }
    work = RGN_STATIONARY_GROUND_WORK_INIT;
    oracle.calls = 0;
    routing.algorithm = RGN_INCREMENTAL_BATCH_BELLMAN_FORD;
    if (rgn_navigation_stationary_ground_propose(&query,
                                                 obstacles,
                                                 8,
                                                 sizeof obstacles[0],
                                                 &terrain,
                                                 &routing,
                                                 NULL,
                                                 &work,
                                                 output,
                                                 64,
                                                 &info)
            != RGN_NAVIGATION_NOT_SUPPORTED
        || oracle.calls)
        result = 5;
    rgn_navigation_retained_budget_destroy(budget);
    return result;
}
int main(void) {
    const float scales[] = {.5F, 1, 4};
    unsigned s, turn, reversed, algorithm;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            for (reversed = 0; reversed < 2; ++reversed)
                for (algorithm = 0; algorithm < 2; ++algorithm) {
                    int result = variant(scales[s], turn, reversed, algorithm);
                    if (result) {
                        fprintf(stderr, "C deferred failure=%d\n", result);
                        return 1;
                    }
                }
    puts("C deferred: 48 configurations, old-prefix default and unsupported batch passed");
    return 0;
}
