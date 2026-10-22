#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <rgn_test/composition_cases.h>

#define TEST_STRINGIFY_IMPL(value) #value
#define TEST_STRINGIFY(value) TEST_STRINGIFY_IMPL(value)
#define CHECK(value)                                                                               \
    do {                                                                                           \
        if (!(value)) {                                                                            \
            fputs("line " TEST_STRINGIFY(__LINE__) ": " #value "\n", stderr);                      \
            ok = 0;                                                                                \
            goto done;                                                                             \
        }                                                                                          \
    } while (0)

typedef struct PaddedMember {
    RgnStationaryCohortMember value;
    uint64_t host_data;
} PaddedMember;
typedef struct Fixture {
    RgnNativeApi api;
    RgnRetainedBudget* budget;
    RgnRetainedConstraint* terrain;
    RgnMovementController* configuration[2];
    RgnCancellationToken* cancellation;
    RgnExecutionControl execution;
    RgnIncrementalSettings routing;
    RgnMotionScheduleSettings forecast;
    RgnStationaryCohortGrant grant;
    PaddedMember members[2];
    RgnStationaryGroundBody fixed;
    RgnMovementPredictionMode modes[2];
    uint64_t revision, stamps, retains, releases, exact_radius_calls;
    float minimum_terrain_radius;
    unsigned mutate, callback_error;
} Fixture;
static void RGN_NATIVE_CALL retain(void* data) {
    ++((Fixture*)data)->retains;
}
static void RGN_NATIVE_CALL release(void* data) {
    ++((Fixture*)data)->releases;
}
static RgnNavigationStatus RGN_NATIVE_CALL stamp(void* data, RgnTrajectoryConstraintStamp* value) {
    Fixture* fixture = (Fixture*)data;
    ++fixture->stamps;
    if (fixture->mutate && fixture->stamps == 1) {
        unsigned i = 0;
        fixture->grant.maximum_orders = fixture->grant.maximum_certificate_checks = 0;
        fixture->modes[0] = fixture->modes[1] = RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX;
        fixture->routing.maximum_expansions = 0;
        fixture->fixed.radius = 1000;
        for (i = 0; i < 2; ++i) {
            fixture->members[i].value.identity += 100;
            fixture->members[i].value.target = (RgnVec3){100, 100, 100};
            fixture->members[i].value.mode_count = 0;
        }
    }
    if (fixture->callback_error)
        return RGN_NAVIGATION_INVALID_ARGUMENT;
    *value = (RgnTrajectoryConstraintStamp){RGN_NAVIGATION_DOMAIN_GROUND, 1, fixture->revision};
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL contains(void* data,
                                                    const RgnVec3* point,
                                                    uint32_t* yes) {
    (void)data;
    *yes = isfinite(point->x) && isfinite(point->y) && isfinite(point->z);
    return RGN_NAVIGATION_SUCCESS;
}
static RgnNavigationStatus RGN_NATIVE_CALL
sweep(void* data, const RgnVec3* from, const RgnVec3* to, float radius, uint32_t* yes) {
    Fixture* fixture = (Fixture*)data;
    if (radius == fixture->minimum_terrain_radius)
        ++fixture->exact_radius_calls;
    *yes = isfinite(from->x) && isfinite(to->x) && radius >= fixture->minimum_terrain_radius;
    return RGN_NAVIGATION_SUCCESS;
}
static RgnVec3 transform(float x, float y, float scale, unsigned turn) {
    unsigned i = 0;
    for (i = 0; i < turn; ++i) {
        float previous = x;
        x = -y;
        y = previous;
    }
    return (RgnVec3){16 + scale * x, -8 + scale * y, 2};
}
static int initialize(Fixture* fixture, float scale, unsigned turn, unsigned reverse) {
    unsigned i = 0;
    int ok = 1;
    const uint64_t ground = RGN_NAVIGATION_DOMAIN_GROUND;
    RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementControllerSettings settings = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnTrajectoryConstraint callbacks = RGN_TRAJECTORY_CONSTRAINT_INIT;
    RgnRetainedConstraintSettings retained = RGN_RETAINED_CONSTRAINT_SETTINGS_INIT;
    *fixture = (Fixture){0};
    fixture->api = RGN_NATIVE_API_INIT;
    CHECK(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &fixture->api)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(fixture->api.stationary_cohort_prepare && fixture->api.stationary_cohort_source_status);
    CHECK(rgn_navigation_retained_budget_create(2097152, &fixture->budget)
          == RGN_NAVIGATION_SUCCESS);
    fixture->execution = (RgnExecutionControl)RGN_EXECUTION_CONTROL_INIT;
    fixture->execution.memory_budget = fixture->budget;
    fixture->routing = (RgnIncrementalSettings)RGN_INCREMENTAL_SETTINGS_INIT;
    fixture->routing.memory_budget = fixture->budget;
    fixture->forecast = (RgnMotionScheduleSettings)RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    fixture->forecast.time_step = 1.F / 30;
    fixture->forecast.maximum_steps = 4096;
    fixture->forecast.goal_hold_seconds = 0;
    fixture->grant = RGN_STATIONARY_COHORT_GRANT_INIT;
    fixture->grant.maximum_bodies = 16;
    fixture->grant.maximum_orders = 2;
    fixture->grant.maximum_certificate_checks = 100000;
    fixture->grant.tracking_margin = .025F * scale;
    fixture->grant.forecast = &fixture->forecast;
    fixture->fixed = RGN_STATIONARY_GROUND_BODY_INIT;
    fixture->fixed.position = transform(12, 12, scale, turn);
    fixture->fixed.radius = .125F * scale;
    fixture->modes[0] = RGN_MOVEMENT_PREDICTION_TRACKING;
    fixture->modes[1] = RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX;
    fixture->revision = 1;
    callbacks.user_data = fixture;
    callbacks.stamp = stamp;
    callbacks.contains = contains;
    callbacks.permits_segment = sweep;
    retained.callbacks = &callbacks;
    retained.user_data = fixture;
    retained.retain = retain;
    retained.release = release;
    CHECK(rgn_navigation_constraint_create(&retained, &fixture->terrain) == RGN_NAVIGATION_SUCCESS);
    profile.domains = &ground;
    profile.domain_count = 1;
    profile.radius = .125F * scale;
    profile.height = .25F * scale;
    profile.maximum_speed = 2 * scale;
    profile.maximum_acceleration = profile.maximum_deceleration = 8 * scale;
    profile.maximum_jerk = 64 * scale;
    settings.waypoint_tolerance = .1F * scale;
    settings.look_ahead_distance = .5F * scale;
    settings.slowdown_distance = scale;
    settings.arrival_tolerance = .2F * scale;
    settings.motion_plan.smoothing.mode = RGN_SMOOTHING_LINEAR;
    for (i = 0; i < 2; ++i) {
        unsigned slot = reverse ? 1 - i : i;
        RgnStationaryCohortMember* row = &fixture->members[i].value;
        CHECK(rgn_movement_controller_create(&profile, &settings, &fixture->configuration[i])
              == RGN_NAVIGATION_SUCCESS);
        *row = RGN_STATIONARY_COHORT_MEMBER_INIT;
        row->identity = i + 1;
        row->intention_revision = 1;
        row->configuration = fixture->configuration[i];
        row->terrain = fixture->terrain;
        row->expected_source = (RgnTrajectoryConstraintStamp){ground, 1, 1};
        row->initial.position = transform(slot ? 4.F : -4.F, -2, scale, turn);
        row->target = transform(slot ? -4.F : 4.F, 2, scale, turn);
        row->body_radius = row->clearance_radius = profile.radius;
        row->arrival_precision = .1F * scale;
        row->maximum_pair_checks = 100000;
        row->routing = &fixture->routing;
        row->modes = fixture->modes;
        row->mode_count = 2;
        row->control = &fixture->execution;
        fixture->members[i].host_data = UINT64_MAX;
    }
done:
    return ok;
}
static void destroy(Fixture* fixture) {
    unsigned i = 0;
    for (i = 0; i < 2; ++i)
        rgn_movement_controller_destroy(fixture->configuration[i]);
    rgn_navigation_constraint_destroy(fixture->terrain);
    rgn_navigation_cancellation_destroy(fixture->cancellation);
    rgn_navigation_retained_budget_destroy(fixture->budget);
}
static RgnNavigationStatus prepare(Fixture* fixture, RgnPreparedStationaryCohort** owner) {
    return fixture->api.stationary_cohort_prepare(&fixture->members[0].value,
                                                  2,
                                                  sizeof(PaddedMember),
                                                  &fixture->fixed,
                                                  1,
                                                  sizeof(fixture->fixed),
                                                  &fixture->grant,
                                                  &fixture->execution,
                                                  owner);
}
static int
success(float scale, unsigned turn, unsigned reverse, unsigned mutation, float clearance_factor) {
    int ok = 1;
    unsigned i = 0;
    Fixture fixture;
    RgnPreparedStationaryCohort* owner = NULL;
    RgnPreparedMovement* candidate = NULL;
    RgnReservations* table = NULL;
    RgnTimedPoint* points = NULL;
    uint64_t order[2] = {UINT64_MAX, UINT64_MAX}, written = 0;
    uint32_t table_status = 0;
    RgnStationaryCohortInfo info = RGN_STATIONARY_COHORT_INFO_INIT;
    RgnStationaryCohortReceipt receipt = RGN_STATIONARY_COHORT_RECEIPT_INIT;
    RgnReservationSettings settings = RGN_RESERVATION_SETTINGS_INIT;
    RgnRetainedBudgetInfo usage = {
        sizeof(RgnRetainedBudgetInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0};
    RgnMovementPreparationStatus source_status = RGN_MOVEMENT_PREPARATION_INVALID_REQUEST;
    CHECK(initialize(&fixture, scale, turn, reverse));
    fixture.mutate = mutation;
    fixture.minimum_terrain_radius = fixture.members[0].value.body_radius * clearance_factor;
    for (i = 0; i < 2; ++i)
        fixture.members[i].value.clearance_radius = fixture.minimum_terrain_radius;
    CHECK(prepare(&fixture, &owner) == RGN_NAVIGATION_SUCCESS && owner);
    CHECK(fixture.api.stationary_cohort_info(owner, &info) == RGN_NAVIGATION_SUCCESS);
    CHECK(info.status == RGN_MOVEMENT_PREPARATION_SUCCESS && info.members == 2 && info.orders == 1
          && info.has_grant && info.maximum_orders == 2 && info.maximum_certificate_checks == 100000
          && info.certificate_checks > 3 && info.physical_steps > 0
          && fixture.exact_radius_calls > 0);
    CHECK(fixture.api.stationary_cohort_order(owner, NULL, 0, &written) == RGN_NAVIGATION_SUCCESS
          && written == 2);
    CHECK(fixture.api.stationary_cohort_order(owner, order, 1, &written)
              == RGN_NAVIGATION_BUDGET_EXCEEDED
          && order[0] == UINT64_MAX);
    CHECK(fixture.api.stationary_cohort_order(owner, order, 2, &written) == RGN_NAVIGATION_SUCCESS
          && order[0] == 0 && order[1] == 1);
    settings.maximum_agents = 16;
    settings.maximum_points = 16384;
    CHECK(rgn_navigation_reservations_create(&settings, &table) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_navigation_reservations_advance(table, 1, info.begin_seconds, &table_status)
              == RGN_NAVIGATION_SUCCESS
          && table_status == RGN_RESERVATION_SUCCESS);
    for (i = 0; i < 2; ++i) {
        RgnReservationConflict conflict = RGN_RESERVATION_CONFLICT_INIT;
        CHECK(fixture.api.stationary_cohort_member(owner, i, &receipt) == RGN_NAVIGATION_SUCCESS
              && receipt.identity == i + 1 && receipt.intention_revision == 1);
        CHECK(fixture.api.stationary_cohort_points(owner, i, NULL, 0, &written)
                  == RGN_NAVIGATION_SUCCESS
              && written > 2);
        points = (RgnTimedPoint*)calloc((size_t)written, sizeof(*points));
        CHECK(points);
        points[0].position.x = -999;
        CHECK(fixture.api.stationary_cohort_points(owner, i, points, written - 1, &written)
                  == RGN_NAVIGATION_BUDGET_EXCEEDED
              && points[0].position.x == -999);
        CHECK(fixture.api.stationary_cohort_points(owner, i, points, written, &written)
              == RGN_NAVIGATION_SUCCESS);
        CHECK(points[0].seconds == info.begin_seconds
              && points[written - 1].seconds == info.end_seconds);
        CHECK(rgn_navigation_reservations_reserve(table,
                                                  1,
                                                  receipt.identity,
                                                  receipt.body_radius + info.tracking_margin,
                                                  points,
                                                  written,
                                                  &conflict)
                  == RGN_NAVIGATION_SUCCESS
              && conflict.status == RGN_RESERVATION_SUCCESS);
        free(points);
        points = NULL;
    }
    CHECK(fixture.api.stationary_cohort_candidate(owner, 0, &candidate) == RGN_NAVIGATION_SUCCESS
          && candidate);
    for (i = 0; i < 2; ++i) {
        rgn_movement_controller_destroy(fixture.configuration[i]);
        fixture.configuration[i] = NULL;
    }
    rgn_navigation_constraint_destroy(fixture.terrain);
    fixture.terrain = NULL;
    CHECK(!fixture.releases);
    CHECK(fixture.api.stationary_cohort_source_status(owner, &source_status)
              == RGN_NAVIGATION_SUCCESS
          && source_status == RGN_MOVEMENT_PREPARATION_SUCCESS);
    ++fixture.revision;
    CHECK(fixture.api.stationary_cohort_source_status(owner, &source_status)
              == RGN_NAVIGATION_SUCCESS
          && source_status == RGN_MOVEMENT_PREPARATION_STALE_SOURCE);
    fixture.api.stationary_cohort_destroy(owner);
    owner = NULL;
    {
        RgnMovementPreparationInfo preparation = RGN_MOVEMENT_PREPARATION_INFO_INIT;
        CHECK(rgn_movement_preparation_info(candidate, &preparation) == RGN_NAVIGATION_SUCCESS
              && preparation.status == RGN_MOVEMENT_PREPARATION_SUCCESS
              && preparation.selected_mode == RGN_MOVEMENT_PREDICTION_TRACKING);
    }
    rgn_movement_preparation_destroy(candidate);
    candidate = NULL;
    CHECK(fixture.retains == 1 && fixture.releases == 1);
    CHECK(rgn_navigation_retained_budget_info(fixture.budget, &usage) == RGN_NAVIGATION_SUCCESS
          && usage.used_bytes == 0);
done:
    free(points);
    rgn_movement_preparation_destroy(candidate);
    rgn_stationary_cohort_destroy(owner);
    rgn_navigation_reservations_destroy(table);
    destroy(&fixture);
    return ok;
}
static int refusal(unsigned mode) {
    int ok = 1;
    Fixture fixture;
    RgnPreparedStationaryCohort* owner = NULL;
    RgnPreparedMovement* candidate = NULL;
    RgnStationaryCohortInfo info = RGN_STATIONARY_COHORT_INFO_INIT;
    RgnMovementPreparationStatus expected = RGN_MOVEMENT_PREPARATION_INVALID_REQUEST;
    CHECK(initialize(&fixture, 1, 0, 0));
    if (mode == 0)
        fixture.grant.maximum_orders = 0;
    if (mode == 1) {
        fixture.grant.maximum_certificate_checks = 1;
        expected = RGN_MOVEMENT_PREPARATION_BUDGET_EXCEEDED;
    }
    if (mode == 2) {
        fixture.members[1].value.initial.position = fixture.members[0].value.initial.position;
        expected = RGN_MOVEMENT_PREPARATION_NO_PATH;
    }
    if (mode == 3) {
        ++fixture.revision;
        expected = RGN_MOVEMENT_PREPARATION_STALE_SOURCE;
    }
    if (mode == 4) {
        CHECK(rgn_navigation_cancellation_create(&fixture.cancellation) == RGN_NAVIGATION_SUCCESS);
        CHECK(rgn_navigation_cancellation_cancel(fixture.cancellation) == RGN_NAVIGATION_SUCCESS);
        fixture.execution.cancellation = fixture.cancellation;
        expected = RGN_MOVEMENT_PREPARATION_CANCELLED;
    }
    if (mode == 5)
        fixture.members[1].value.identity = fixture.members[0].value.identity;
    if (mode == 6)
        fixture.fixed.velocity.x = .01F;
    if (mode == 7)
        fixture.grant.maximum_bodies = 0;
    if (mode == 8)
        fixture.grant.maximum_certificate_checks = 0;
    CHECK(prepare(&fixture, &owner) == RGN_NAVIGATION_SUCCESS && owner);
    CHECK(fixture.api.stationary_cohort_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == expected && !info.members && !info.has_grant && !info.physical_steps);
    CHECK(fixture.api.stationary_cohort_candidate(owner, 0, &candidate)
              == RGN_NAVIGATION_INVALID_ARGUMENT
          && candidate == NULL);
    if (mode == 1)
        CHECK(info.certificate_checks == 1);
    if (mode == 0 || mode >= 4)
        CHECK(fixture.stamps == 0);
done:
    rgn_movement_preparation_destroy(candidate);
    rgn_stationary_cohort_destroy(owner);
    destroy(&fixture);
    return ok;
}
static int pruned_ordering(float scale, unsigned turn) {
    int ok = 1;
    unsigned i = 0;
    Fixture fixture;
    RgnStationaryCohortMember members[4];
    RgnPreparedStationaryCohort* owner = NULL;
    RgnStationaryCohortInfo info = RGN_STATIONARY_COHORT_INFO_INIT;
    uint64_t order[4], written = 0;
    CHECK(initialize(&fixture, scale, turn, 0));
    members[0] = fixture.members[0].value;
    members[1] = fixture.members[1].value;
    members[0].target = members[1].initial.position;
    members[1].target = transform(4, 2, scale, turn);
    for (i = 2; i < 4; ++i) {
        float y = i == 2 ? -8.F : -6.F;
        members[i] = members[0];
        members[i].identity = i + 1;
        members[i].initial.position = transform(12, y, scale, turn);
        members[i].target = transform(14, y, scale, turn);
    }
    CHECK(fixture.api.stationary_cohort_prepare(members,
                                                4,
                                                sizeof(members[0]),
                                                &fixture.fixed,
                                                1,
                                                sizeof(fixture.fixed),
                                                &fixture.grant,
                                                &fixture.execution,
                                                &owner)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(fixture.api.stationary_cohort_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_PREPARATION_SUCCESS && info.orders == 2
          && info.candidates == 5 && info.certificates == 1 && info.members == 4);
    CHECK(fixture.api.stationary_cohort_order(owner, order, 4, &written) == RGN_NAVIGATION_SUCCESS
          && written == 4 && order[0] == 1 && order[1] == 0 && order[2] == 2 && order[3] == 3);
done:
    rgn_stationary_cohort_destroy(owner);
    destroy(&fixture);
    return ok;
}
static int initial_conflict(unsigned kind) {
    int ok = 1;
    Fixture fixture;
    RgnPreparedStationaryCohort* owner = NULL;
    RgnStationaryGroundBody fixed[2];
    RgnStationaryCohortInfo info = RGN_STATIONARY_COHORT_INFO_INIT;
    unsigned first_fixed = 0, second_fixed = 0;
    uint64_t second_index = 1;
    size_t capacity = 0, index = 0;
    struct {
        RgnStationaryCohortInfo info;
        uint64_t canary;
    } output;
    const size_t capacities[] = {offsetof(RgnStationaryCohortInfo, has_initial_conflict),
                                 offsetof(RgnStationaryCohortInfo, first_index),
                                 sizeof(RgnStationaryCohortInfo),
                                 sizeof(output)};
    CHECK(initialize(&fixture, 1, 0, 0));
    fixed[0] = fixed[1] = fixture.fixed;
    if (kind == 0)
        fixture.members[1].value.initial.position = fixture.members[0].value.initial.position;
    else if (kind == 1) {
        fixed[0].position = fixture.members[0].value.initial.position;
        second_index = 0;
        second_fixed = 1;
    } else
        first_fixed = second_fixed = 1;
    CHECK(fixture.api.stationary_cohort_prepare(&fixture.members[0].value,
                                                2,
                                                sizeof(PaddedMember),
                                                fixed,
                                                kind == 2 ? 2 : 1,
                                                sizeof(fixed[0]),
                                                &fixture.grant,
                                                &fixture.execution,
                                                &owner)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(fixture.api.stationary_cohort_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_PREPARATION_NO_PATH && info.has_initial_conflict
          && info.first_fixed == first_fixed && info.second_fixed == second_fixed
          && info.first_index == 0 && info.second_index == second_index);
    for (index = 0; index < sizeof(capacities) / sizeof(capacities[0]); ++index) {
        unsigned char* bytes = (unsigned char*)&output;
        capacity = capacities[index];
        // Poison exactly this record and its future tail; every written byte is
        // bounded by the actual object, independently of the advertised capacity.
        for (size_t byte = 0; byte < sizeof(output); ++byte)
            bytes[byte] = 0xA5;
        output.info.struct_size = (uint32_t)capacity;
        output.info.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
        CHECK(fixture.api.stationary_cohort_info(owner, &output.info) == RGN_NAVIGATION_SUCCESS
              && output.info.struct_size == capacity && output.info.status == info.status);
        if (capacity >= sizeof(info))
            CHECK(output.info.has_initial_conflict && output.info.second_index == second_index);
        else if (capacity > offsetof(RgnStationaryCohortInfo, has_initial_conflict))
            CHECK(!output.info.has_initial_conflict);
        CHECK(output.canary == UINT64_C(0xA5A5A5A5A5A5A5A5));
        while (capacity < sizeof(output)) {
            CHECK(bytes[capacity] == 0xA5);
            ++capacity;
        }
    }
done:
    rgn_stationary_cohort_destroy(owner);
    destroy(&fixture);
    return ok;
}
static int composed_capability(const CompositionCase* row, float scale, unsigned reverse) {
    Fixture fixture = {0};
    RgnPreparedStationaryCohort* owner = NULL;
    RgnStationaryCohortInfo info = RGN_STATIONARY_COHORT_INFO_INIT;
    const uint64_t domains[] = {
        RGN_NAVIGATION_DOMAIN_GROUND, RGN_NAVIGATION_DOMAIN_VOLUME, RGN_NAVIGATION_DOMAIN_SURFACE};
    int ok = initialize(&fixture, scale, 0, reverse);
    if (!ok)
        goto done;
    CHECK(row->domain < sizeof(domains) / sizeof(domains[0]));
    fixture.grant.maximum_orders = row->orders;
    fixture.grant.maximum_certificate_checks = row->checks;
    for (unsigned i = 0; i < 2; ++i) {
        fixture.members[i].value.expected_source.domain = domains[row->domain];
        fixture.members[i].value.initial.velocity.x = row->velocity * scale;
    }
    CHECK(rgn_stationary_cohort_prepare(&fixture.members[0].value,
                                        2,
                                        sizeof(fixture.members[0]),
                                        &fixture.fixed,
                                        1,
                                        sizeof(fixture.fixed),
                                        &fixture.grant,
                                        &fixture.execution,
                                        &owner)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_stationary_cohort_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && (unsigned)info.status == row->native_status);
    printf("composition_c %s scale=%g reverse=%u status=%u\n",
           row->name,
           (double)scale,
           reverse,
           (unsigned)info.status);
done:
    rgn_stationary_cohort_destroy(owner);
    destroy(&fixture);
    return ok;
}
static int composed_capabilities(const char* path) {
    FILE* source = fopen(path, "r");
    CompositionCase row = {0};
    unsigned count = 0;
    const float scales[] = {.5F, 1.F, 2.F};
    int ok = source != NULL;
    if (!source)
        return 0;
    while (read_composition_case(source, &row) == 7 && ok) {
        for (unsigned s = 0; s < 3 && ok; ++s)
            for (unsigned reverse = 0; reverse < 2 && ok; ++reverse) {
                ok = composed_capability(&row, scales[s], reverse);
                ++count;
            }
    }
    ok = ok && count == 48 && feof(source);
    fclose(source);
    return ok;
}
int main(int argc, char** argv) {
    if ((argc != 1 && argc != 2) || (argc == 2 && !composed_capabilities(argv[1])))
        return EXIT_FAILURE;
    unsigned s = 0, turn = 0, reverse = 0, mode = 0, clearance = 0;
    const float scales[] = {.5F, 1.F, 2.F};
    const float clearances[] = {0.F, .5F, 1.F, 2.F};
    for (mode = 0; mode < 3; ++mode)
        if (!initial_conflict(mode))
            return EXIT_FAILURE;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            if (!pruned_ordering(scales[s], turn))
                return EXIT_FAILURE;
    for (s = 0; s < 3; ++s)
        for (turn = 0; turn < 4; ++turn)
            for (reverse = 0; reverse < 2; ++reverse)
                for (clearance = 0; clearance < 4; ++clearance)
                    if (!success(scales[s], turn, reverse, 0, clearances[clearance]))
                        return EXIT_FAILURE;
    if (!success(1, 0, 0, 1, 1))
        return EXIT_FAILURE;
    for (mode = 0; mode < 9; ++mode)
        if (!refusal(mode))
            return EXIT_FAILURE;
    puts("Stationary cohort C11: 96 transformed/oracle-clearance cohorts, capture, lifetime, bulk "
         "and 9 refusals "
         "passed");
    return EXIT_SUCCESS;
}
