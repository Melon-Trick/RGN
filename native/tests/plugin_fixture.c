#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <math.h>
#include <stddef.h> // IWYU pragma: keep
#include <stdint.h>
#include <stdlib.h> // IWYU pragma: keep

#define STRING_VIEW(value) {value, sizeof(value) - 1}

#if !defined(BTS_TEST_PLUGIN_FAILING) && !defined(BTS_TEST_PLUGIN_LEGACY)
static uint64_t fixture_revision = 7;
static uint64_t provider_revision(void* user_data) {
    (void)user_data;
    return fixture_revision;
}
#endif

static BtsPluginPathStatus direct_path(void* user_data, const BtsPluginPathRequest* request) {
    (void)user_data;
    if (request == NULL // NOLINT(misc-include-cleaner): C NULL macro.
        || request->writer.append == NULL)
        return BTS_PLUGIN_PATH_INVALID_REQUEST;
    if (request->control.cancelled != NULL && request->control.cancelled(request->control.context))
        return BTS_PLUGIN_PATH_CANCELLED;
    if (request->control.remaining_time_nanoseconds == 0)
        return BTS_PLUGIN_PATH_TIMED_OUT;
    if (request->volume != NULL) {
        BtsPluginInt3 start_voxel = {0, 0, 0};
        BtsPluginInt3 goal_voxel = {request->volume->dimensions.x - 1,
                                    request->volume->dimensions.y - 1,
                                    request->volume->dimensions.z - 1};
        if (request->volume->occupied(request->volume->context, start_voxel)
            || request->volume->occupied(request->volume->context, goal_voxel))
            return BTS_PLUGIN_PATH_NO_PATH;
    }
    if (request->start.x == -1.0F)
        (void)request->writer.append(request->writer.context,
                                     NULL); // Deliberately ignored rejection.
#if !defined(BTS_TEST_PLUGIN_FAILING) && !defined(BTS_TEST_PLUGIN_LEGACY)
    if (request->start.x == -3.0F)
        ++fixture_revision;
#endif
#if !defined(BTS_TEST_PLUGIN_LEGACY)
    if (request->configuration == NULL
        || request->configuration->struct_size != sizeof(BtsPluginQueryConfiguration)
        || request->configuration->path.custom_policy != NULL)
        return BTS_PLUGIN_PATH_INVALID_REQUEST;
    if (request->start.x == 1.25F) {
        const BtsNavigationPathQuery* q = &request->configuration->path;
        if (q->algorithm != BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR
            || q->heuristic != BTS_NAVIGATION_HEURISTIC_MANHATTAN || q->agent_radius != 0.125F
            || q->maximum_expanded_nodes != 1234 || q->preferred_clearance != 0.25F
            || q->clearance_weight != 3.0F || q->allow_partial != 1
            || q->smoothing_subdivisions != 2 || q->initial_direction.y != 1.0F
            || q->initial_direction.x != 0.0F || q->minimum_turning_radius != 0.75F
            || q->maximum_turn_radians_per_step != 0.5F || q->maximum_pitch_radians != 0.25F
            || q->allow_reverse != 1 || q->connectivity != 18 || q->heuristic_weight != 1.5F
            || q->fixed_traversal_cost != 2.0F || q->shortcut_path != 0
            || q->post_process_cost_tolerance != 0.125F || q->corridor_sample_spacing != 0.5F
            || q->trajectory_maximum_speed != 3.0F
            || q->trajectory_maximum_lateral_acceleration != 4.0F || q->hierarchy_enabled != 1
            || q->hierarchy_minimum_distance_voxels != 5
            || q->hierarchy_maximum_expanded_nodes != 321
            || q->vertical_movement_cost_multiplier != 2.0F || q->reverse_cost_multiplier != 3.0F
            || q->require_goal_direction != 1 || q->goal_direction.x != -1.0F
            || q->goal_direction_tolerance_radians != 0.25F || q->maximum_corridor_cells != 123
            || request->configuration->slope_weight != 0.5F
            || request->configuration->action_weight != 0.75F)
            return BTS_PLUGIN_PATH_INVALID_REQUEST;
    }
#endif
    const BtsVec3 direction = {request->goal.x - request->start.x,
                               request->goal.y - request->start.y,
                               request->goal.z - request->start.z};
    BtsPathPoint start = {request->start, direction, direction, 1.0F, 2.0F};
    BtsPathPoint goal = {request->goal, direction, direction, 1.0F, 0.0F};
    if (request->writer.append(request->writer.context, &start) != BTS_PLUGIN_SUCCESS
        || request->writer.append(request->writer.context, &goal) != BTS_PLUGIN_SUCCESS)
        return BTS_PLUGIN_PATH_INVALID_REQUEST;
    if (request->start.x == -4.0F)
        return BTS_PLUGIN_PATH_SUCCESS; // No summary: exercise host-computed overflow.
    const float dx = direction.x;
    const float dy = direction.y;
    const float dz = direction.z;
    BtsPluginPathSummary summary = {sqrtf(dx * dx + dy * dy + dz * dz), 2, 0, 1.0F};
    request->writer.set_summary(request->writer.context, &summary);
    return BTS_PLUGIN_PATH_SUCCESS;
}

