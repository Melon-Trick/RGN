#include <rgn/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Fail at the originating call; do not continue with an uninitialized native handle.
#define RGN_TEST_LINE_IMPL(value) #value
#define RGN_TEST_LINE(value) RGN_TEST_LINE_IMPL(value)
#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            fputs("avoidance ABI failure at line " RGN_TEST_LINE(__LINE__) "\n", stderr);          \
            return EXIT_FAILURE;                                                                   \
        }                                                                                          \
    } while (0)

int main(void) {
    RgnNativeVersionInfo version = RGN_NATIVE_VERSION_INFO_INIT;
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    RgnAvoidanceSystem* orca = NULL;
    RgnAvoidanceSystem* context = NULL;
    CHECK(rgn_native_get_version(&version) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_native_get_api(1, &api) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.orca_create && api.context_steering_create && api.avoidance_set_intent);
    if (!(version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_AVOIDANCE)) {
        CHECK(api.orca_create(NULL, &orca) == RGN_NAVIGATION_NOT_SUPPORTED && orca == NULL);
        CHECK(api.context_steering_create(NULL, &context) == RGN_NAVIGATION_NOT_SUPPORTED
              && context == NULL);
        return EXIT_SUCCESS;
    }
    RgnOrcaSettings orca_config = RGN_ORCA_SETTINGS_INIT;
    RgnContextSteeringSettings context_config = RGN_CONTEXT_STEERING_SETTINGS_INIT;
    CHECK(api.orca_create(&orca_config, &orca) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.context_steering_create(&context_config, &context) == RGN_NAVIGATION_SUCCESS);
    RgnOrcaAgentSettings agent_config = RGN_ORCA_AGENT_SETTINGS_INIT;
    RgnContextAgentSettings context_agent = RGN_CONTEXT_AGENT_SETTINGS_INIT;
    RgnVec3 position = {0, 0, 4}, forward = {1, 0, 0};
    uint64_t agent = 0, other = 0, count = 0;
    CHECK(api.orca_add_agent(orca, &position, &agent_config, &agent) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.context_steering_add_agent(context, &position, &context_agent, &other)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_get_agent_count(orca, &count) == RGN_NAVIGATION_SUCCESS && count == 1);
    RgnAvoidanceMotionIntent physical_intent = RGN_AVOIDANCE_MOTION_INTENT_INIT;
    RgnAvoidanceIntentSettings intent_policy = RGN_AVOIDANCE_INTENT_SETTINGS_INIT;
    RgnAvoidanceIntentInfo intent_info = RGN_AVOIDANCE_INTENT_INFO_INIT;
    physical_intent.agent = agent;
    CHECK(api.avoidance_step_intents != NULL);
    CHECK(api.avoidance_step_intents(orca, &physical_intent, 1, &intent_policy, &intent_info)
              == RGN_NAVIGATION_SUCCESS
          && intent_info.admission == RGN_AVOIDANCE_ADMISSION_REACTIVE
          && intent_info.reused_refusal == 0);
    physical_intent.struct_size = sizeof(RgnStructureHeader);
    CHECK(api.avoidance_step_intents(orca, &physical_intent, 1, &intent_policy, &intent_info)
          == RGN_NAVIGATION_INVALID_ARGUMENT);
    physical_intent.struct_size = sizeof(physical_intent);
    // The quota refusal must precede any read of this poison buffer.
    const RgnAvoidanceMotionIntent* inaccessible_intents =
        // NOLINTNEXTLINE(performance-no-int-to-ptr)
        (const RgnAvoidanceMotionIntent*)(uintptr_t)1;
    CHECK(api.avoidance_step_intents(orca,
                                     inaccessible_intents,
                                     intent_policy.maximum_agents + 1,
                                     &intent_policy,
                                     &intent_info)
              == RGN_NAVIGATION_SUCCESS
          && intent_info.status == RGN_AVOIDANCE_INTENT_BUDGET_EXHAUSTED
          && intent_info.admission == RGN_AVOIDANCE_ADMISSION_NONE);
    intent_policy.maximum_bytes = 1;
    CHECK(api.avoidance_step_intents(orca, inaccessible_intents, 1, &intent_policy, &intent_info)
              == RGN_NAVIGATION_SUCCESS
          && intent_info.status == RGN_AVOIDANCE_INTENT_BUDGET_EXHAUSTED);
    intent_policy = (RgnAvoidanceIntentSettings)RGN_AVOIDANCE_INTENT_SETTINGS_INIT;
    CHECK(api.avoidance_step_intents(context, &physical_intent, 1, &intent_policy, &intent_info)
              == RGN_NAVIGATION_SUCCESS
          && intent_info.status == RGN_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY
          && intent_info.admission == RGN_AVOIDANCE_ADMISSION_NONE);
    RgnCancellationToken* cancellation = NULL;
    RgnExecutionControl execution = RGN_EXECUTION_CONTROL_INIT;
    CHECK(api.cancellation_create(&cancellation) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.cancellation_cancel(cancellation) == RGN_NAVIGATION_SUCCESS);
    execution.cancellation = cancellation;
    intent_policy.execution = &execution;
    CHECK(api.avoidance_step_intents(orca, &physical_intent, 1, &intent_policy, &intent_info)
              == RGN_NAVIGATION_SUCCESS
          && intent_info.status == RGN_AVOIDANCE_INTENT_INTERRUPTED
          && intent_info.admission == RGN_AVOIDANCE_ADMISSION_NONE);
    api.cancellation_destroy(cancellation);
    CHECK(api.context_steering_set_velocity(orca, agent, &forward) == RGN_NAVIGATION_NOT_SUPPORTED);
    CHECK(api.context_steering_set_velocity(context, other, &forward) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_step(context, NULL, 0) == RGN_NAVIGATION_INVALID_ARGUMENT);
    RgnSteeringIntent intent = RGN_STEERING_INTENT_INIT;
    intent.mode = RGN_STEERING_FLEE;
    intent.target = (RgnVec3){2, 0, 4};
    CHECK(api.avoidance_set_intent(orca, agent, &intent, &forward) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_step(orca, NULL, 0) == RGN_NAVIGATION_SUCCESS);
    RgnAvoidanceAgentState state = RGN_AVOIDANCE_AGENT_STATE_INIT;
    CHECK(api.avoidance_get_agent_state(orca, agent, &state) == RGN_NAVIGATION_SUCCESS);
    CHECK(state.position.x < 0 && state.velocity.x < 0 && state.recovering == 0);
    CHECK(api.avoidance_set_position(orca, agent, &position) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_set_preferred_velocity(orca, agent, &forward) == RGN_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_set_shape(orca, agent, &agent_config.shape) == RGN_NAVIGATION_SUCCESS);
    // Unsupported operations, invalid enums/versions and stale agents must not mutate the system.
    agent_config.shape.type = 99;
    CHECK(api.avoidance_set_shape(orca, agent, &agent_config.shape)
          == RGN_NAVIGATION_INVALID_ARGUMENT);
    RgnContextPairParameters pair = RGN_CONTEXT_PAIR_PARAMETERS_INIT;
    CHECK(api.context_steering_set_pair(orca, agent, agent, &pair) == RGN_NAVIGATION_NOT_SUPPORTED);
    CHECK(api.avoidance_remove_agent(orca, agent) == RGN_NAVIGATION_SUCCESS);
    state.position.x = 999;
    CHECK(api.avoidance_get_agent_state(orca, agent, &state) == RGN_NAVIGATION_INVALID_ARGUMENT
          && state.position.x == 0);
    CHECK(api.avoidance_set_intent(orca, agent, &intent, &forward)
          == RGN_NAVIGATION_INVALID_ARGUMENT);
    CHECK(api.avoidance_get_agent_count(orca, &count) == RGN_NAVIGATION_SUCCESS && count == 0);
    api.avoidance_destroy(orca);
    api.avoidance_destroy(context);
    api.avoidance_destroy(NULL);
    orca = NULL;
    orca_config.struct_size = sizeof(RgnStructureHeader);
    CHECK(api.orca_create(&orca_config, &orca) == RGN_NAVIGATION_INVALID_ARGUMENT && orca == NULL);
    context_config.default_pair.ignore = 2;
    CHECK(api.context_steering_create(&context_config, &orca) == RGN_NAVIGATION_INVALID_ARGUMENT
          && orca == NULL);
    puts("Avoidance C ABI lifecycle, defaults, intent, validation and capability contracts passed");
    return EXIT_SUCCESS;
}
