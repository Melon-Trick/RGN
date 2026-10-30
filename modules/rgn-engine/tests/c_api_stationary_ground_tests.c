#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct Oracle {
    uint64_t revision, calls;
    unsigned deny, change, error;
} Oracle;
typedef struct PaddedBody {
    RgnStationaryGroundBody body;
    uint64_t host_data;
} PaddedBody;
static RgnNavigationStatus RGN_NATIVE_CALL stamp(void* data, RgnTrajectoryConstraintStamp* value) {
    Oracle* oracle = (Oracle*)data;
    value->domain = RGN_NAVIGATION_DOMAIN_GROUND;
    value->source = 7;
    value->revision = oracle->revision;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL contains(void* data, const RgnVec3* p, uint32_t* yes) {
    (void)data;
    *yes = isfinite(p->x) && isfinite(p->y) && isfinite(p->z);
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL
sweep(void* data, const RgnVec3* a, const RgnVec3* b, float radius, uint32_t* yes) {
    Oracle* oracle = (Oracle*)data;
    ++oracle->calls;
    if (oracle->change)
        ++oracle->revision;
    if (oracle->error)
        return RGN_NAVIGATION_INVALID_ARGUMENT;
    *yes = !oracle->deny && isfinite(a->x) && isfinite(b->x) && radius >= 0;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnVec3 place(float x, float y, float scale, unsigned turn) {
    unsigned i = 0;
    RgnVec3 result;
    for (i = 0; i < turn; ++i) {
        float old = x;
        x = -y;
        y = old;
    }
    result.x = 32 + scale * x;
    result.y = -16 + scale * y;
    result.z = 4;
    return result;
}
static RgnVec3 neck_pose(float x, float y, float z, float scale, unsigned turn) {
    unsigned i = 0;
    RgnVec3 result;
    for (i = 0; i < turn; ++i) {
        float old = x;
        x = -y;
        y = old;
    }
    result.x = x * scale;
    result.y = y * scale;
    result.z = z * scale;
    return result;
}
static RgnVec3 center(RgnVec3 anchor, RgnVec3 offset) {
    RgnVec3 result = {anchor.x + offset.x, anchor.y + offset.y, anchor.z + offset.z};
    return result;
}
static int same(RgnVec3 a, RgnVec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
/* Independent continuous segment/sphere check; no native collision helper reused. */
static int safe(RgnVec3 a, RgnVec3 b, RgnVec3 p, float radius) {
    long double dx = (long double)b.x - a.x, dy = (long double)b.y - a.y;
    long double dz = (long double)b.z - a.z;
    long double qx = (long double)p.x - a.x, qy = (long double)p.y - a.y;
    long double qz = (long double)p.z - a.z;
    long double length = dx * dx + dy * dy + dz * dz;
    long double t = length > 0 ? (qx * dx + qy * dy + qz * dz) / length : 0;
    if (t < 0)
        t = 0;
    if (t > 1)
        t = 1;
    qx -= t * dx;
    qy -= t * dy;
    qz -= t * dz;
    return qx * qx + qy * qy + qz * qz >= (long double)radius * radius;
}
static int run(float scale, unsigned turn, unsigned reverse, unsigned algorithm, unsigned mode) {
    RgnStationaryGroundQuery query = RGN_STATIONARY_GROUND_QUERY_INIT;
    RgnStationaryGroundBody mover = RGN_STATIONARY_GROUND_BODY_INIT;
    RgnStationaryGroundWork work = RGN_STATIONARY_GROUND_WORK_INIT;
    RgnStationaryGroundInfo info = RGN_STATIONARY_GROUND_INFO_INIT;
    RgnIncrementalSettings routing = RGN_INCREMENTAL_SETTINGS_INIT;
    RgnTrajectoryConstraint terrain = RGN_TRAJECTORY_CONSTRAINT_INIT;
    RgnExecutionControl control = RGN_EXECUTION_CONTROL_INIT;
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    RgnRetainedBudget* budget = NULL;
    RgnRetainedBudget* other = NULL;
    RgnCancellationToken* cancellation = NULL;
    PaddedBody bodies[2];
    RgnVec3 output[10], sentinel[10];
    Oracle oracle = {1, 0, 0, 0, 0};
    uint32_t expected = RGN_PATH_SUCCESS;
    RgnNavigationStatus transport = RGN_NAVIGATION_SUCCESS;
    unsigned i = 0, j = 0;
    int result = 0;
    // Exact local array extent; poison is byte data and is never interpreted as a float on refusal.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memset(output, 0x5A, sizeof output);
    // Equal local arrays; copy the exact poisoned representation for bytewise publication checks.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memcpy(sentinel, output, sizeof output);
    for (i = 0; i < 2; ++i) {
        bodies[i].body = RGN_STATIONARY_GROUND_BODY_INIT;
        bodies[i].body.position = place(0, i ? 4 : 0, scale, turn);
        bodies[i].body.radius = scale;
        bodies[i].body.center_offset.x = (i ? -.125F : .25F) * scale;
        bodies[i].body.center_offset.y = (i ? .125F : 0) * scale;
        bodies[i].body.center_offset.z = (i ? .25F : .5F) * scale;
        bodies[i].host_data = UINT64_MAX;
    }
    if (reverse) {
        PaddedBody temporary = bodies[0];
        bodies[0] = bodies[1];
        bodies[1] = temporary;
    }
    mover.position = place(-4, 0, scale, turn);
    mover.radius = .25F * scale;
    mover.center_offset.x = .125F * scale;
    mover.center_offset.y = -.0625F * scale;
    mover.center_offset.z = .5F * scale;
    query.mover = &mover;
    query.target = place(4, 0, scale, turn);
    query.clearance_radius = .125F * scale;
    query.seed_deviation = .05F * scale;
    query.maximum_bodies = 3;
    query.maximum_pair_checks = 100000;
    routing.maximum_nodes = 64;
    routing.maximum_portals = 256;
    routing.maximum_expansions = 4096;
    routing.algorithm = algorithm;
    terrain.user_data = &oracle;
    terrain.stamp = stamp;
    terrain.contains = contains;
    terrain.permits_segment = sweep;
    if (mode == 18 || mode == 19) {
        const float radius = .300000012F * scale;
        mover.position = neck_pose(45.5906296F, -10.2597475F, .200000048F, scale, turn);
        mover.radius = radius;
        mover.center_offset = (RgnVec3){0, 0, radius};
        query.target = neck_pose(45.F, -7.5999999F, .200000048F, scale, turn);
        query.clearance_radius = 0;
        query.seed_deviation = .0250000004F * scale;
        routing.maximum_portals = 4096;
        bodies[0].body.position = neck_pose(46.1907463F, -10.2422333F, .199999988F, scale, turn);
        bodies[1].body.position = neck_pose(44.9903297F, -10.2476282F, .200000048F, scale, turn);
        for (i = 0; i < 2; ++i) {
            bodies[i].body.radius = radius;
            bodies[i].body.center_offset = mover.center_offset;
        }
        if (reverse) {
            PaddedBody temporary = bodies[0];
            bodies[0] = bodies[1];
            bodies[1] = temporary;
        }
        if (mode == 19) {
            mover.position = neck_pose(-13.9607239F, 1.25306535F, .200000048F, scale, turn);
            query.target = neck_pose(-20.F, .600000024F, .200000048F, scale, turn);
            bodies[0].body.position =
                neck_pose(-13.7598906F, 1.81857085F, .200000048F, scale, turn);
            bodies[1].body.position =
                neck_pose(-13.7561512F, .617842734F, .200000048F, scale, turn);
            if (reverse) {
                PaddedBody temporary = bodies[0];
                bodies[0] = bodies[1];
                bodies[1] = temporary;
            }
        }
    }
    if (mode == 20) {
        mover.position = place(-4, -4, scale, turn);
        mover.radius = .1F * scale;
        mover.center_offset = (RgnVec3){0, 0, .25F * scale};
        query.target = place(4, 4, scale, turn);
        query.clearance_radius = 0;
        query.maximum_pair_checks = 1;
        bodies[0].body.position = place(2, -2, scale, turn);
        bodies[1].body.position = place(-2, 2, scale, turn);
        for (i = 0; i < 2; ++i) {
            bodies[i].body.radius = mover.radius;
            bodies[i].body.center_offset = mover.center_offset;
        }
        if (reverse) {
            RgnVec3 endpoint = mover.position;
            PaddedBody observation = bodies[0];
            mover.position = query.target;
            query.target = endpoint;
            bodies[0] = bodies[1];
            bodies[1] = observation;
        }
    }
    if (mode == 1) {
        bodies[0].body.velocity.x = .001F;
        expected = RGN_PATH_INVALID_REQUEST;
    }
    if (mode == 2) {
        query.maximum_pair_checks = 0;
        expected = RGN_PATH_BUDGET_EXCEEDED;
    }
    if (mode == 3) {
        oracle.change = 1;
        expected = RGN_PATH_STALE_VOLUME;
    }
    if (mode == 4) {
        oracle.deny = 1;
        expected = RGN_PATH_NO_PATH;
    }
    if (mode == 5)
        expected = RGN_PATH_BUDGET_EXCEEDED;
    if (mode == 6)
        expected = RGN_PATH_CANCELLED;
    if (mode == 7) {
        routing.compute_backend = RGN_COMPUTE_VULKAN;
    }
    if (mode == 8) {
        oracle.error = 1;
    }
    if (mode == 9)
        bodies[0].body.struct_size = 0;
    if (mode == 10)
        expected = RGN_PATH_BUDGET_EXCEEDED;
    if (mode == 12) {
        work.pair_checks = 1;
        query.maximum_pair_checks = 0;
        expected = RGN_PATH_INVALID_REQUEST;
    }
    if (mode == 13) {
        mover.acceleration.x = .001F;
        expected = RGN_PATH_INVALID_REQUEST;
    }
    if (mode == 14) {
        bodies[0].body.radius = NAN;
        expected = RGN_PATH_INVALID_REQUEST;
    }
    if (mode == 15)
        query.mover = NULL;
    if (mode == 16) {
        routing.fine_graph = 1;
        expected = RGN_PATH_INVALID_REQUEST;
    }
    if (rgn_navigation_retained_budget_create(mode == 17 ? 0 : (mode == 5 ? 1 : 1048576), &budget)
        != RGN_NAVIGATION_SUCCESS)
        return 1;
    routing.memory_budget = budget;
    control.memory_budget = budget;
    if (mode == 17) {
        if (rgn_navigation_retained_budget_create(0, &other) != RGN_NAVIGATION_SUCCESS)
            result = 15;
        control.memory_budget = other;
        expected = RGN_PATH_INVALID_REQUEST;
    }
    if (mode == 6) {
        if (rgn_navigation_cancellation_create(&cancellation) != RGN_NAVIGATION_SUCCESS)
            result = 2;
        if (!result && rgn_navigation_cancellation_cancel(cancellation) != RGN_NAVIGATION_SUCCESS)
            result = 3;
        control.cancellation = cancellation;
    }
    if (!result
        && (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) != RGN_NAVIGATION_SUCCESS
            || !api.stationary_ground_propose))
        result = 4;
    if (!result) {
        transport = api.stationary_ground_propose(&query,
                                                  &bodies[0].body,
                                                  2,
                                                  (mode == 11 ? 1 : sizeof bodies[0]),
                                                  &terrain,
                                                  &routing,
                                                  &control,
                                                  &work,
                                                  output,
                                                  (mode == 10 ? 2 : 10),
                                                  &info);
        if (mode == 7 || mode == 8 || mode == 9 || mode == 11 || mode == 15) {
            if (mode == 8 && (!work.terrain_checks || !work.pair_checks))
                result = 14;
            if (mode == 7 && transport != RGN_NAVIGATION_NOT_SUPPORTED)
                result = 11;
            if ((mode == 9 || mode == 11 || mode == 15)
                && transport != RGN_NAVIGATION_INVALID_ARGUMENT)
                result = 12;
            if (transport == RGN_NAVIGATION_SUCCESS
                || memcmp(
                       (const unsigned char*)output, (const unsigned char*)sentinel, sizeof output)
                       != 0)
                result = 5;
        } else if (transport != RGN_NAVIGATION_SUCCESS || info.status != expected)
            result = 6;
        else if (expected != RGN_PATH_SUCCESS) {
            if (info.written
                || memcmp(
                       (const unsigned char*)output, (const unsigned char*)sentinel, sizeof output)
                       != 0)
                result = 7;
        } else {
            if (mode == 20) {
                if (info.written != 2 || !same(output[0], mover.position)
                    || !same(output[1], query.target) || work.broad_visits != 2 || work.pair_checks
                    || work.terrain_checks != 1 || info.expanded_nodes)
                    result = 16;
            } else if (info.written < 3 || info.written > 10 || !same(output[0], mover.position)
                       || !same(output[info.written - 1], query.target) || !work.pair_checks
                       || !work.terrain_checks || !info.expanded_nodes)
                result = 8;
            for (i = 1; !result && i < info.written; ++i)
                for (j = 0; j < 2; ++j)
                    if (!safe(center(output[i - 1], mover.center_offset),
                              center(output[i], mover.center_offset),
                              center(bodies[j].body.position, bodies[j].body.center_offset),
                              bodies[j].body.radius + mover.radius))
                        result = 9;
            if (memcmp(output + info.written,
                       sentinel + info.written,
                       (10 - (size_t)info.written) * sizeof(RgnVec3))
                != 0)
                result = 10;
        }
    }
    if (!result && (mode == 0 || mode == 18 || mode == 19 || mode == 20)) {
        printf("%s,%.9g,%u,%u,%u,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64,
               mode == 20   ? "projected-parity"
               : mode == 19 ? "endpoint-parity"
               : mode == 18 ? "neck-parity"
                            : "ground-parity",
               (double)scale,
               turn,
               reverse,
               algorithm,
               info.status,
               work.broad_visits,
               work.pair_checks,
               work.terrain_checks,
               info.expanded_nodes,
               info.written);
        for (i = 0; i < info.written; ++i)
            printf(
                ",%.9g,%.9g,%.9g", (double)output[i].x, (double)output[i].y, (double)output[i].z);
        putchar('\n');
    }
    {
        RgnRetainedBudgetInfo memory = {
            sizeof(RgnRetainedBudgetInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0};
        if (rgn_navigation_retained_budget_info(budget, &memory) != RGN_NAVIGATION_SUCCESS
            || memory.used_bytes)
            result = 13;
    }
    if (cancellation)
        rgn_navigation_cancellation_destroy(cancellation);
    rgn_navigation_retained_budget_destroy(other);
    rgn_navigation_retained_budget_destroy(budget);
    if (result)
        // Fixed literal format; unsigned/double/int arguments match the numeric conversions.
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        fprintf(stderr,
                "C guidance mode=%u scale=%g turn=%u reverse=%u algorithm=%u error=%d\n",
                mode,
                (double)scale,
                turn,
                reverse,
                algorithm,
                result);
    return result;
}
int main(void) {
    const float scales[] = {.5F, 1, 8};
    unsigned s = 0, turn = 0, reverse = 0, algorithm = 0, mode = 0;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            for (reverse = 0; reverse < 2; ++reverse)
                for (algorithm = 0; algorithm < 3; ++algorithm)
                    if (run(s == 2 ? 2.F : scales[s], turn, reverse, algorithm, 20))
                        return 1;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            for (reverse = 0; reverse < 2; ++reverse)
                for (algorithm = 0; algorithm < 3; ++algorithm)
                    if (run(scales[s], turn, reverse, algorithm, 0))
                        return 1;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            for (reverse = 0; reverse < 2; ++reverse)
                for (algorithm = 0; algorithm < 3; ++algorithm)
                    if (run(s == 2 ? 2.F : scales[s], turn, reverse, algorithm, 18))
                        return 1;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            for (reverse = 0; reverse < 2; ++reverse)
                for (algorithm = 0; algorithm < 3; ++algorithm)
                    if (run(s == 2 ? 2.F : scales[s], turn, reverse, algorithm, 19))
                        return 1;
    {
        RgnNativeApi api = RGN_NATIVE_API_INIT;
        uint64_t output = 123;
        if (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) != RGN_NAVIGATION_SUCCESS
            || !api.stationary_ground_capacity
            || api.stationary_ground_capacity(2, 64, &output) != RGN_NAVIGATION_SUCCESS
            || output != 29
            || api.stationary_ground_capacity(SIZE_MAX, 64, &output) != RGN_NAVIGATION_SUCCESS
            || output != 64
            || rgn_navigation_stationary_ground_capacity(2, 64, NULL)
                   != RGN_NAVIGATION_INVALID_ARGUMENT)
            return 1;
    }
    for (mode = 1; mode <= 17; ++mode)
        if (run(1, 0, 0, 0, mode))
            return 1;
    puts("stationary Ground C11: 72 projected + 72 corner + 72 neck + 72 endpoint variants and 17 "
         "refusal/callback cases passed");
    return 0;
}
