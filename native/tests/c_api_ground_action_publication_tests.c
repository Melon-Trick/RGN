#include <rgn/native_api.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <rgn_test/ground_jump/c_fixture.h>

typedef enum Change {
    rejected,
    midFlight,
    afterAck,
    wrongFloor,
    lostSupport
} Change;
typedef enum Terminal {
    unknownSupport,
    unsupportedSupport,
    badFloor,
    cancelled,
    failed
} Terminal;

static int samePoint(RgnVec3 a, RgnVec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
static void
pendingInfo(Journey* j, RgnNavigationActionInfo* info, RgnMotionPlanActionInfo* action) {
    RgnNavigationAction* pending = NULL;
    check(rgn_navigation_engine_capture_pending_action(j->engine, &j->agent, &pending)
              == RGN_NAVIGATION_SUCCESS,
          "C running action capture");
    check(rgn_navigation_action_get_info(pending, info, action) == RGN_NAVIGATION_SUCCESS,
          "C running action metadata");
    rgn_navigation_action_destroy(pending);
}
static void republish(Journey* j, int accepted) {
    RgnNavigationActionInfo before = RGN_NAVIGATION_ACTION_INFO_INIT;
    RgnNavigationActionInfo after = RGN_NAVIGATION_ACTION_INFO_INIT;
    RgnMotionPlanActionInfo old = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnMotionPlanActionInfo next = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnNavigationEngineRegionInfo output = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnGroundNavigationSettings settings;
    RgnTriangle triangles[4];
    const RgnAabb bounds = boundsFor(j->scene);
    pendingInfo(j, &before, &old);
    groundInput(j->scene, triangles, &settings);
    /* Public quota refusal also reaches native construction through Java's validated config. */
    if (!accepted)
        settings.maximum_triangles = 1;
    check(rgn_navigation_engine_replace_ground(
              j->engine, &j->region, triangles, 4, &bounds, &settings, &output)
              == (accepted ? RGN_NAVIGATION_SUCCESS : RGN_NAVIGATION_BUDGET_EXCEEDED),
          "C typed Ground replacement result");
    if (accepted)
        check(output.handle.index == j->region.index
                  && output.handle.generation == j->region.generation,
              "C replacement preserves region identity");
    pendingInfo(j, &after, &next);
    check(after.execution_id == before.execution_id && after.request_id == before.request_id
              && after.elapsed_seconds == before.elapsed_seconds
              && samePoint(old.takeoff, next.takeoff) && samePoint(old.landing, next.landing)
              && old.provider_source == next.provider_source
              && old.provider_reference == next.provider_reference,
          "C publication cannot renew, retarget or advance the action");
}
static void notify(Journey* j) {
    const RgnAabb bounds = boundsFor(j->scene);
    check(rgn_navigation_engine_notify_changed(j->engine, &bounds) == RGN_NAVIGATION_SUCCESS,
          "C world-change notification");
}
static RgnNavigationEngineFrame observe(Journey* j, int statusOnly) {
    RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
    check((statusOnly ? rgn_navigation_engine_get_status(j->engine, &j->agent, &frame)
                      : rgn_navigation_engine_update(j->engine, &j->agent, &j->state, tick, &frame))
              == RGN_NAVIGATION_SUCCESS,
          "C terminal observation transport");
    return frame;
}
static void
acknowledge(Journey* j, RgnNavigationActionInfo info, RgnNavigationActionOutcome outcome) {
    check(rgn_navigation_engine_complete_action(
              j->engine, &j->agent, info.execution_id, info.request_id, outcome)
              == RGN_NAVIGATION_SUCCESS,
          "C explicit host acknowledgement");
}
static void consumed(Journey* j, RgnNavigationActionInfo info) {
    RgnNavigationAction* pending = NULL;
    check(rgn_navigation_engine_capture_pending_action(j->engine, &j->agent, &pending)
                  == RGN_NAVIGATION_NOT_READY
              && pending == NULL
              && rgn_navigation_engine_complete_action(
                     j->engine, &j->agent, info.execution_id, info.request_id, RGN_ACTION_SUCCEEDED)
                     == RGN_NAVIGATION_INVALID_ARGUMENT,
          "C action consumed exactly once");
}
static void impact(Journey* j, RgnMotionPlanActionInfo action, int wrong, uint32_t support) {
    /* This is an explicit host collision response, never a native instantaneous stop. */
    j->state.velocity = j->state.acceleration = (RgnVec3){0, 0, 0};
    j->state.support = support;
    if (wrong)
        j->state.position = action.takeoff;
}
static void publicationFrame(Journey* j, unsigned frame, void* context) {
    const Change change = *(const Change*)context;
    if (frame == 16 && change != afterAck)
        republish(j, change != rejected);
}
static void retainedDeparture(RgnMotionPlan* oldPlan, RgnMotionPlanActionInfo expected) {
    RgnMotionPlanActionInfo actual = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    check(rgn_motion_plan_get_departure(oldPlan, 0, &actual) == RGN_NAVIGATION_SUCCESS
              && actual.provider_source == expected.provider_source
              && actual.provider_reference == expected.provider_reference
              && samePoint(actual.takeoff, expected.takeoff)
              && samePoint(actual.landing, expected.landing),
          "C independently captured old plan metadata survives replacement");
}
static void publicationResult(Journey* j, RgnNavigationActionInfo info, Change change) {
    const RgnNavigationEngineFrame frame = observe(j, 0);
    check(!frame.movement.valid && frame.request_id == info.request_id,
          "C acknowledgement spends no second movement tick or request");
    consumed(j, info);
    if (change == rejected) {
        check(frame.state == RGN_NAVIGATION_ENGINE_AGENT_MOVING,
              "C rejected build retains old route");
        finish(j);
    } else if (change == wrongFloor || change == lostSupport) {
        const RgnNavigationEngineFrame status = observe(j, 1), next = observe(j, 0);
        check(frame.state == RGN_NAVIGATION_ENGINE_AGENT_FAILED
                  && frame.path_status == RGN_NAVIGATION_NO_PATH && status.state == frame.state
                  && status.path_status == frame.path_status
                  && status.request_id == frame.request_id && !status.movement.valid
                  && next.state == frame.state && next.path_status == frame.path_status
                  && next.request_id == frame.request_id && !next.movement.valid,
              "C physical refusal precedes stale recovery and forbids implicit retry");
    } else
        check(frame.state == RGN_NAVIGATION_ENGINE_AGENT_AWAITING_PATH
                  /* Existing ABI maps staleVolume to NO_PATH; state retains awaitingPath. */
                  && frame.path_status == RGN_NAVIGATION_NO_PATH,
              "C valid stale landing awaits replanning without new movement");
}
static void publication(Scene scene, unsigned outcome, unsigned variant) {
    Journey j = {0};
    Change change = (Change)outcome;
    RgnNavigationActionInfo info = RGN_NAVIGATION_ACTION_INFO_INIT;
    RgnMotionPlanActionInfo action = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnMotionPlan* oldPlan = NULL;
    RgnNavigationAction* pending = NULL;
    prepare(&j, scene);
    pending = approach(&j);
    check(rgn_navigation_action_get_info(pending, &info, &action) == RGN_NAVIGATION_SUCCESS,
          "C publication action metadata");
    check(rgn_navigation_engine_get_motion_plan(j.engine, &j.agent, &oldPlan)
              == RGN_NAVIGATION_SUCCESS,
          "C independent old plan capture");
    retainedDeparture(oldPlan, action);
    flyUntil(&j, info, action, 32, publicationFrame, (void*)&change);
    retainedDeparture(oldPlan, action);
    impact(&j,
           action,
           change == wrongFloor,
           change == lostSupport
               ? (variant ? RGN_NAVIGATION_SUPPORT_UNSUPPORTED : RGN_NAVIGATION_SUPPORT_UNKNOWN)
               : RGN_NAVIGATION_SUPPORT_SUPPORTED);
    acknowledge(&j, info, RGN_ACTION_SUCCEEDED);
    if (change == afterAck)
        republish(&j, 1);
    publicationResult(&j, info, change);
    rgn_navigation_engine_destroy(j.engine);
    retainedDeparture(oldPlan, action);
    rgn_motion_plan_destroy(oldPlan);
    rgn_navigation_action_destroy(pending);
}
static void terminalFrame(Journey* j, unsigned frame, void* context) {
    if (*(const unsigned*)context && frame == 8) {
        republish(j, 1);
        notify(j);
    }
}
static void
terminalResult(RgnNavigationEngineFrame frame, RgnNavigationActionInfo info, Terminal outcome) {
    check(frame.state
                  == (outcome == cancelled ? RGN_NAVIGATION_ENGINE_AGENT_CANCELLED
                                           : RGN_NAVIGATION_ENGINE_AGENT_FAILED)
              && frame.path_status
                     == (outcome == cancelled ? RGN_NAVIGATION_SUCCESS : RGN_NAVIGATION_NO_PATH)
              && frame.request_id == info.request_id && !frame.movement.valid,
          "C terminal refusal preserves state, cause and request without actuation");
}
static void terminalObservation(Journey* j, RgnNavigationActionInfo info, Terminal outcome) {
    RgnNavigationEngineRuntimeStats before = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    RgnNavigationEngineRuntimeStats after = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    const RgnMovementState observed = j->state;
    terminalResult(observe(j, 1), info, outcome);
    check(rgn_navigation_engine_get_runtime_stats(j->engine, &before) == RGN_NAVIGATION_SUCCESS,
          "C statistics before observation");
    terminalResult(observe(j, 0), info, outcome);
    check(rgn_navigation_engine_get_runtime_stats(j->engine, &after) == RGN_NAVIGATION_SUCCESS
              && before.automatic_repaths == after.automatic_repaths
              && before.submitted_jobs == after.submitted_jobs
              && samePoint(observed.position, j->state.position)
              && samePoint(observed.velocity, j->state.velocity)
              && samePoint(observed.acceleration, j->state.acceleration),
          "C terminal tick neither schedules work nor modifies host physical state");
}
static void terminal(Scene scene, unsigned outcomeIndex, unsigned before) {
    Journey j = {0};
    const Terminal outcome = (Terminal)outcomeIndex;
    const int inFlight = outcome == cancelled || outcome == failed;
    RgnNavigationActionInfo info = RGN_NAVIGATION_ACTION_INFO_INIT;
    RgnMotionPlanActionInfo action = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnNavigationEngineStartInfo start = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    RgnNavigationAction* pending = NULL;
    prepare(&j, scene);
    pending = approach(&j);
    check(rgn_navigation_action_get_info(pending, &info, &action) == RGN_NAVIGATION_SUCCESS,
          "C terminal action metadata");
    flyUntil(&j, info, action, inFlight ? 16 : 32, terminalFrame, &before);
    if (!inFlight)
        impact(&j,
               action,
               outcome == badFloor,
               outcome == unknownSupport       ? RGN_NAVIGATION_SUPPORT_UNKNOWN
               : outcome == unsupportedSupport ? RGN_NAVIGATION_SUPPORT_UNSUPPORTED
                                               : RGN_NAVIGATION_SUPPORT_SUPPORTED);
    /* Public C outcomes are exactly success=0/failure=1; no host interruption identity exists. */
    check(rgn_navigation_engine_complete_action(
              j.engine, &j.agent, info.execution_id, info.request_id, 2)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "C out-of-contract host outcome is refused");
    if (outcome == cancelled)
        check(rgn_navigation_engine_cancel(j.engine, &j.agent) == RGN_NAVIGATION_SUCCESS,
              "C cancellation without fabricated stop");
    else
        acknowledge(&j, info, outcome == failed ? RGN_ACTION_FAILED : RGN_ACTION_SUCCEEDED);
    terminalResult(observe(&j, 0), info, outcome);
    consumed(&j, info);
    terminalObservation(&j, info, outcome);
    notify(&j);
    terminalObservation(&j, info, outcome);
    {
        const RgnNavigationStatus result =
            rgn_navigation_engine_navigate(j.engine, &j.agent, &j.state.position, &j.goal, &start);
        check((result == RGN_NAVIGATION_SUCCESS || result == RGN_NAVIGATION_NO_PATH)
                  && start.request_id != 0 && start.request_id != info.request_id,
              "C explicit new attempt gets a new identity, not a feasibility promise");
    }
    rgn_navigation_action_destroy(pending);
    rgn_navigation_engine_destroy(j.engine);
}
int main(int argc, char** argv) {
    const int terminalMode = argc == 2 && strcmp(argv[1], "--terminal-notifications") == 0;
    check(argc == 1 || terminalMode, "C unknown composed journey flag");
    for (unsigned outcome = 0; outcome < 5; ++outcome)
        for (unsigned variant = 0; variant < (terminalMode || outcome == lostSupport ? 2U : 1U);
             ++variant)
            forScenes(terminalMode ? terminal : publication, outcome, variant);
    puts(terminalMode ? "c_terminal_unknown=48 unsupported=48 wrong_floor=48 cancelled=48 failed=48"
                      : "c_publication_rejected_arrivals=24 mid_flight=24 after_ack=24 "
                        "wrong_floor=24 lost_support=48");
    return EXIT_SUCCESS;
}
