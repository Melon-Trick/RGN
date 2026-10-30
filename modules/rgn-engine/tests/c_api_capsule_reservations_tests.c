#include <rgn/native_api.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "reserved_capsule_cases.h"

/* This executable is compiled as C11 and uses only the installed public ABI. */
static void require_case(int condition, long identity, int line) {
    if (!condition) {
        printf("capsule-case %ld: C boundary check failed at %d\n", identity, line);
        fflush(stdout);
        _Exit(EXIT_FAILURE);
    }
}
#define CHECK(value) require_case((value), fixture->id, __LINE__)

static RgnVec3 transform(RgnVec3 point, const ReservedCapsuleCase* fixture) {
    const RgnVec3 rotated = {-point.y + 2, point.x - 3, point.z};
    return fixture->quarter_turn ? rotated : point;
}
static double gap(RgnVec3 a, RgnVec3 a1, RgnVec3 b, RgnVec3 b1, float height) {
    const float first[] = {a.x, a.y, a.z}, next_first[] = {a1.x, a1.y, a1.z};
    const float second[] = {b.x, b.y, b.z}, next_second[] = {b1.x, b1.y, b1.z};
    return capsule_swept_gap(first, next_first, second, next_second, height);
}
typedef struct CapsuleWorld {
    RgnNavigationEngine* engine;
    RgnReservations* table;
} CapsuleWorld;
typedef struct CapsuleGroup {
    RgnNavigationEngineHandle agents[4];
    RgnMovementState states[4];
    RgnReservationModelObservation observations[4];
    RgnVec3 goals[4], goal;
} CapsuleGroup;
typedef struct CapsulePlayback {
    uint64_t trace;
    int frames;
    double minimum_gap;
} CapsulePlayback;

