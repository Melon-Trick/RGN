#pragma once

/**
 * @file
 * @brief Stable C ABI implemented by native BeyondTheStars navigation plugins.
 *
 * Plugins export a `bts_navigation_plugin_descriptor` entry point compatible with
 * BtsPluginGetDescriptorFunction. Every extensible structure must be initialized with its matching
 * `BTS_PLUGIN_*_INIT` macro. String views and callback inputs are borrowed for the duration of the
 * call unless a descriptor explicitly states otherwise; plugin-owned callback state must remain
 * valid until unload. Callbacks must not throw across this ABI.
 *
 * @defgroup plugin_c_api Native plugin C API
 * @brief Planner, policy, provider, geometry, action and motion-model extension contract.
 * @{
 */

#include <beyond_the_stars/native_api.h>

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
    #define BTS_PLUGIN_EXPORT __declspec(dllexport)
    #define BTS_PLUGIN_CALL __cdecl
#else
    #define BTS_PLUGIN_EXPORT __attribute__((visibility("default")))
    #define BTS_PLUGIN_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum {
    BTS_PLUGIN_API_VERSION_MAJOR = 1,
    BTS_PLUGIN_API_VERSION_MINOR = 4,
    BTS_PLUGIN_API_VERSION_PATCH = 0,
    BTS_PLUGIN_STRUCT_VERSION_1 = 1
};

typedef int32_t BtsPluginStatus;
enum {
    BTS_PLUGIN_SUCCESS = 0,
    BTS_PLUGIN_INVALID_ARGUMENT = 1,
    BTS_PLUGIN_INCOMPATIBLE_API = 2,
    BTS_PLUGIN_REGISTRATION_FAILED = 3,
    BTS_PLUGIN_INITIALIZATION_FAILED = 4,
    BTS_PLUGIN_INTERNAL_ERROR = 5
};

typedef uint64_t BtsPluginCapabilityFlags;
enum {
    BTS_PLUGIN_CAPABILITY_PLANNER = UINT64_C(1) << 0U,
    BTS_PLUGIN_CAPABILITY_TRAVERSAL_COST = UINT64_C(1) << 1U,
    BTS_PLUGIN_CAPABILITY_CONSTRAINT = UINT64_C(1) << 2U,
    BTS_PLUGIN_CAPABILITY_HEURISTIC = UINT64_C(1) << 3U,
    BTS_PLUGIN_CAPABILITY_PROVIDER = UINT64_C(1) << 4U,
    BTS_PLUGIN_CAPABILITY_GEOMETRY = UINT64_C(1) << 5U,
    BTS_PLUGIN_CAPABILITY_ACTION = UINT64_C(1) << 6U,
    BTS_PLUGIN_CAPABILITY_MOTION_MODEL = UINT64_C(1) << 7U
};

/** Borrowed byte string; data need not be null terminated. */
typedef struct BtsPluginStringView {
    const char* data;
    size_t size;
} BtsPluginStringView;

typedef struct BtsPluginInt3 {
    int32_t x;
    int32_t y;
    int32_t z;
} BtsPluginInt3;

typedef struct BtsPluginTriangle {
    BtsVec3 a;
    BtsVec3 b;
    BtsVec3 c;
} BtsPluginTriangle;

typedef uint32_t BtsPluginPathStatus;
enum {
    BTS_PLUGIN_PATH_SUCCESS = 0,
    BTS_PLUGIN_PATH_PARTIAL = 1,
    BTS_PLUGIN_PATH_NO_PATH = 2,
    BTS_PLUGIN_PATH_INVALID_REQUEST = 3,
    BTS_PLUGIN_PATH_BUDGET_EXCEEDED = 4,
    BTS_PLUGIN_PATH_CANCELLED = 5,
    BTS_PLUGIN_PATH_TIMED_OUT = 6
};

typedef struct BtsPluginQueryOptions {
    uint32_t struct_size;
    uint32_t struct_version;
    float agent_radius;
    float preferred_clearance;
    float clearance_weight;
    uint64_t maximum_expanded_nodes;
    int32_t connectivity;
    uint32_t allow_partial;
} BtsPluginQueryOptions;

/** Borrowed, read-only volume callback table valid only during the enclosing plugin call. */
typedef struct BtsPluginVolumeView {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    BtsAabb bounds;
    BtsPluginInt3 dimensions;
    float voxel_size;
    uint64_t revision;
    int32_t(BTS_PLUGIN_CALL* contains)(void* context, BtsPluginInt3 coordinate);
    int32_t(BTS_PLUGIN_CALL* occupied)(void* context, BtsPluginInt3 coordinate);
    float(BTS_PLUGIN_CALL* clearance)(void* context,
                                      BtsPluginInt3 coordinate,
                                      float maximum_distance);
    BtsVec3(BTS_PLUGIN_CALL* voxel_center)(void* context, BtsPluginInt3 coordinate);
} BtsPluginVolumeView;

