#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Host simulation only, mirroring ground_jump_journey_tests.cpp through opaque C handles.
 * No internal headers, direct C++ Engine or custom provider can bypass this transport. */
static const float tick = .03125F;
typedef struct Scene {
    float scale, offset;
    unsigned rotated, reverse;
} Scene;
typedef struct Journey {
    Scene scene;
    RgnNavigationEngine* engine;
    RgnNavigationEngineHandle agent;
    RgnMovementState state;
    RgnVec3 arrival;
} Journey;
static void check(int condition, const char* message) {
    if (!condition) {
        fputs(message, stderr);
        fputs("\n", stderr);
        abort();
    }
}
static RgnVec3 point(Scene s, float x, float y, float z) {
    return (RgnVec3){s.offset + s.scale * (s.rotated ? y : x),
                     -s.offset + s.scale * (s.rotated ? x : y),
                     s.scale * z};
}
static int zero(RgnVec3 v) {
    return v.x == 0 && v.y == 0 && v.z == 0;
}
static void integrate(Journey* j, const RgnNavigationEngineFrame* frame) {
    check(frame->state != RGN_NAVIGATION_ENGINE_AGENT_FAILED, "C generated journey refused");
    if (frame->movement.valid) {
        j->state.position.x += frame->movement.desired_velocity.x * tick;
        j->state.position.y += frame->movement.desired_velocity.y * tick;
        j->state.position.z += frame->movement.desired_velocity.z * tick;
        j->state.velocity = frame->movement.desired_velocity;
        j->state.acceleration = frame->movement.desired_acceleration;
        j->state.forward = frame->movement.desired_forward;
        j->state.up = frame->movement.desired_up;
    }
}
static void prepare(Journey* j, Scene s) {
    RgnNavigationEngineCreateInfo config = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnGroundNavigationSettings build = RGN_GROUND_NAVIGATION_SETTINGS_INIT;
    RgnNavigationAgentProfile body = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnNavigationEngineStartInfo start = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    RgnNavigationActionPolicy policy = RGN_NAVIGATION_ACTION_POLICY_INIT;
    const uint64_t action = RGN_NAVIGATION_ACTION_GROUND_LINK;
    const RgnAabb bounds = {point(s, -5, -3, -1), point(s, 5, 3, 3)};
    RgnTriangle triangles[4];
    RgnMotionPlan* plan = NULL;
    RgnNavigationPath* path = NULL;
    RgnPathPoint anchor;
    const RgnVec3 from = point(s, s.reverse ? 3 : -3, 0, 0);
    const RgnVec3 to = point(s, s.reverse ? -3 : 3, 0, 0);
    size_t part = 0;
    j->scene = s;
    j->state = (RgnMovementState)RGN_MOVEMENT_STATE_INIT;
    for (part = 0; part < 2; ++part) {
        const float left = part ? 1.F : -4.F, right = part ? 4.F : -1.F;
        const RgnVec3 a = point(s, left, -2, 0), b = point(s, right, -2, 0);
        const RgnVec3 c = point(s, right, 2, 0), d = point(s, left, 2, 0);
        triangles[2 * part] = s.rotated ? (RgnTriangle){a, c, b} : (RgnTriangle){a, b, c};
        triangles[2 * part + 1] = s.rotated ? (RgnTriangle){a, d, c} : (RgnTriangle){a, c, d};
    }
    build.cell_size = .25F * s.scale;
    build.cell_height = .1F * s.scale;
    build.agent_radius = .2F * s.scale;
    build.agent_height = s.scale;
    build.minimum_region_size = 1;
    build.merged_region_size = 2;
    build.maximum_generated_links = 64;
    build.maximum_climb = .6F * s.scale;
    build.maximum_jump_rise = 1.25F * s.scale;
    build.maximum_jump_distance = 4 * s.scale;
    build.maximum_fall_distance = 3 * s.scale;
    check(rgn_navigation_engine_create(&config, &j->engine) == RGN_NAVIGATION_SUCCESS,
          "C Engine create");
    check(rgn_navigation_engine_build_ground(j->engine, triangles, 4, &bounds, &build, &region)
              == RGN_NAVIGATION_SUCCESS,
          "C Ground publication");
    body.actions = &action;
    body.action_count = 1;
    body.radius = .15F * s.scale;
    body.height = s.scale;
    body.maximum_speed = 2 * s.scale;
    body.maximum_acceleration = 8 * s.scale;
    body.maximum_deceleration = 8 * s.scale;
    body.maximum_jerk = 40 * s.scale;
    movement.waypoint_tolerance = .25F * s.scale;
    movement.arrival_tolerance = .1F * s.scale;
    movement.look_ahead_distance = movement.slowdown_distance = 2 * s.scale;
    check(rgn_navigation_engine_agent_create(j->engine, &body, &movement, &j->agent)
              == RGN_NAVIGATION_SUCCESS,
          "C body publication");
    policy.capacity = 1;
    policy.timeout_seconds = 4;
    policy.require_landing_support = 1;
    check(rgn_navigation_engine_register_external_action(
              j->engine, RGN_ACTION_TARGET_DOMAIN, RGN_NAVIGATION_DOMAIN_GROUND, &policy)
              == RGN_NAVIGATION_SUCCESS,
          "C host registration");
    check(rgn_navigation_engine_navigate(j->engine, &j->agent, &from, &to, &start)
              == RGN_NAVIGATION_SUCCESS,
          "C generated route");
    check(rgn_navigation_engine_get_motion_plan(j->engine, &j->agent, &plan)
              == RGN_NAVIGATION_SUCCESS,
          "C capture plan");
    check(rgn_motion_plan_get_path(plan, &path) == RGN_NAVIGATION_SUCCESS,
          "C capture route anchors");
    check(rgn_navigation_path_point(path, 0, &anchor) == RGN_NAVIGATION_SUCCESS, "C first anchor");
    j->state.position = anchor.position;
    j->state.support = RGN_NAVIGATION_SUPPORT_SUPPORTED;
    check(rgn_navigation_path_point(path, rgn_navigation_path_point_count(path) - 1, &anchor)
              == RGN_NAVIGATION_SUCCESS,
          "C final anchor");
    j->arrival = anchor.position;
    rgn_navigation_path_destroy(path);
    rgn_motion_plan_destroy(plan);
}
static RgnNavigationAction* approach(Journey* j) {
    unsigned n = 0;
    for (n = 0; n < 2048; ++n) {
        RgnNavigationAction* pending = NULL;
        RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
        const RgnNavigationStatus status =
            rgn_navigation_engine_capture_pending_action(j->engine, &j->agent, &pending);
        if (status == RGN_NAVIGATION_SUCCESS)
            return pending;
        check(status == RGN_NAVIGATION_NOT_READY && pending == NULL,
              "C poll has no implicit action");
        check(rgn_navigation_engine_update(j->engine, &j->agent, &j->state, tick, &frame)
                  == RGN_NAVIGATION_SUCCESS,
              "C approach update");
        integrate(j, &frame);
    }
    check(0, "C generated action never dispatched");
    return NULL;
}
static void fly(Journey* j, RgnNavigationActionInfo info, RgnMotionPlanActionInfo traversal) {
    RgnActionTrajectory* curve = NULL;
    float duration = 0;
    unsigned n = 0;
    RgnVec3 direction = {traversal.landing.x - j->state.position.x,
                         traversal.landing.y - j->state.position.y,
                         traversal.landing.z - j->state.position.z + 4 * j->scene.scale};
    const float length =
        sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    direction.x /= length;
    direction.y /= length;
    direction.z /= length;
    traversal.takeoff = j->state.position;
    traversal.motion = RGN_NAVIGATION_TRANSITION_BALLISTIC;
    traversal.duration = 1;
    traversal.gravity = (RgnVec3){0, 0, -8 * j->scene.scale};
    traversal.entry_direction = direction;
    traversal.maximum_speed = 8 * j->scene.scale;
    check(rgn_action_trajectory_create(&traversal, NULL, 0, &curve, &duration)
                  == RGN_NAVIGATION_SUCCESS
              && duration == 1,
          "C native host curve");
    for (n = 1; n <= 32; ++n) {
        RgnMovementState next = RGN_MOVEMENT_STATE_INIT;
        RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
        check(rgn_action_trajectory_sample(curve, (float)n * tick, &next) == RGN_NAVIGATION_SUCCESS,
              "C host flight sample");
        next.support = RGN_NAVIGATION_SUPPORT_UNSUPPORTED;
        check(next.position.z >= fminf(j->state.position.z, traversal.landing.z),
              "C flight above floors");
        check(rgn_navigation_engine_update_action(j->engine,
                                                  &j->agent,
                                                  info.execution_id,
                                                  info.request_id,
                                                  &j->state,
                                                  &next,
                                                  tick,
                                                  &frame)
                      == RGN_NAVIGATION_SUCCESS
                  && frame.movement.valid,
              "C admit host flight");
        j->state = next;
    }
    check(!zero(j->state.velocity), "C pre-contact velocity must survive sampling");
    rgn_action_trajectory_destroy(curve);
}
static void finish(Journey* j) {
    unsigned n = 0;
    for (n = 0; n < 2048; ++n) {
        RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
        check(rgn_navigation_engine_update(j->engine, &j->agent, &j->state, tick, &frame)
                  == RGN_NAVIGATION_SUCCESS,
              "C landing continuation");
        integrate(j, &frame);
        if (frame.state == RGN_NAVIGATION_ENGINE_AGENT_SUCCEEDED) {
            const double x = (double)j->state.position.x - j->arrival.x;
            const double y = (double)j->state.position.y - j->arrival.y;
            const double z = (double)j->state.position.z - j->arrival.z;
            check(sqrt(x * x + y * y + z * z) <= .1F * j->scene.scale && zero(j->state.velocity)
                      && zero(j->state.acceleration),
                  "C arrival at rest");
            return;
        }
    }
    check(0, "C post-action arrival budget exhausted");
}
/* outcome: arrival, unsupported, unknown, wrong landing, cancellation. */
static void exercise(Scene s, unsigned outcome) {
    Journey j = {0};
    RgnNavigationAction* action = NULL;
    RgnNavigationAction* polled = NULL;
    RgnNavigationActionInfo info = RGN_NAVIGATION_ACTION_INFO_INIT;
    RgnNavigationActionInfo again = RGN_NAVIGATION_ACTION_INFO_INIT;
    RgnMotionPlanActionInfo traversal = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnMotionPlanActionInfo repeated = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
    prepare(&j, s);
    action = approach(&j);
    check(rgn_navigation_action_get_info(action, &info, &traversal) == RGN_NAVIGATION_SUCCESS
              && traversal.provider_domain == RGN_NAVIGATION_DOMAIN_GROUND
              && traversal.provider_source && traversal.provider_reference
              && traversal.action == RGN_NAVIGATION_ACTION_GROUND_LINK,
          "C generated provenance");
    check(rgn_navigation_engine_capture_pending_action(j.engine, &j.agent, &polled)
                  == RGN_NAVIGATION_SUCCESS
              && rgn_navigation_action_get_info(polled, &again, &repeated) == RGN_NAVIGATION_SUCCESS
              && again.execution_id == info.execution_id
              && again.elapsed_seconds == info.elapsed_seconds,
          "C polling preserves action clock");
    rgn_navigation_action_destroy(polled);
    check(rgn_navigation_engine_complete_action(
              j.engine, &j.agent, info.execution_id, info.request_id + 1, RGN_ACTION_SUCCEEDED)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "C stale acknowledgement refused");
    if (outcome == 4) {
        check(rgn_navigation_engine_cancel(j.engine, &j.agent) == RGN_NAVIGATION_SUCCESS,
              "C cancel generated action");
    } else {
        fly(&j, info, traversal);
        /* Explicit simulated host impact; the SDK must not invent support or erase flight velocity.
         */
        j.state.velocity = j.state.acceleration = (RgnVec3){0, 0, 0};
        j.state.support = outcome == 1   ? RGN_NAVIGATION_SUPPORT_UNSUPPORTED
                          : outcome == 2 ? RGN_NAVIGATION_SUPPORT_UNKNOWN
                                         : RGN_NAVIGATION_SUPPORT_SUPPORTED;
        if (outcome == 3)
            j.state.position = traversal.takeoff;
        check(rgn_navigation_engine_complete_action(
                  j.engine, &j.agent, info.execution_id, info.request_id, RGN_ACTION_SUCCEEDED)
                  == RGN_NAVIGATION_SUCCESS,
              "C host landing acknowledgement");
        check(rgn_navigation_engine_update(j.engine, &j.agent, &j.state, tick, &frame)
                  == RGN_NAVIGATION_SUCCESS,
              "C fresh landing observation");
        if (outcome)
            check(frame.state == RGN_NAVIGATION_ENGINE_AGENT_FAILED, "C landing refusal");
        else {
            check(!frame.movement.valid, "C acknowledgement cannot spend a second movement tick");
            integrate(&j, &frame);
            finish(&j);
        }
    }
    check(rgn_navigation_engine_complete_action(
              j.engine, &j.agent, info.execution_id, info.request_id, RGN_ACTION_SUCCEEDED)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "C retired action cannot be acknowledged");
    /* Independently owned metadata remains valid after cancellation/consumption and Engine
     * destruction. */
    rgn_navigation_engine_destroy(j.engine);
    check(rgn_navigation_action_get_info(action, &again, &repeated) == RGN_NAVIGATION_SUCCESS
              && repeated.provider_reference == traversal.provider_reference,
          "C retained action lifetime");
    rgn_navigation_action_destroy(action);
}
int main(void) {
    const float scales[] = {.5F, 1.F, 2.F}, offsets[] = {-32.F, 32.F};
    unsigned outcome = 0, scale = 0, offset = 0, rotated = 0, reverse = 0;
    for (outcome = 0; outcome < 5; ++outcome)
        for (scale = 0; scale < 3; ++scale)
            for (offset = 0; offset < 2; ++offset)
                for (rotated = 0; rotated < 2; ++rotated)
                    for (reverse = 0; reverse < 2; ++reverse)
                        exercise((Scene){scales[scale], offsets[offset], rotated, reverse},
                                 outcome);
    puts("opaque_c_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 "
         "cancelled=24");
    return EXIT_SUCCESS;
}
