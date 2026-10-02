#pragma once

/**
 * @file
 * @brief Stable C ABI implemented by native RGN navigation plugins.
 *
 * Plugins export a `rgn_navigation_plugin_descriptor` entry point compatible with
 * RgnPluginGetDescriptorFunction. Every extensible structure must be initialized with its matching
 * `RGN_PLUGIN_*_INIT` macro. String views and callback inputs are borrowed for the duration of the
 * call unless a descriptor explicitly states otherwise; plugin-owned callback state must remain
 * valid until unload. Callbacks must not throw across this ABI.
 *
 * @defgroup plugin_c_api Native plugin C API
 * @brief Planner, policy, provider, geometry, action and motion-model extension contract.
 * @{
 */

#include <rgn/native_api.h>

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
    #define RGN_PLUGIN_EXPORT __declspec(dllexport)
    #define RGN_PLUGIN_CALL __cdecl
#else
    #define RGN_PLUGIN_EXPORT __attribute__((visibility("default")))
    #define RGN_PLUGIN_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum {
    RGN_PLUGIN_API_VERSION_MAJOR = 1,
    RGN_PLUGIN_API_VERSION_MINOR = 4,
    RGN_PLUGIN_API_VERSION_PATCH = 0,
    RGN_PLUGIN_STRUCT_VERSION_1 = 1
};

typedef int32_t RgnPluginStatus;
enum {
    RGN_PLUGIN_SUCCESS = 0,
    RGN_PLUGIN_INVALID_ARGUMENT = 1,
    RGN_PLUGIN_INCOMPATIBLE_API = 2,
    RGN_PLUGIN_REGISTRATION_FAILED = 3,
    RGN_PLUGIN_INITIALIZATION_FAILED = 4,
    RGN_PLUGIN_INTERNAL_ERROR = 5
};

typedef uint64_t RgnPluginCapabilityFlags;
enum {
    RGN_PLUGIN_CAPABILITY_PLANNER = UINT64_C(1) << 0U,
    RGN_PLUGIN_CAPABILITY_TRAVERSAL_COST = UINT64_C(1) << 1U,
    RGN_PLUGIN_CAPABILITY_CONSTRAINT = UINT64_C(1) << 2U,
    RGN_PLUGIN_CAPABILITY_HEURISTIC = UINT64_C(1) << 3U,
    RGN_PLUGIN_CAPABILITY_PROVIDER = UINT64_C(1) << 4U,
    RGN_PLUGIN_CAPABILITY_GEOMETRY = UINT64_C(1) << 5U,
    RGN_PLUGIN_CAPABILITY_ACTION = UINT64_C(1) << 6U,
    RGN_PLUGIN_CAPABILITY_MOTION_MODEL = UINT64_C(1) << 7U
};

/** Borrowed byte string; data need not be null terminated. */
typedef struct RgnPluginStringView {
    const char* data;
    size_t size;
} RgnPluginStringView;

typedef struct RgnPluginInt3 {
    int32_t x;
    int32_t y;
    int32_t z;
} RgnPluginInt3;

typedef struct RgnPluginTriangle {
    RgnVec3 a;
    RgnVec3 b;
    RgnVec3 c;
} RgnPluginTriangle;

typedef uint32_t RgnPluginPathStatus;
enum {
    RGN_PLUGIN_PATH_SUCCESS = 0,
    RGN_PLUGIN_PATH_PARTIAL = 1,
    RGN_PLUGIN_PATH_NO_PATH = 2,
    RGN_PLUGIN_PATH_INVALID_REQUEST = 3,
    RGN_PLUGIN_PATH_BUDGET_EXCEEDED = 4,
    RGN_PLUGIN_PATH_CANCELLED = 5,
    RGN_PLUGIN_PATH_TIMED_OUT = 6
};

typedef struct RgnPluginQueryOptions {
    uint32_t struct_size;
    uint32_t struct_version;
    float agent_radius;
    float preferred_clearance;
    float clearance_weight;
    uint64_t maximum_expanded_nodes;
    int32_t connectivity;
    uint32_t allow_partial;
} RgnPluginQueryOptions;

/** Borrowed, read-only volume callback table valid only during the enclosing plugin call. */
typedef struct RgnPluginVolumeView {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    RgnAabb bounds;
    RgnPluginInt3 dimensions;
    float voxel_size;
    uint64_t revision;
    int32_t(RGN_PLUGIN_CALL* contains)(void* context, RgnPluginInt3 coordinate);
    int32_t(RGN_PLUGIN_CALL* occupied)(void* context, RgnPluginInt3 coordinate);
    float(RGN_PLUGIN_CALL* clearance)(void* context,
                                      RgnPluginInt3 coordinate,
                                      float maximum_distance);
    RgnVec3(RGN_PLUGIN_CALL* voxel_center)(void* context, RgnPluginInt3 coordinate);
} RgnPluginVolumeView;

