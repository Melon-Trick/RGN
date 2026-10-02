#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <math.h>
#include <stddef.h> // IWYU pragma: keep
#include <stdint.h>
#include <stdlib.h> // IWYU pragma: keep

#define STRING_VIEW(value) {value, sizeof(value) - 1}

#if !defined(RGN_TEST_PLUGIN_FAILING) && !defined(RGN_TEST_PLUGIN_LEGACY)
static uint64_t fixture_revision = 7;
static uint64_t provider_revision(void* user_data) {
    (void)user_data;
    return fixture_revision;
}
#endif

static RgnPluginPathStatus direct_path(void* user_data, const RgnPluginPathRequest* request) {
    (void)user_data;
    if (request == NULL // NOLINT(misc-include-cleaner): C NULL macro.
        || request->writer.append == NULL)
        return RGN_PLUGIN_PATH_INVALID_REQUEST;
    if (request->control.cancelled != NULL && request->control.cancelled(request->control.context))
        return RGN_PLUGIN_PATH_CANCELLED;
    if (request->control.remaining_time_nanoseconds == 0)
        return RGN_PLUGIN_PATH_TIMED_OUT;
    if (request->volume != NULL) {
        RgnPluginInt3 start_voxel = {0, 0, 0};
        RgnPluginInt3 goal_voxel = {request->volume->dimensions.x - 1,
                                    request->volume->dimensions.y - 1,
                                    request->volume->dimensions.z - 1};
        if (request->volume->occupied(request->volume->context, start_voxel)
            || request->volume->occupied(request->volume->context, goal_voxel))
            return RGN_PLUGIN_PATH_NO_PATH;
    }
    if (request->start.x == -1.0F)
        (void)request->writer.append(request->writer.context,
                                     NULL); // Deliberately ignored rejection.
#if !defined(RGN_TEST_PLUGIN_FAILING) && !defined(RGN_TEST_PLUGIN_LEGACY)
    if (request->start.x == -3.0F)
        ++fixture_revision;
#endif
#if !defined(RGN_TEST_PLUGIN_LEGACY)
    if (request->configuration == NULL
        || request->configuration->struct_size != sizeof(RgnPluginQueryConfiguration)
        || request->configuration->path.custom_policy != NULL)
        return RGN_PLUGIN_PATH_INVALID_REQUEST;
    if (request->start.x == 1.25F) {
        const RgnNavigationPathQuery* q = &request->configuration->path;
        if (q->algorithm != RGN_NAVIGATION_SEARCH_KINEMATIC_A_STAR
            || q->heuristic != RGN_NAVIGATION_HEURISTIC_MANHATTAN || q->agent_radius != 0.125F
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
            return RGN_PLUGIN_PATH_INVALID_REQUEST;
    }
#endif
    const RgnVec3 direction = {request->goal.x - request->start.x,
                               request->goal.y - request->start.y,
                               request->goal.z - request->start.z};
    RgnPathPoint start = {request->start, direction, direction, 1.0F, 2.0F};
    RgnPathPoint goal = {request->goal, direction, direction, 1.0F, 0.0F};
    if (request->writer.append(request->writer.context, &start) != RGN_PLUGIN_SUCCESS
        || request->writer.append(request->writer.context, &goal) != RGN_PLUGIN_SUCCESS)
        return RGN_PLUGIN_PATH_INVALID_REQUEST;
    if (request->start.x == -4.0F)
        return RGN_PLUGIN_PATH_SUCCESS; // No summary: exercise host-computed overflow.
    const float dx = direction.x;
    const float dy = direction.y;
    const float dz = direction.z;
    RgnPluginPathSummary summary = {sqrtf(dx * dx + dy * dy + dz * dz), 2, 0, 1.0F};
    request->writer.set_summary(request->writer.context, &summary);
    return RGN_PLUGIN_PATH_SUCCESS;
}

#if !defined(RGN_TEST_PLUGIN_FAILING) && !defined(RGN_TEST_PLUGIN_LEGACY)
static float traversal_cost(void* user_data,
                            const RgnPluginVolumeView* volume,
                            RgnPluginInt3 from,
                            RgnPluginInt3 to) {
    (void)user_data;
    (void)volume;
    const float dx = (float)(to.x - from.x);
    const float dy = (float)(to.y - from.y);
    const float dz = (float)(to.z - from.z);
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

static int32_t allow_transition(void* user_data,
                                const RgnPluginVolumeView* volume,
                                RgnPluginInt3 from,
                                RgnPluginInt3 to) {
    (void)user_data;
    (void)from;
    return volume != NULL && !volume->occupied(volume->context, to);
}

static float transition_multiplier(void* user_data,
                                   const RgnPluginVolumeView* volume,
                                   RgnPluginInt3 from,
                                   RgnPluginInt3 to) {
    (void)user_data;
    (void)volume;
    (void)from;
    (void)to;
    return 1.0F;
}

static float heuristic(void* user_data, RgnPluginInt3 from, RgnPluginInt3 to, float voxel_size) {
    (void)user_data;
    return (float)(abs(to.x - from.x) + abs(to.y - from.y) + abs(to.z - from.z)) * voxel_size;
}

static RgnPluginStatus
geometry(void* user_data, RgnPluginTriangleVisitor visitor, void* visitor_context) {
    (void)user_data;
    if (visitor == NULL)
        return RGN_PLUGIN_INVALID_ARGUMENT;
    const RgnPluginTriangle triangle = {{1.0F, 1.0F, 1.0F}, {2.0F, 1.0F, 1.0F}, {1.0F, 2.0F, 1.0F}};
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
action_begin(void* user_data, void* instance, const RgnPluginActionContext* context) {
    (void)user_data;
    return instance != NULL && context != NULL;
}

static RgnPluginActionStatus action_update(void* user_data,
                                           void* instance,
                                           const RgnPluginActionContext* context,
                                           float delta_time) {
    (void)user_data;
    (void)delta_time;
    return instance != NULL && context != NULL && context->elapsed_seconds >= 0.01F
               ? RGN_PLUGIN_ACTION_SUCCEEDED
               : RGN_PLUGIN_ACTION_RUNNING;
}

static void action_cancel(void* user_data, void* instance, const RgnPluginActionContext* context) {
    (void)user_data;
    (void)instance;
    (void)context;
}

static RgnPluginStatus motion_step(void* user_data,
                                   const RgnPluginMotionState* state,
                                   const RgnPluginMotionControl* control,
                                   const RgnPluginMotionEnvironment* environment,
                                   float delta_time,
                                   RgnPluginMotionStep* output) {
    (void)user_data;
    (void)environment;
    if (state == NULL || control == NULL || output == NULL || delta_time <= 0.0F)
        return RGN_PLUGIN_INVALID_ARGUMENT;
    output->struct_size = sizeof(*output);
    output->struct_version = RGN_PLUGIN_STRUCT_VERSION_1;
    output->state = *state;
    output->linear_acceleration = (RgnVec3){control->throttle * 2.0F, 0.0F, 0.0F};
    output->angular_acceleration = (RgnVec3){0.0F, 0.0F, control->steering};
    output->state.linear_velocity.x += output->linear_acceleration.x * delta_time;
    output->state.transform.translation.x += output->state.linear_velocity.x * delta_time;
    output->traction_usage = control->throttle;
    output->rollover_risk = 0.0F;
    output->stalled = 0;
    return RGN_PLUGIN_SUCCESS;
}
#endif

static RgnPluginStatus plugin_load(const RgnPluginHostApi* host, void* plugin_data) {
    (void)plugin_data;
    if (host == NULL || host->api_major != RGN_PLUGIN_API_VERSION_MAJOR)
        return RGN_PLUGIN_INCOMPATIBLE_API;

    uint64_t extension = 0;
    RgnPluginPlannerDescriptor planner = {sizeof(RgnPluginPlannerDescriptor),
                                          RGN_PLUGIN_STRUCT_VERSION_1,
                                          STRING_VIEW("fixture.direct-planner"),
                                          NULL,
                                          direct_path,
                                          0};
    if (host->register_planner(host->context, &planner, &extension) != RGN_PLUGIN_SUCCESS)
        return RGN_PLUGIN_REGISTRATION_FAILED;

#if defined(RGN_TEST_PLUGIN_LEGACY)
    // Actual pre-1.2 memory layout, not a large new descriptor with a smaller size field.
    struct LegacyProvider {
        uint32_t struct_size, struct_version;
        RgnPluginStringView name;
        uint64_t domain;
        RgnAabb bounds;
        void* user_data;
        RgnPluginPlanPathFunction plan;
    } legacy = {sizeof(struct LegacyProvider),
                RGN_PLUGIN_STRUCT_VERSION_1,
                STRING_VIEW("fixture.legacy-provider"),
                UINT64_C(0xC001),
                {{0, 0, 0}, {8, 8, 8}},
                NULL,
                direct_path};
    return host->register_provider(
        host->context, (const RgnPluginProviderDescriptor*)&legacy, &extension);
#elif defined(RGN_TEST_PLUGIN_FAILING)
    return RGN_PLUGIN_INITIALIZATION_FAILED;
#else
    RgnPluginTraversalCostDescriptor cost = {sizeof(RgnPluginTraversalCostDescriptor),
                                             RGN_PLUGIN_STRUCT_VERSION_1,
                                             STRING_VIEW("fixture.euclidean-cost"),
                                             NULL,
                                             traversal_cost};
    RgnPluginConstraintDescriptor constraint = {sizeof(RgnPluginConstraintDescriptor),
                                                RGN_PLUGIN_STRUCT_VERSION_1,
                                                STRING_VIEW("fixture.free-only"),
                                                NULL,
                                                allow_transition,
                                                transition_multiplier};
    RgnPluginHeuristicDescriptor heuristic_descriptor = {sizeof(RgnPluginHeuristicDescriptor),
                                                         RGN_PLUGIN_STRUCT_VERSION_1,
                                                         STRING_VIEW("fixture.manhattan"),
                                                         NULL,
                                                         heuristic};
    RgnPluginProviderDescriptor provider = {sizeof(RgnPluginProviderDescriptor),
                                            RGN_PLUGIN_STRUCT_VERSION_1,
                                            STRING_VIEW("fixture.provider"),
                                            UINT64_C(0xC001),
                                            {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
                                            NULL,
                                            direct_path,
                                            RGN_QUERY_CAPABILITIES_INIT,
                                            provider_revision,
                                            NULL,
                                            0};
    provider.query_capabilities.native_algorithms = 31;
    provider.query_capabilities.supported_features =
        (uint64_t)RGN_QUERY_FEATURE_CANCELLATION | (uint64_t)RGN_QUERY_FEATURE_DEADLINE;
    provider.query_capabilities.unavailable_features = RGN_QUERY_FEATURE_GENERIC_POLICY;
    #if defined(RGN_TEST_PLUGIN_INVALID_CAPABILITIES)
    provider.query_capabilities.supported_features |= (uint64_t)RGN_QUERY_FEATURE_GENERIC_POLICY;
    #endif
    RgnPluginGeometryDescriptor geometry_descriptor = {sizeof(RgnPluginGeometryDescriptor),
                                                       RGN_PLUGIN_STRUCT_VERSION_1,
                                                       STRING_VIEW("fixture.geometry"),
                                                       NULL,
                                                       geometry};
    RgnPluginActionDescriptor action = {sizeof(RgnPluginActionDescriptor),
                                        RGN_PLUGIN_STRUCT_VERSION_1,
                                        STRING_VIEW("fixture.action"),
                                        UINT64_C(0xA001),
                                        2,
                                        NULL,
                                        action_create,
                                        action_destroy,
                                        action_begin,
                                        action_update,
                                        action_cancel};
    RgnPluginMotionModelDescriptor motion = {sizeof(RgnPluginMotionModelDescriptor),
                                             RGN_PLUGIN_STRUCT_VERSION_1,
                                             STRING_VIEW("fixture.motion"),
                                             UINT64_C(0xB001),
                                             NULL,
                                             motion_step};
    if (host->register_traversal_cost(host->context, &cost, &extension) != RGN_PLUGIN_SUCCESS
        || host->register_constraint(host->context, &constraint, &extension) != RGN_PLUGIN_SUCCESS
        || host->register_heuristic(host->context, &heuristic_descriptor, &extension)
               != RGN_PLUGIN_SUCCESS
        || host->register_provider(host->context, &provider, &extension) != RGN_PLUGIN_SUCCESS
        || host->register_geometry(host->context, &geometry_descriptor, &extension)
               != RGN_PLUGIN_SUCCESS
        || host->register_action(host->context, &action, &extension) != RGN_PLUGIN_SUCCESS
        || host->register_motion_model(host->context, &motion, &extension) != RGN_PLUGIN_SUCCESS)
        return RGN_PLUGIN_REGISTRATION_FAILED;
    return RGN_PLUGIN_SUCCESS;
#endif
}

static void plugin_unload(void* plugin_data) {
    (void)plugin_data;
}

// Loaded by symbol name from the shared library; internal linkage would break plugin discovery.
// NOLINTBEGIN(misc-use-internal-linkage)
RGN_PLUGIN_EXPORT RgnPluginStatus RGN_PLUGIN_CALL
rgn_plugin_get_descriptor(RgnPluginDescriptor* descriptor) {
    if (descriptor == NULL || descriptor->struct_size < sizeof(RgnPluginDescriptor))
        return RGN_PLUGIN_INVALID_ARGUMENT;
    *descriptor = (RgnPluginDescriptor){0};
    descriptor->struct_size = sizeof(*descriptor);
    descriptor->struct_version = RGN_PLUGIN_STRUCT_VERSION_1;
#if defined(RGN_TEST_PLUGIN_INCOMPATIBLE)
    descriptor->required_api_major = RGN_PLUGIN_API_VERSION_MAJOR + 1;
#else
    descriptor->required_api_major = RGN_PLUGIN_API_VERSION_MAJOR;
#endif
    descriptor->required_api_minor =
#if defined(RGN_TEST_PLUGIN_LEGACY)
        0;
#else
        RGN_PLUGIN_API_VERSION_MINOR;
#endif
#if defined(RGN_TEST_PLUGIN_FAILING)
    descriptor->id = (RgnPluginStringView)STRING_VIEW("test.fixture-failing");
    descriptor->name = (RgnPluginStringView)STRING_VIEW("Failing fixture");
    descriptor->capabilities = RGN_PLUGIN_CAPABILITY_PLANNER;
#elif defined(RGN_TEST_PLUGIN_INCOMPATIBLE)
    descriptor->id = (RgnPluginStringView)STRING_VIEW("test.fixture-incompatible");
    descriptor->name = (RgnPluginStringView)STRING_VIEW("Incompatible fixture");
    descriptor->capabilities = 0;
#elif defined(RGN_TEST_PLUGIN_LEGACY)
        descriptor->id = (RgnPluginStringView)STRING_VIEW("test.fixture-legacy");
    descriptor->name = (RgnPluginStringView)STRING_VIEW("Legacy-compatible fixture");
    descriptor->capabilities =
        (uint64_t)RGN_PLUGIN_CAPABILITY_PLANNER | (uint64_t)RGN_PLUGIN_CAPABILITY_PROVIDER;
#else
        descriptor->id = (RgnPluginStringView)STRING_VIEW("test.fixture");
    descriptor->name = (RgnPluginStringView)STRING_VIEW("Reference fixture");
    descriptor->capabilities = (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_PLANNER
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_TRAVERSAL_COST
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_CONSTRAINT
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_HEURISTIC
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_PROVIDER
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_GEOMETRY
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_ACTION
                               | (RgnPluginCapabilityFlags)RGN_PLUGIN_CAPABILITY_MOTION_MODEL;
#endif
    descriptor->version_major = 1;
    descriptor->version_minor = 2;
    descriptor->version_patch = 3;
    descriptor->load = plugin_load;
    descriptor->unload = plugin_unload;
    return RGN_PLUGIN_SUCCESS;
}
// NOLINTEND(misc-use-internal-linkage)
