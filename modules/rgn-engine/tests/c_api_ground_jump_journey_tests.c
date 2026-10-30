#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include <rgn_test/ground_jump/c_fixture.h>

/* outcome: arrival, unsupported, unknown, wrong landing, cancellation. */
static void exercise(Scene s, unsigned outcome, unsigned variant) {
    (void)variant;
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
        flyUntil(&j, info, traversal, 32, NULL, NULL);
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
    for (unsigned outcome = 0; outcome < 5; ++outcome)
        forScenes(exercise, outcome, 0);
    puts("opaque_c_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 "
         "cancelled=24");
    return EXIT_SUCCESS;
}