typedef struct RgnPluginPathSummary {
    float cost;
    uint64_t expanded_nodes;
    uint64_t line_of_sight_checks;
    float minimum_clearance;
} RgnPluginPathSummary;

/** Host-owned append-only result writer supplied to planner/provider callbacks. */
typedef struct RgnPluginPathWriter {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    RgnPluginStatus(RGN_PLUGIN_CALL* append)(void* context, const RgnPathPoint* point);
    void(RGN_PLUGIN_CALL* set_summary)(void* context, const RgnPluginPathSummary* summary);
} RgnPluginPathWriter;

/** Cooperative cancellation and remaining-runtime budget for a planner callback. */
typedef struct RgnPluginQueryControl {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    int32_t(RGN_PLUGIN_CALL* cancelled)(void* context);
    uint64_t remaining_time_nanoseconds;
} RgnPluginQueryControl;

/** API 1.2: complete value policy plus attached execution/policy feature identities.
 * All
 * pointers are borrowed for the enclosing call. path.custom_policy is always null: native
 * policy
 * owners cannot be forged as C handles. attached_features identifies those owners;
 * plugins must
 * reject features they cannot execute. Cancellation/deadline use request.control.
 *
 * maximum_inter_volume_gap is zero: inter-provider orchestration is outside a local query.
 */
typedef struct RgnPluginQueryConfiguration {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationPathQuery path;
    float slope_weight;
    float action_weight;
    uint64_t attached_features;
} RgnPluginQueryConfiguration;

/** Complete borrowed context for one plugin path-planning invocation. */
/** Borrowed policy/observer invocation services. A failed invocation invalidates the query
 * even if the algorithm ignores its status. Check available_features before optional use. */
typedef struct RgnPluginQueryServices {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    uint64_t available_features;
    RgnPluginStatus(RGN_PLUGIN_CALL* evaluate_policy)(void*, const RgnQueryPolicyContext*, float*);
    RgnPluginStatus(RGN_PLUGIN_CALL* evaluate_voxel)(void*,
                                                     uint32_t operation,
                                                     RgnPluginInt3 from,
                                                     RgnPluginInt3 to,
                                                     float default_value,
                                                     float* output);
    RgnPluginStatus(RGN_PLUGIN_CALL* expanded)(void*, RgnPluginInt3 coordinate, float cost);
} RgnPluginQueryServices;
/** Voxel operations 0..2 match RGN_QUERY_POLICY_*; multiplier is the legacy filter weight. */
enum {
    RGN_PLUGIN_VOXEL_COST_MULTIPLIER = 3
};
/** Declaring these bits promises that the algorithm invokes the attached services as needed. */
#define RGN_PLUGIN_QUERY_SERVICE_FEATURES                                                          \
    (UINT64_C(0) | RGN_QUERY_FEATURE_GENERIC_POLICY | RGN_QUERY_FEATURE_HEURISTIC_CALLBACK         \
     | RGN_QUERY_FEATURE_TRAVERSAL_COST_CALLBACK | RGN_QUERY_FEATURE_FILTER_CALLBACK               \
     | RGN_QUERY_FEATURE_OBSERVATION)

typedef struct RgnPluginPathRequest {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 start;
    RgnVec3 goal;
    RgnPluginQueryOptions options;
    RgnPluginQueryControl control;
    const RgnPluginVolumeView* volume;
    RgnPluginPathWriter writer;
    /** API 1.2 tail. Check struct_size before reading when supporting older hosts. */
    const RgnPluginQueryConfiguration* configuration;
    /** API 1.4 tail; valid only during this synchronous callback. */
    const RgnPluginQueryServices* services;
} RgnPluginPathRequest;

typedef RgnPluginPathStatus(RGN_PLUGIN_CALL* RgnPluginPlanPathFunction)(
    void* user_data, const RgnPluginPathRequest* request);

typedef struct RgnPluginPlannerDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    void* user_data;
    RgnPluginPlanPathFunction plan;
    /** API 1.4 tail: supported attached services, using RGN_QUERY_FEATURE_* bits. */
    uint64_t query_services;
} RgnPluginPlannerDescriptor;

typedef float(RGN_PLUGIN_CALL* RgnPluginTraversalCostFunction)(void* user_data,
                                                               const RgnPluginVolumeView* volume,
                                                               RgnPluginInt3 from,
                                                               RgnPluginInt3 to);

typedef struct RgnPluginTraversalCostDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    void* user_data;
    RgnPluginTraversalCostFunction cost;
} RgnPluginTraversalCostDescriptor;

typedef int32_t(RGN_PLUGIN_CALL* RgnPluginConstraintAllowFunction)(
    void* user_data, const RgnPluginVolumeView* volume, RgnPluginInt3 from, RgnPluginInt3 to);