static CapsuleWorld create_world(const ReservedCapsuleCase* fixture) {
    RgnNavigationEngine* engine = NULL;
    RgnReservations* table = NULL;
    RgnNavigationEngineCreateInfo creation = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    const RgnTriangle floor[] = {{{-16, -16, 0}, {16, 16, 0}, {-16, 16, 0}},
                                 {{-16, -16, 0}, {16, -16, 0}, {16, 16, 0}}};
    const RgnAabb bounds = {{-16, -16, -1}, {16, 16, 4}};
    const RgnGroundNavigationSettings ground = RGN_GROUND_NAVIGATION_SETTINGS_INIT;
    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnReservationSettings settings = RGN_RESERVATION_SETTINGS_INIT;
    settings.maximum_agents = 8;
    settings.maximum_points = 65536;
    settings.delay_step_seconds = .05;
    settings.maximum_delay_steps = (uint64_t)fixture->delay_steps;
    CHECK(rgn_navigation_engine_create(&creation, &engine) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_navigation_engine_build_ground(engine, floor, 2, &bounds, &ground, &region)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_navigation_reservations_create(&settings, &table) == RGN_NAVIGATION_SUCCESS);
    uint32_t clock_status = RGN_RESERVATION_INVALID_REQUEST;
    CHECK(rgn_navigation_reservations_advance(table, 1, 0, &clock_status) == RGN_NAVIGATION_SUCCESS
          && clock_status == RGN_RESERVATION_SUCCESS);
    const CapsuleWorld result = {engine, table};
    return result;
}
static CapsuleGroup create_group(CapsuleWorld world, const ReservedCapsuleCase* fixture) {
    CapsuleGroup result = {0};
    RgnNavigationEngineHandle* agents = result.agents;
    RgnMovementState* states = result.states;
    RgnReservationModelObservation* observations = result.observations;
    RgnVec3* goals = result.goals;
    RgnNavigationEngine* engine = world.engine;
    RgnReservations* table = world.table;
    const RgnVec3 goal = transform((RgnVec3){8, 0, 0}, fixture);
    const RgnVec3 offset = {0, 0, fixture->height * .5F};
    for (int i = 0; i < 4; ++i) {
        RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
        RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
        profile.radius = .3F;
        profile.height = fixture->height;
        profile.maximum_speed = fixture->speed;
        profile.maximum_acceleration = fixture->acceleration;
        profile.maximum_deceleration = fixture->deceleration;
        profile.maximum_jerk = fixture->jerk;
        movement.arrival_tolerance = 3;
        CHECK(rgn_navigation_engine_agent_create(engine, &profile, &movement, &agents[i])
              == RGN_NAVIGATION_SUCCESS);
        CHECK(rgn_navigation_engine_set_reservation_execution(
                  engine, &agents[i], table, 1, (uint64_t)i + 1, fixture->height * .5F, &offset)
              == RGN_NAVIGATION_SUCCESS);
        const RgnMovementState initial = RGN_MOVEMENT_STATE_INIT;
        states[i] = initial;
        states[i].position = transform((RgnVec3){-8, ((float)i - 1.5F) * 2, 0}, fixture);
        const int slot = fixture->reverse ? 3 - i : i;
        observations[slot].base.agent = agents[i];
        observations[slot].base.observed = states[i];
        goals[slot] = goal;
    }
    result.goal = goal;
    return result;
}
static void
publish_catalog(CapsuleWorld world, const CapsuleGroup* group, const ReservedCapsuleCase* fixture) {
    RgnNavigationEngine* engine = world.engine;
    RgnReservations* table = world.table;
    const RgnReservationModelObservation* observations = group->observations;
    const RgnVec3* goals = group->goals;
    RgnTimedPoint* points = calloc(65536, sizeof(*points));
    CHECK(points != NULL);
    RgnReservationRouteCatalogSettings routes = RGN_RESERVATION_ROUTE_CATALOG_SETTINGS_INIT;
    routes.algorithm = RGN_RESERVATION_ROUTE_ARRIVAL_SUBREGIONS;
    RgnReservationCbsSettings cbs = RGN_RESERVATION_CBS_SETTINGS_INIT;
    cbs.search_algorithm = RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL;
    cbs.maximum_objective_factor = 1.25;
    cbs.budget_mode = RGN_RESERVATION_CBS_BUDGET_TIME_AND_MEMORY;
    cbs.maximum_seconds = 1;
    cbs.maximum_nodes = cbs.maximum_expansions = 0;
    cbs.maximum_bytes = UINT64_C(64) * 1024U * 1024U;
    RgnReservationRecoverySettings recovery = RGN_RESERVATION_RECOVERY_SETTINGS_INIT;
    recovery.algorithm = RGN_RESERVATION_ALGORITHM_CBS;
    recovery.cbs_settings = &cbs;
    recovery.time_step = .03125F;
    recovery.maximum_steps = 8192;
    recovery.maximum_points = 65536;
    recovery.delay_departure = 1;
    recovery.tracking_margin = .05F;
    RgnReservationRecoveryInfo info = RGN_RESERVATION_RECOVERY_INFO_INIT;
    RgnReservationRecoverySchedule schedules[4];
    RgnReservationRecoveryBuffer buffer = RGN_RESERVATION_RECOVERY_BUFFER_INIT;
    buffer.schedules = schedules;
    buffer.schedule_capacity = 4;
    buffer.points = points;
    buffer.point_capacity = 65536;
    buffer.info = &info;
    uint64_t selected[4];
    RgnReservationCatalogBuffer catalog = RGN_RESERVATION_CATALOG_BUFFER_INIT;
    catalog.recovery = &buffer;
    catalog.selected_routes = selected;
    catalog.selected_capacity = 4;
    CHECK(rgn_navigation_engine_navigate_catalog(
              engine, table, observations, 4, goals, &routes, &recovery, &catalog, NULL, NULL)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(info.path_status == RGN_PATH_SUCCESS && catalog.selected_count == 4
          && catalog.fine_queries == 16 && catalog.prepared_routes > 4
          && catalog.peak_admitted_bytes <= cbs.maximum_bytes && catalog.prepared_agents == 4
          && catalog.supplied_points >= info.point_count
          && catalog.supplied_points <= recovery.maximum_points && catalog.point_limited == 0);
    free(points);
}
static CapsulePlayback
play_group(CapsuleWorld world, CapsuleGroup* group, const ReservedCapsuleCase* fixture) {
    RgnNavigationEngine* engine = world.engine;
    RgnReservations* table = world.table;
    RgnNavigationEngineHandle* agents = group->agents;
    RgnMovementState* states = group->states;
    const RgnVec3 goal = group->goal;
    uint32_t clock_status = RGN_RESERVATION_INVALID_REQUEST;
    int arrived[4] = {0}, arrival_count = 0;
    uint64_t trace = UINT64_C(14695981039346656037);
    int frames = 0;
    double minimum_gap = INFINITY;
    const float dt = .03125F;
    for (int frame = 0; frame < 1920 && arrival_count < 4; ++frame) {
        RgnMovementState previous[4];
        for (int actor = 0; actor < 4; ++actor)
            previous[actor] = states[actor];
        CHECK(rgn_navigation_reservations_advance(table, 1, frame * (double)dt, &clock_status)
                  == RGN_NAVIGATION_SUCCESS
              && clock_status == RGN_RESERVATION_SUCCESS);
        for (int i = 0; i < 4; ++i) {
            if (arrived[i])
                continue;
            RgnNavigationEngineFrame command = RGN_NAVIGATION_ENGINE_FRAME_INIT;
            CHECK(rgn_navigation_engine_update(engine, &agents[i], &states[i], dt, &command)
                      == RGN_NAVIGATION_SUCCESS
                  && command.movement.valid);
            CHECK(command.destination.x == goal.x && command.destination.y == goal.y
                  && command.destination.z == goal.z);
            const RgnMovementCommand motion = command.movement;
            states[i].position.x += motion.desired_velocity.x * dt;
            states[i].position.y += motion.desired_velocity.y * dt;
            states[i].position.z += motion.desired_velocity.z * dt;
            states[i].velocity = motion.desired_velocity;
            states[i].acceleration = motion.desired_acceleration;
            states[i].forward = motion.desired_forward;
            states[i].up = motion.desired_up;
            CHECK(states[i].up.x == 0 && states[i].up.y == 0 && states[i].up.z == 1);
            if (command.state == RGN_NAVIGATION_ENGINE_AGENT_SUCCEEDED) {
                arrived[i] = 1;
                ++arrival_count;
            }
        }
        for (int i = 0; i < 4; ++i) {
            const float point[] = {
                states[i].position.x, states[i].position.y, states[i].position.z};
            trace = capsule_trace_hash(trace, point);
            for (int j = 0; j < i; ++j) {
                const double measured = gap(previous[i].position,
                                            states[i].position,
                                            previous[j].position,
                                            states[j].position,
                                            fixture->height);
                minimum_gap = fmin(minimum_gap, measured);
                CHECK(measured >= -1e-6);
            }
        }
        ++frames;
    }
    CHECK(arrival_count == 4);
    for (int i = 0; i < 4; ++i) {
        CHECK(gap(states[i].position, states[i].position, goal, goal, 0) <= 3);
        CHECK(states[i].velocity.x == 0 && states[i].velocity.y == 0 && states[i].velocity.z == 0
              && states[i].acceleration.x == 0 && states[i].acceleration.y == 0
              && states[i].acceleration.z == 0);
    }
    const CapsulePlayback result = {trace, frames, minimum_gap};
    return result;
}
static int execute(const ReservedCapsuleCase* fixture) {
    const CapsuleWorld world = create_world(fixture);
    CapsuleGroup group = create_group(world, fixture);
    publish_catalog(world, &group, fixture);
    const CapsulePlayback playback = play_group(world, &group, fixture);
    printf("capsule-case %ld C arrived=4 trace=%llu frames=%d gap=%.17g\n",
           fixture->id,
           (unsigned long long)playback.trace,
           playback.frames,
           playback.minimum_gap);
    rgn_navigation_engine_destroy(world.engine);
    rgn_navigation_reservations_destroy(world.table);
    return 1;
}
int main(int argc, char** argv) {
    if (!capsule_oracle_contract(.25F) || !capsule_oracle_contract(1)
        || !capsule_oracle_contract(4))
        return EXIT_FAILURE;
    if (argc != 2)
        return EXIT_FAILURE;
    FILE* source = fopen(argv[1], "r");
    if (!source)
        return EXIT_FAILURE;
    ReservedCapsuleCase fixture = {0};
    int count = 0, ok = 1;
    while (read_capsule_case(source, &fixture) == 9) {
        if (!execute(&fixture)) {
            ok = 0;
            break;
        }
        ++count;
    }
    ok = ok && count == 48 && feof(source);
    fclose(source);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