typedef struct BtsPluginPathSummary {
    float cost;
    uint64_t expanded_nodes;
    uint64_t line_of_sight_checks;
    float minimum_clearance;
} BtsPluginPathSummary;

/** Host-owned append-only result writer supplied to planner/provider callbacks. */
typedef struct BtsPluginPathWriter {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    BtsPluginStatus(BTS_PLUGIN_CALL* append)(void* context, const BtsPathPoint* point);
    void(BTS_PLUGIN_CALL* set_summary)(void* context, const BtsPluginPathSummary* summary);
} BtsPluginPathWriter;

/** Cooperative cancellation and remaining-runtime budget for a planner callback. */
typedef struct BtsPluginQueryControl {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    int32_t(BTS_PLUGIN_CALL* cancelled)(void* context);
    uint64_t remaining_time_nanoseconds;
} BtsPluginQueryControl;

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
typedef struct BtsPluginQueryConfiguration {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationPathQuery path;
    float slope_weight;
    float action_weight;
    uint64_t attached_features;
} BtsPluginQueryConfiguration;

/** Complete borrowed context for one plugin path-planning invocation. */
/** Borrowed policy/observer invocation services. A failed invocation invalidates the query
 * even if the algorithm ignores its status. Check available_features before optional use. */
typedef struct BtsPluginQueryServices {
    uint32_t struct_size;
    uint32_t struct_version;
    void* context;
    uint64_t available_features;
    BtsPluginStatus(BTS_PLUGIN_CALL* evaluate_policy)(void*, const BtsQueryPolicyContext*, float*);
    BtsPluginStatus(BTS_PLUGIN_CALL* evaluate_voxel)(void*,
                                                     uint32_t operation,
                                                     BtsPluginInt3 from,
                                                     BtsPluginInt3 to,
                                                     float default_value,
                                                     float* output);
    BtsPluginStatus(BTS_PLUGIN_CALL* expanded)(void*, BtsPluginInt3 coordinate, float cost);
} BtsPluginQueryServices;
/** Voxel operations 0..2 match BTS_QUERY_POLICY_*; multiplier is the legacy filter weight. */
enum {
    BTS_PLUGIN_VOXEL_COST_MULTIPLIER = 3
};
/** Declaring these bits promises that the algorithm invokes the attached services as needed. */
#define BTS_PLUGIN_QUERY_SERVICE_FEATURES                                                          \
    (UINT64_C(0) | BTS_QUERY_FEATURE_GENERIC_POLICY | BTS_QUERY_FEATURE_HEURISTIC_CALLBACK         \
     | BTS_QUERY_FEATURE_TRAVERSAL_COST_CALLBACK | BTS_QUERY_FEATURE_FILTER_CALLBACK               \
     | BTS_QUERY_FEATURE_OBSERVATION)

typedef struct BtsPluginPathRequest {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 start;
    BtsVec3 goal;
    BtsPluginQueryOptions options;
    BtsPluginQueryControl control;
    const BtsPluginVolumeView* volume;
    BtsPluginPathWriter writer;
    /** API 1.2 tail. Check struct_size before reading when supporting older hosts. */
    const BtsPluginQueryConfiguration* configuration;
    /** API 1.4 tail; valid only during this synchronous callback. */
    const BtsPluginQueryServices* services;
} BtsPluginPathRequest;

typedef BtsPluginPathStatus(BTS_PLUGIN_CALL* BtsPluginPlanPathFunction)(
    void* user_data, const BtsPluginPathRequest* request);

typedef struct BtsPluginPlannerDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    void* user_data;
    BtsPluginPlanPathFunction plan;
    /** API 1.4 tail: supported attached services, using BTS_QUERY_FEATURE_* bits. */
    uint64_t query_services;
} BtsPluginPlannerDescriptor;

typedef float(BTS_PLUGIN_CALL* BtsPluginTraversalCostFunction)(void* user_data,
                                                               const BtsPluginVolumeView* volume,
                                                               BtsPluginInt3 from,
                                                               BtsPluginInt3 to);

typedef struct BtsPluginTraversalCostDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    void* user_data;
    BtsPluginTraversalCostFunction cost;
} BtsPluginTraversalCostDescriptor;

typedef int32_t(BTS_PLUGIN_CALL* BtsPluginConstraintAllowFunction)(
    void* user_data, const BtsPluginVolumeView* volume, BtsPluginInt3 from, BtsPluginInt3 to);