typedef float(RGN_PLUGIN_CALL* RgnPluginConstraintMultiplierFunction)(
    void* user_data, const RgnPluginVolumeView* volume, RgnPluginInt3 from, RgnPluginInt3 to);

typedef struct RgnPluginConstraintDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    void* user_data;
    RgnPluginConstraintAllowFunction allow;
    RgnPluginConstraintMultiplierFunction cost_multiplier;
} RgnPluginConstraintDescriptor;

typedef float(RGN_PLUGIN_CALL* RgnPluginHeuristicFunction)(void* user_data,
                                                           RgnPluginInt3 from,
                                                           RgnPluginInt3 to,
                                                           float voxel_size);

typedef struct RgnPluginHeuristicDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    void* user_data;
    RgnPluginHeuristicFunction estimate;
} RgnPluginHeuristicDescriptor;

typedef struct RgnPluginProviderDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    uint64_t domain;
    RgnAabb bounds;
    void* user_data;
    RgnPluginPlanPathFunction plan;
    /** API 1.2 tail. Zero header preserves unknown legacy capabilities. Values are copied. */
    RgnQueryCapabilities query_capabilities;
    /** Optional monotonically changing snapshot revision; zero means unknown. Must not throw. */
    uint64_t(RGN_PLUGIN_CALL* revision)(void* user_data);
    /** API 1.3: checked revision, preferred to revision when present. */
    RgnPluginStatus(RGN_PLUGIN_CALL* checked_revision)(void* user_data, uint64_t* revision);
    /** API 1.4 tail: supported attached services. */
    uint64_t query_services;
} RgnPluginProviderDescriptor;

typedef RgnPluginStatus(RGN_PLUGIN_CALL* RgnPluginTriangleVisitor)(
    void* context, const RgnPluginTriangle* triangle);
typedef RgnPluginStatus(RGN_PLUGIN_CALL* RgnPluginGeometryEnumerateFunction)(
    void* user_data, RgnPluginTriangleVisitor visitor, void* visitor_context);

typedef struct RgnPluginGeometryDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    void* user_data;
    RgnPluginGeometryEnumerateFunction enumerate;
} RgnPluginGeometryDescriptor;

typedef uint32_t RgnPluginActionStatus;
enum {
    RGN_PLUGIN_ACTION_RUNNING = 0,
    RGN_PLUGIN_ACTION_SUCCEEDED = 1,
    RGN_PLUGIN_ACTION_FAILED = 2,
    RGN_PLUGIN_ACTION_CANCELLED = 3
};

typedef struct RgnPluginActionContext {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t execution;
    uint64_t request;
    uint64_t transition;
    uint64_t from_provider;
    uint64_t to_provider;
    uint64_t action;
    uint64_t path_point_index;
    uint64_t user_data;
    RgnVec3 agent_position;
    float elapsed_seconds;
} RgnPluginActionContext;

typedef void*(RGN_PLUGIN_CALL* RgnPluginActionCreateFunction)(void* user_data);
typedef void(RGN_PLUGIN_CALL* RgnPluginActionDestroyFunction)(void* user_data, void* instance);
typedef int32_t(RGN_PLUGIN_CALL* RgnPluginActionBeginFunction)(
    void* user_data, void* instance, const RgnPluginActionContext* context);
typedef RgnPluginActionStatus(RGN_PLUGIN_CALL* RgnPluginActionUpdateFunction)(
    void* user_data, void* instance, const RgnPluginActionContext* context, float delta_time);
typedef void(RGN_PLUGIN_CALL* RgnPluginActionCancelFunction)(void* user_data,
                                                             void* instance,
                                                             const RgnPluginActionContext* context);

typedef struct RgnPluginActionDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    uint64_t action;
    uint64_t capacity;
    void* user_data;
    RgnPluginActionCreateFunction create;
    RgnPluginActionDestroyFunction destroy;
    RgnPluginActionBeginFunction begin;
    RgnPluginActionUpdateFunction update;
    RgnPluginActionCancelFunction cancel;
} RgnPluginActionDescriptor;

typedef RgnPluginStatus(RGN_PLUGIN_CALL* RgnPluginMotionStepFunction)(
    void* user_data,
    const RgnPluginMotionState* state,
    const RgnPluginMotionControl* control,
    const RgnPluginMotionEnvironment* environment,
    float delta_time,
    RgnPluginMotionStep* output);

typedef struct RgnPluginMotionModelDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginStringView name;
    uint64_t model;
    void* user_data;
    RgnPluginMotionStepFunction step;
} RgnPluginMotionModelDescriptor;