#if !defined(BTS_TEST_PLUGIN_FAILING) && !defined(BTS_TEST_PLUGIN_LEGACY)
static float traversal_cost(void* user_data,
                            const BtsPluginVolumeView* volume,
                            BtsPluginInt3 from,
                            BtsPluginInt3 to) {
    (void)user_data;
    (void)volume;
    const float dx = (float)(to.x - from.x);
    const float dy = (float)(to.y - from.y);
    const float dz = (float)(to.z - from.z);
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

static int32_t allow_transition(void* user_data,
                                const BtsPluginVolumeView* volume,
                                BtsPluginInt3 from,
                                BtsPluginInt3 to) {
    (void)user_data;
    (void)from;
    return volume != NULL && !volume->occupied(volume->context, to);
}

static float transition_multiplier(void* user_data,
                                   const BtsPluginVolumeView* volume,
                                   BtsPluginInt3 from,
                                   BtsPluginInt3 to) {
    (void)user_data;
    (void)volume;
    (void)from;
    (void)to;
    return 1.0F;
}

static float heuristic(void* user_data, BtsPluginInt3 from, BtsPluginInt3 to, float voxel_size) {
    (void)user_data;
    return (float)(abs(to.x - from.x) + abs(to.y - from.y) + abs(to.z - from.z)) * voxel_size;
}

static BtsPluginStatus
geometry(void* user_data, BtsPluginTriangleVisitor visitor, void* visitor_context) {
    (void)user_data;
    if (visitor == NULL)
        return BTS_PLUGIN_INVALID_ARGUMENT;
    const BtsPluginTriangle triangle = {{1.0F, 1.0F, 1.0F}, {2.0F, 1.0F, 1.0F}, {1.0F, 2.0F, 1.0F}};
    return visitor(visitor_context, &triangle);
}

static void* action_create(void* user_data) {
    (void)user_data;
    return malloc(1);
}

static void action_destroy(void* user_data, void* instance) {
    (void)user_data;
    free(instance);
}

static int32_t
action_begin(void* user_data, void* instance, const BtsPluginActionContext* context) {
    (void)user_data;
    return instance != NULL && context != NULL;
}

static BtsPluginActionStatus action_update(void* user_data,
                                           void* instance,
                                           const BtsPluginActionContext* context,
                                           float delta_time) {
    (void)user_data;
    (void)delta_time;
    return instance != NULL && context != NULL && context->elapsed_seconds >= 0.01F
               ? BTS_PLUGIN_ACTION_SUCCEEDED
               : BTS_PLUGIN_ACTION_RUNNING;
}

static void action_cancel(void* user_data, void* instance, const BtsPluginActionContext* context) {
    (void)user_data;
    (void)instance;
    (void)context;
}

static BtsPluginStatus motion_step(void* user_data,
                                   const BtsPluginMotionState* state,
                                   const BtsPluginMotionControl* control,
                                   const BtsPluginMotionEnvironment* environment,
                                   float delta_time,
                                   BtsPluginMotionStep* output) {
    (void)user_data;
    (void)environment;
    if (state == NULL || control == NULL || output == NULL || delta_time <= 0.0F)
        return BTS_PLUGIN_INVALID_ARGUMENT;
    output->struct_size = sizeof(*output);
    output->struct_version = BTS_PLUGIN_STRUCT_VERSION_1;
    output->state = *state;
    output->linear_acceleration = (BtsVec3){control->throttle * 2.0F, 0.0F, 0.0F};
    output->angular_acceleration = (BtsVec3){0.0F, 0.0F, control->steering};
    output->state.linear_velocity.x += output->linear_acceleration.x * delta_time;
    output->state.transform.translation.x += output->state.linear_velocity.x * delta_time;
    output->traction_usage = control->throttle;
    output->rollover_risk = 0.0F;
    output->stalled = 0;
    return BTS_PLUGIN_SUCCESS;
}
#endif

static BtsPluginStatus plugin_load(const BtsPluginHostApi* host, void* plugin_data) {
    (void)plugin_data;
    if (host == NULL || host->api_major != BTS_PLUGIN_API_VERSION_MAJOR)
        return BTS_PLUGIN_INCOMPATIBLE_API;

    uint64_t extension = 0;
    BtsPluginPlannerDescriptor planner = {sizeof(BtsPluginPlannerDescriptor),
                                          BTS_PLUGIN_STRUCT_VERSION_1,
                                          STRING_VIEW("fixture.direct-planner"),
                                          NULL,
                                          direct_path,
                                          0};
    if (host->register_planner(host->context, &planner, &extension) != BTS_PLUGIN_SUCCESS)
        return BTS_PLUGIN_REGISTRATION_FAILED;

#if defined(BTS_TEST_PLUGIN_LEGACY)
    // Actual pre-1.2 memory layout, not a large new descriptor with a smaller size field.
    struct LegacyProvider {
        uint32_t struct_size, struct_version;
        BtsPluginStringView name;
        uint64_t domain;
        BtsAabb bounds;
        void* user_data;
        BtsPluginPlanPathFunction plan;
    } legacy = {sizeof(struct LegacyProvider),
                BTS_PLUGIN_STRUCT_VERSION_1,
                STRING_VIEW("fixture.legacy-provider"),
                UINT64_C(0xC001),
                {{0, 0, 0}, {8, 8, 8}},
                NULL,
                direct_path};
    return host->register_provider(
        host->context, (const BtsPluginProviderDescriptor*)&legacy, &extension);
#elif defined(BTS_TEST_PLUGIN_FAILING)
    return BTS_PLUGIN_INITIALIZATION_FAILED;
#else
    BtsPluginTraversalCostDescriptor cost = {sizeof(BtsPluginTraversalCostDescriptor),
                                             BTS_PLUGIN_STRUCT_VERSION_1,
                                             STRING_VIEW("fixture.euclidean-cost"),
                                             NULL,
                                             traversal_cost};
    BtsPluginConstraintDescriptor constraint = {sizeof(BtsPluginConstraintDescriptor),
                                                BTS_PLUGIN_STRUCT_VERSION_1,
                                                STRING_VIEW("fixture.free-only"),
                                                NULL,
                                                allow_transition,
                                                transition_multiplier};
    BtsPluginHeuristicDescriptor heuristic_descriptor = {sizeof(BtsPluginHeuristicDescriptor),
                                                         BTS_PLUGIN_STRUCT_VERSION_1,
                                                         STRING_VIEW("fixture.manhattan"),
                                                         NULL,
                                                         heuristic};
    BtsPluginProviderDescriptor provider = {sizeof(BtsPluginProviderDescriptor),
                                            BTS_PLUGIN_STRUCT_VERSION_1,
                                            STRING_VIEW("fixture.provider"),
                                            UINT64_C(0xC001),
                                            {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
                                            NULL,
                                            direct_path,
                                            BTS_QUERY_CAPABILITIES_INIT,
                                            provider_revision,
                                            NULL,
                                            0};
    provider.query_capabilities.native_algorithms = 31;
    provider.query_capabilities.supported_features =
        (uint64_t)BTS_QUERY_FEATURE_CANCELLATION | (uint64_t)BTS_QUERY_FEATURE_DEADLINE;
    provider.query_capabilities.unavailable_features = BTS_QUERY_FEATURE_GENERIC_POLICY;
    #if defined(BTS_TEST_PLUGIN_INVALID_CAPABILITIES)
    provider.query_capabilities.supported_features |= (uint64_t)BTS_QUERY_FEATURE_GENERIC_POLICY;
    #endif
    BtsPluginGeometryDescriptor geometry_descriptor = {sizeof(BtsPluginGeometryDescriptor),
                                                       BTS_PLUGIN_STRUCT_VERSION_1,
                                                       STRING_VIEW("fixture.geometry"),
                                                       NULL,
                                                       geometry};
    BtsPluginActionDescriptor action = {sizeof(BtsPluginActionDescriptor),
                                        BTS_PLUGIN_STRUCT_VERSION_1,
                                        STRING_VIEW("fixture.action"),
                                        UINT64_C(0xA001),
                                        2,
                                        NULL,
                                        action_create,
                                        action_destroy,
                                        action_begin,
                                        action_update,
                                        action_cancel};
    BtsPluginMotionModelDescriptor motion = {sizeof(BtsPluginMotionModelDescriptor),
                                             BTS_PLUGIN_STRUCT_VERSION_1,
                                             STRING_VIEW("fixture.motion"),
                                             UINT64_C(0xB001),
                                             NULL,
                                             motion_step};
    if (host->register_traversal_cost(host->context, &cost, &extension) != BTS_PLUGIN_SUCCESS
        || host->register_constraint(host->context, &constraint, &extension) != BTS_PLUGIN_SUCCESS
        || host->register_heuristic(host->context, &heuristic_descriptor, &extension)
               != BTS_PLUGIN_SUCCESS
        || host->register_provider(host->context, &provider, &extension) != BTS_PLUGIN_SUCCESS
        || host->register_geometry(host->context, &geometry_descriptor, &extension)
               != BTS_PLUGIN_SUCCESS
        || host->register_action(host->context, &action, &extension) != BTS_PLUGIN_SUCCESS
        || host->register_motion_model(host->context, &motion, &extension) != BTS_PLUGIN_SUCCESS)
        return BTS_PLUGIN_REGISTRATION_FAILED;
    return BTS_PLUGIN_SUCCESS;
#endif
}

static void plugin_unload(void* plugin_data) {
    (void)plugin_data;
}

// Loaded by symbol name from the shared library; internal linkage would break plugin discovery.
// NOLINTBEGIN(misc-use-internal-linkage)
BTS_PLUGIN_EXPORT BtsPluginStatus BTS_PLUGIN_CALL
bts_plugin_get_descriptor(BtsPluginDescriptor* descriptor) {
    if (descriptor == NULL || descriptor->struct_size < sizeof(BtsPluginDescriptor))
        return BTS_PLUGIN_INVALID_ARGUMENT;
    *descriptor = (BtsPluginDescriptor){0};
    descriptor->struct_size = sizeof(*descriptor);
    descriptor->struct_version = BTS_PLUGIN_STRUCT_VERSION_1;
#if defined(BTS_TEST_PLUGIN_INCOMPATIBLE)
    descriptor->required_api_major = BTS_PLUGIN_API_VERSION_MAJOR + 1;
#else
    descriptor->required_api_major = BTS_PLUGIN_API_VERSION_MAJOR;
#endif
    descriptor->required_api_minor =
#if defined(BTS_TEST_PLUGIN_LEGACY)
        0;
#else
        BTS_PLUGIN_API_VERSION_MINOR;
#endif
#if defined(BTS_TEST_PLUGIN_FAILING)
    descriptor->id = (BtsPluginStringView)STRING_VIEW("test.fixture-failing");
    descriptor->name = (BtsPluginStringView)STRING_VIEW("Failing fixture");
    descriptor->capabilities = BTS_PLUGIN_CAPABILITY_PLANNER;
#elif defined(BTS_TEST_PLUGIN_INCOMPATIBLE)
    descriptor->id = (BtsPluginStringView)STRING_VIEW("test.fixture-incompatible");
    descriptor->name = (BtsPluginStringView)STRING_VIEW("Incompatible fixture");
    descriptor->capabilities = 0;
#elif defined(BTS_TEST_PLUGIN_LEGACY)
        descriptor->id = (BtsPluginStringView)STRING_VIEW("test.fixture-legacy");
    descriptor->name = (BtsPluginStringView)STRING_VIEW("Legacy-compatible fixture");
    descriptor->capabilities =
        (uint64_t)BTS_PLUGIN_CAPABILITY_PLANNER | (uint64_t)BTS_PLUGIN_CAPABILITY_PROVIDER;
#else
        descriptor->id = (BtsPluginStringView)STRING_VIEW("test.fixture");
    descriptor->name = (BtsPluginStringView)STRING_VIEW("Reference fixture");
    descriptor->capabilities = (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_PLANNER
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_TRAVERSAL_COST
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_CONSTRAINT
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_HEURISTIC
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_PROVIDER
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_GEOMETRY
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_ACTION
                               | (BtsPluginCapabilityFlags)BTS_PLUGIN_CAPABILITY_MOTION_MODEL;
#endif
    descriptor->version_major = 1;
    descriptor->version_minor = 2;
    descriptor->version_patch = 3;
    descriptor->load = plugin_load;
    descriptor->unload = plugin_unload;
    return BTS_PLUGIN_SUCCESS;
}
// NOLINTEND(misc-use-internal-linkage)
