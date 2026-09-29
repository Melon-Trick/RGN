#include <beyond_the_stars/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Fail at the originating call; do not continue with an uninitialized native handle.
#define BTS_TEST_LINE_IMPL(value) #value
#define BTS_TEST_LINE(value) BTS_TEST_LINE_IMPL(value)
#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            fputs("avoidance ABI failure at line " BTS_TEST_LINE(__LINE__) "\n", stderr);          \
            return EXIT_FAILURE;                                                                   \
        }                                                                                          \
    } while (0)

int main(void) {
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    BtsAvoidanceSystem* orca = NULL;
    BtsAvoidanceSystem* context = NULL;
    CHECK(bts_native_get_version(&version) == BTS_NAVIGATION_SUCCESS);
    CHECK(bts_native_get_api(1, &api) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.orca_create && api.context_steering_create && api.avoidance_set_intent);
    if (!(version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_AVOIDANCE)) {
        CHECK(api.orca_create(NULL, &orca) == BTS_NAVIGATION_NOT_SUPPORTED && orca == NULL);
        CHECK(api.context_steering_create(NULL, &context) == BTS_NAVIGATION_NOT_SUPPORTED
              && context == NULL);
        return EXIT_SUCCESS;
    }
    BtsOrcaSettings orca_config = BTS_ORCA_SETTINGS_INIT;
    BtsContextSteeringSettings context_config = BTS_CONTEXT_STEERING_SETTINGS_INIT;
    CHECK(api.orca_create(&orca_config, &orca) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.context_steering_create(&context_config, &context) == BTS_NAVIGATION_SUCCESS);
    BtsOrcaAgentSettings agent_config = BTS_ORCA_AGENT_SETTINGS_INIT;
    BtsContextAgentSettings context_agent = BTS_CONTEXT_AGENT_SETTINGS_INIT;
    BtsVec3 position = {0, 0, 4}, forward = {1, 0, 0};
    uint64_t agent = 0, other = 0, count = 0;
    CHECK(api.orca_add_agent(orca, &position, &agent_config, &agent) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.context_steering_add_agent(context, &position, &context_agent, &other)
          == BTS_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_get_agent_count(orca, &count) == BTS_NAVIGATION_SUCCESS && count == 1);
    BtsAvoidanceMotionIntent physical_intent = BTS_AVOIDANCE_MOTION_INTENT_INIT;
    BtsAvoidanceIntentSettings intent_policy = BTS_AVOIDANCE_INTENT_SETTINGS_INIT;
    BtsAvoidanceIntentInfo intent_info = BTS_AVOIDANCE_INTENT_INFO_INIT;
    physical_intent.agent = agent;
    CHECK(api.avoidance_step_intents != NULL);
    CHECK(api.avoidance_step_intents(orca, &physical_intent, 1, &intent_policy, &intent_info)
              == BTS_NAVIGATION_SUCCESS
          && intent_info.admission == BTS_AVOIDANCE_ADMISSION_REACTIVE
          && intent_info.reused_refusal == 0);
    physical_intent.struct_size = sizeof(BtsStructureHeader);
    CHECK(api.avoidance_step_intents(orca, &physical_intent, 1, &intent_policy, &intent_info)
          == BTS_NAVIGATION_INVALID_ARGUMENT);
    physical_intent.struct_size = sizeof(physical_intent);
    // The quota refusal must precede any read of this poison buffer.
    const BtsAvoidanceMotionIntent* inaccessible_intents =
        // NOLINTNEXTLINE(performance-no-int-to-ptr)
        (const BtsAvoidanceMotionIntent*)(uintptr_t)1;
    CHECK(api.avoidance_step_intents(orca,
                                     inaccessible_intents,
                                     intent_policy.maximum_agents + 1,
                                     &intent_policy,
                                     &intent_info)
              == BTS_NAVIGATION_SUCCESS
          && intent_info.status == BTS_AVOIDANCE_INTENT_BUDGET_EXHAUSTED
          && intent_info.admission == BTS_AVOIDANCE_ADMISSION_NONE);
    intent_policy.maximum_bytes = 1;
    CHECK(api.avoidance_step_intents(orca, inaccessible_intents, 1, &intent_policy, &intent_info)
              == BTS_NAVIGATION_SUCCESS
          && intent_info.status == BTS_AVOIDANCE_INTENT_BUDGET_EXHAUSTED);
    intent_policy = (BtsAvoidanceIntentSettings)BTS_AVOIDANCE_INTENT_SETTINGS_INIT;
    CHECK(api.avoidance_step_intents(context, &physical_intent, 1, &intent_policy, &intent_info)
              == BTS_NAVIGATION_SUCCESS
          && intent_info.status == BTS_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY
          && intent_info.admission == BTS_AVOIDANCE_ADMISSION_NONE);
    BtsCancellationToken* cancellation = NULL;
    BtsExecutionControl execution = BTS_EXECUTION_CONTROL_INIT;
    CHECK(api.cancellation_create(&cancellation) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.cancellation_cancel(cancellation) == BTS_NAVIGATION_SUCCESS);
    execution.cancellation = cancellation;
    intent_policy.execution = &execution;
    CHECK(api.avoidance_step_intents(orca, &physical_intent, 1, &intent_policy, &intent_info)
              == BTS_NAVIGATION_SUCCESS
          && intent_info.status == BTS_AVOIDANCE_INTENT_INTERRUPTED
          && intent_info.admission == BTS_AVOIDANCE_ADMISSION_NONE);
    api.cancellation_destroy(cancellation);
    CHECK(api.context_steering_set_velocity(orca, agent, &forward) == BTS_NAVIGATION_NOT_SUPPORTED);
    CHECK(api.context_steering_set_velocity(context, other, &forward) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_step(context, NULL, 0) == BTS_NAVIGATION_INVALID_ARGUMENT);
    BtsSteeringIntent intent = BTS_STEERING_INTENT_INIT;
    intent.mode = BTS_STEERING_FLEE;
    intent.target = (BtsVec3){2, 0, 4};
    CHECK(api.avoidance_set_intent(orca, agent, &intent, &forward) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_step(orca, NULL, 0) == BTS_NAVIGATION_SUCCESS);
    BtsAvoidanceAgentState state = BTS_AVOIDANCE_AGENT_STATE_INIT;
    CHECK(api.avoidance_get_agent_state(orca, agent, &state) == BTS_NAVIGATION_SUCCESS);
    CHECK(state.position.x < 0 && state.velocity.x < 0 && state.recovering == 0);
    CHECK(api.avoidance_set_position(orca, agent, &position) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_set_preferred_velocity(orca, agent, &forward) == BTS_NAVIGATION_SUCCESS);
    CHECK(api.avoidance_set_shape(orca, agent, &agent_config.shape) == BTS_NAVIGATION_SUCCESS);
    // Unsupported operations, invalid enums/versions and stale agents must not mutate the system.
    agent_config.shape.type = 99;
    CHECK(api.avoidance_set_shape(orca, agent, &agent_config.shape)
          == BTS_NAVIGATION_INVALID_ARGUMENT);
    BtsContextPairParameters pair = BTS_CONTEXT_PAIR_PARAMETERS_INIT;
    CHECK(api.context_steering_set_pair(orca, agent, agent, &pair) == BTS_NAVIGATION_NOT_SUPPORTED);
    CHECK(api.avoidance_remove_agent(orca, agent) == BTS_NAVIGATION_SUCCESS);
    state.position.x = 999;
    CHECK(api.avoidance_get_agent_state(orca, agent, &state) == BTS_NAVIGATION_INVALID_ARGUMENT
          && state.position.x == 0);
    CHECK(api.avoidance_set_intent(orca, agent, &intent, &forward)
          == BTS_NAVIGATION_INVALID_ARGUMENT);
    CHECK(api.avoidance_get_agent_count(orca, &count) == BTS_NAVIGATION_SUCCESS && count == 0);
    api.avoidance_destroy(orca);
    api.avoidance_destroy(context);
    api.avoidance_destroy(NULL);
    orca = NULL;
    orca_config.struct_size = sizeof(BtsStructureHeader);
    CHECK(api.orca_create(&orca_config, &orca) == BTS_NAVIGATION_INVALID_ARGUMENT && orca == NULL);
    context_config.default_pair.ignore = 2;
    CHECK(api.context_steering_create(&context_config, &orca) == BTS_NAVIGATION_INVALID_ARGUMENT
          && orca == NULL);
    puts("Avoidance C ABI lifecycle, defaults, intent, validation and capability contracts passed");
    return EXIT_SUCCESS;
}