/** Host registration table valid only while the plugin load callback is executing. */
typedef struct RgnPluginHostApi {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t api_patch;
    void* context;
    RgnPluginStatus(RGN_PLUGIN_CALL* register_planner)(void* context,
                                                       const RgnPluginPlannerDescriptor* descriptor,
                                                       uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_traversal_cost)(
        void* context, const RgnPluginTraversalCostDescriptor* descriptor, uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_constraint)(
        void* context, const RgnPluginConstraintDescriptor* descriptor, uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_heuristic)(
        void* context, const RgnPluginHeuristicDescriptor* descriptor, uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_provider)(
        void* context, const RgnPluginProviderDescriptor* descriptor, uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_geometry)(
        void* context, const RgnPluginGeometryDescriptor* descriptor, uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_action)(void* context,
                                                      const RgnPluginActionDescriptor* descriptor,
                                                      uint64_t* extension);
    RgnPluginStatus(RGN_PLUGIN_CALL* register_motion_model)(
        void* context, const RgnPluginMotionModelDescriptor* descriptor, uint64_t* extension);
} RgnPluginHostApi;

typedef RgnPluginStatus(RGN_PLUGIN_CALL* RgnPluginLoadFunction)(const RgnPluginHostApi* host,
                                                                void* plugin_data);
typedef void(RGN_PLUGIN_CALL* RgnPluginUnloadFunction)(void* plugin_data);

/** Static plugin metadata and lifecycle callbacks returned by the exported entry point. */
typedef struct RgnPluginDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t required_api_major;
    uint32_t required_api_minor;
    RgnPluginStringView id;
    RgnPluginStringView name;
    uint32_t version_major;
    uint32_t version_minor;
    uint32_t version_patch;
    RgnPluginCapabilityFlags capabilities;
    void* plugin_data;
    RgnPluginLoadFunction load;
    RgnPluginUnloadFunction unload;
} RgnPluginDescriptor;

typedef RgnPluginStatus(RGN_PLUGIN_CALL* RgnPluginGetDescriptorFunction)(
    RgnPluginDescriptor* descriptor);

#define RGN_PLUGIN_QUERY_OPTIONS_INIT                                                              \
    {sizeof(RgnPluginQueryOptions),                                                                \
     RGN_PLUGIN_STRUCT_VERSION_1,                                                                  \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     UINT64_C(250000),                                                                             \
     26,                                                                                           \
     0}
#define RGN_PLUGIN_STRING_LITERAL(value) {(value), sizeof(value) - 1}
#define RGN_PLUGIN_PLANNER_DESCRIPTOR_INIT                                                         \
    {sizeof(RgnPluginPlannerDescriptor), RGN_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL, 0}
#define RGN_PLUGIN_TRAVERSAL_COST_DESCRIPTOR_INIT                                                  \
    {sizeof(RgnPluginTraversalCostDescriptor), RGN_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL}
#define RGN_PLUGIN_CONSTRAINT_DESCRIPTOR_INIT                                                      \
    {sizeof(RgnPluginConstraintDescriptor),                                                        \
     RGN_PLUGIN_STRUCT_VERSION_1,                                                                  \
     {NULL, 0},                                                                                    \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}
#define RGN_PLUGIN_HEURISTIC_DESCRIPTOR_INIT                                                       \
    {sizeof(RgnPluginHeuristicDescriptor), RGN_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL}
#define RGN_PLUGIN_PROVIDER_DESCRIPTOR_INIT                                                        \
    {sizeof(RgnPluginProviderDescriptor),                                                          \
     RGN_PLUGIN_STRUCT_VERSION_1,                                                                  \
     {NULL, 0},                                                                                    \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     NULL,                                                                                         \
     NULL,                                                                                         \
     RGN_QUERY_CAPABILITIES_INIT,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     0}
#define RGN_PLUGIN_GEOMETRY_DESCRIPTOR_INIT                                                        \
    {sizeof(RgnPluginGeometryDescriptor), RGN_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL}
#define RGN_PLUGIN_ACTION_DESCRIPTOR_INIT                                                          \
    {sizeof(RgnPluginActionDescriptor),                                                            \
     RGN_PLUGIN_STRUCT_VERSION_1,                                                                  \
     {NULL, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}
#define RGN_PLUGIN_MOTION_MODEL_DESCRIPTOR_INIT                                                    \
    {sizeof(RgnPluginMotionModelDescriptor), RGN_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, 0, NULL, NULL}
#define RGN_PLUGIN_DESCRIPTOR_INIT                                                                 \
    {sizeof(RgnPluginDescriptor),                                                                  \
     RGN_PLUGIN_STRUCT_VERSION_1,                                                                  \
     RGN_PLUGIN_API_VERSION_MAJOR,                                                                 \
     RGN_PLUGIN_API_VERSION_MINOR,                                                                 \
     {NULL, 0},                                                                                    \
     {NULL, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}

#ifdef __cplusplus
}
#endif

/** @} */