typedef float(BTS_PLUGIN_CALL* BtsPluginConstraintMultiplierFunction)(
    void* user_data, const BtsPluginVolumeView* volume, BtsPluginInt3 from, BtsPluginInt3 to);

typedef struct BtsPluginConstraintDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    void* user_data;
    BtsPluginConstraintAllowFunction allow;
    BtsPluginConstraintMultiplierFunction cost_multiplier;
} BtsPluginConstraintDescriptor;

typedef float(BTS_PLUGIN_CALL* BtsPluginHeuristicFunction)(void* user_data,
                                                           BtsPluginInt3 from,
                                                           BtsPluginInt3 to,
                                                           float voxel_size);

typedef struct BtsPluginHeuristicDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    void* user_data;
    BtsPluginHeuristicFunction estimate;
} BtsPluginHeuristicDescriptor;

typedef struct BtsPluginProviderDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    uint64_t domain;
    BtsAabb bounds;
    void* user_data;
    BtsPluginPlanPathFunction plan;
    /** API 1.2 tail. Zero header preserves unknown legacy capabilities. Values are copied. */
    BtsQueryCapabilities query_capabilities;
    /** Optional monotonically changing snapshot revision; zero means unknown. Must not throw. */
    uint64_t(BTS_PLUGIN_CALL* revision)(void* user_data);
    /** API 1.3: checked revision, preferred to revision when present. */
    BtsPluginStatus(BTS_PLUGIN_CALL* checked_revision)(void* user_data, uint64_t* revision);
    /** API 1.4 tail: supported attached services. */
    uint64_t query_services;
} BtsPluginProviderDescriptor;

typedef BtsPluginStatus(BTS_PLUGIN_CALL* BtsPluginTriangleVisitor)(
    void* context, const BtsPluginTriangle* triangle);
typedef BtsPluginStatus(BTS_PLUGIN_CALL* BtsPluginGeometryEnumerateFunction)(
    void* user_data, BtsPluginTriangleVisitor visitor, void* visitor_context);

typedef struct BtsPluginGeometryDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    void* user_data;
    BtsPluginGeometryEnumerateFunction enumerate;
} BtsPluginGeometryDescriptor;

typedef uint32_t BtsPluginActionStatus;
enum {
    BTS_PLUGIN_ACTION_RUNNING = 0,
    BTS_PLUGIN_ACTION_SUCCEEDED = 1,
    BTS_PLUGIN_ACTION_FAILED = 2,
    BTS_PLUGIN_ACTION_CANCELLED = 3
};

typedef struct BtsPluginActionContext {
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
    BtsVec3 agent_position;
    float elapsed_seconds;
} BtsPluginActionContext;

typedef void*(BTS_PLUGIN_CALL* BtsPluginActionCreateFunction)(void* user_data);
typedef void(BTS_PLUGIN_CALL* BtsPluginActionDestroyFunction)(void* user_data, void* instance);
typedef int32_t(BTS_PLUGIN_CALL* BtsPluginActionBeginFunction)(
    void* user_data, void* instance, const BtsPluginActionContext* context);
typedef BtsPluginActionStatus(BTS_PLUGIN_CALL* BtsPluginActionUpdateFunction)(
    void* user_data, void* instance, const BtsPluginActionContext* context, float delta_time);
typedef void(BTS_PLUGIN_CALL* BtsPluginActionCancelFunction)(void* user_data,
                                                             void* instance,
                                                             const BtsPluginActionContext* context);

typedef struct BtsPluginActionDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    uint64_t action;
    uint64_t capacity;
    void* user_data;
    BtsPluginActionCreateFunction create;
    BtsPluginActionDestroyFunction destroy;
    BtsPluginActionBeginFunction begin;
    BtsPluginActionUpdateFunction update;
    BtsPluginActionCancelFunction cancel;
} BtsPluginActionDescriptor;

typedef BtsPluginStatus(BTS_PLUGIN_CALL* BtsPluginMotionStepFunction)(
    void* user_data,
    const BtsPluginMotionState* state,
    const BtsPluginMotionControl* control,
    const BtsPluginMotionEnvironment* environment,
    float delta_time,
    BtsPluginMotionStep* output);

typedef struct BtsPluginMotionModelDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginStringView name;
    uint64_t model;
    void* user_data;
    BtsPluginMotionStepFunction step;
} BtsPluginMotionModelDescriptor;

/** Host registration table valid only while the plugin load callback is executing. */
typedef struct BtsPluginHostApi {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t api_patch;
    void* context;
    BtsPluginStatus(BTS_PLUGIN_CALL* register_planner)(void* context,
                                                       const BtsPluginPlannerDescriptor* descriptor,
                                                       uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_traversal_cost)(
        void* context, const BtsPluginTraversalCostDescriptor* descriptor, uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_constraint)(
        void* context, const BtsPluginConstraintDescriptor* descriptor, uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_heuristic)(
        void* context, const BtsPluginHeuristicDescriptor* descriptor, uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_provider)(
        void* context, const BtsPluginProviderDescriptor* descriptor, uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_geometry)(
        void* context, const BtsPluginGeometryDescriptor* descriptor, uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_action)(void* context,
                                                      const BtsPluginActionDescriptor* descriptor,
                                                      uint64_t* extension);
    BtsPluginStatus(BTS_PLUGIN_CALL* register_motion_model)(
        void* context, const BtsPluginMotionModelDescriptor* descriptor, uint64_t* extension);
} BtsPluginHostApi;

typedef BtsPluginStatus(BTS_PLUGIN_CALL* BtsPluginLoadFunction)(const BtsPluginHostApi* host,
                                                                void* plugin_data);
typedef void(BTS_PLUGIN_CALL* BtsPluginUnloadFunction)(void* plugin_data);

/** Static plugin metadata and lifecycle callbacks returned by the exported entry point. */
typedef struct BtsPluginDescriptor {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t required_api_major;
    uint32_t required_api_minor;
    BtsPluginStringView id;
    BtsPluginStringView name;
    uint32_t version_major;
    uint32_t version_minor;
    uint32_t version_patch;
    BtsPluginCapabilityFlags capabilities;
    void* plugin_data;
    BtsPluginLoadFunction load;
    BtsPluginUnloadFunction unload;
} BtsPluginDescriptor;

typedef BtsPluginStatus(BTS_PLUGIN_CALL* BtsPluginGetDescriptorFunction)(
    BtsPluginDescriptor* descriptor);

#define BTS_PLUGIN_QUERY_OPTIONS_INIT                                                              \
    {sizeof(BtsPluginQueryOptions),                                                                \
     BTS_PLUGIN_STRUCT_VERSION_1,                                                                  \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     UINT64_C(250000),                                                                             \
     26,                                                                                           \
     0}
#define BTS_PLUGIN_STRING_LITERAL(value) {(value), sizeof(value) - 1}
#define BTS_PLUGIN_PLANNER_DESCRIPTOR_INIT                                                         \
    {sizeof(BtsPluginPlannerDescriptor), BTS_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL, 0}
#define BTS_PLUGIN_TRAVERSAL_COST_DESCRIPTOR_INIT                                                  \
    {sizeof(BtsPluginTraversalCostDescriptor), BTS_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL}
#define BTS_PLUGIN_CONSTRAINT_DESCRIPTOR_INIT                                                      \
    {sizeof(BtsPluginConstraintDescriptor),                                                        \
     BTS_PLUGIN_STRUCT_VERSION_1,                                                                  \
     {NULL, 0},                                                                                    \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}
#define BTS_PLUGIN_HEURISTIC_DESCRIPTOR_INIT                                                       \
    {sizeof(BtsPluginHeuristicDescriptor), BTS_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL}
#define BTS_PLUGIN_PROVIDER_DESCRIPTOR_INIT                                                        \
    {sizeof(BtsPluginProviderDescriptor),                                                          \
     BTS_PLUGIN_STRUCT_VERSION_1,                                                                  \
     {NULL, 0},                                                                                    \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     NULL,                                                                                         \
     NULL,                                                                                         \
     BTS_QUERY_CAPABILITIES_INIT,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     0}
#define BTS_PLUGIN_GEOMETRY_DESCRIPTOR_INIT                                                        \
    {sizeof(BtsPluginGeometryDescriptor), BTS_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, NULL, NULL}
#define BTS_PLUGIN_ACTION_DESCRIPTOR_INIT                                                          \
    {sizeof(BtsPluginActionDescriptor),                                                            \
     BTS_PLUGIN_STRUCT_VERSION_1,                                                                  \
     {NULL, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}
#define BTS_PLUGIN_MOTION_MODEL_DESCRIPTOR_INIT                                                    \
    {sizeof(BtsPluginMotionModelDescriptor), BTS_PLUGIN_STRUCT_VERSION_1, {NULL, 0}, 0, NULL, NULL}
#define BTS_PLUGIN_DESCRIPTOR_INIT                                                                 \
    {sizeof(BtsPluginDescriptor),                                                                  \
     BTS_PLUGIN_STRUCT_VERSION_1,                                                                  \
     BTS_PLUGIN_API_VERSION_MAJOR,                                                                 \
     BTS_PLUGIN_API_VERSION_MINOR,                                                                 \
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
