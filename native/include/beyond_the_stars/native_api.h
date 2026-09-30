#pragma once

/**
 * @file
 * @brief Stable C ABI for native consumers and foreign-function interfaces.
 *
 * Callers initialize every extensible structure with its `BTS_*_INIT` macro before each call.
 * Opaque handles are owned by the caller and must be released with the matching destroy function
 * from the same loaded library instance. Output handles remain null on failure. No C++ exception
 * crosses this boundary and detailed thread-local failures are available through
 * bts_native_get_last_error(). See `docs/api_stability.md` for versioning and threading rules.
 *
 * @defgroup native_c_api Native C API
 * @brief Versioned ABI used by Java FFM, JavaScript FFI and other language bindings.
 * @{
 */

#include <beyond_the_stars/configuration_defaults.h>

#include <float.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(_WIN32)
    #define BTS_NATIVE_CALL __cdecl
    #if defined(BTS_NATIVE_SHARED)
        #if defined(BTS_NATIVE_BUILDING_LIBRARY)
            #define BTS_NATIVE_API __declspec(dllexport)
        #else
            #define BTS_NATIVE_API __declspec(dllimport)
        #endif
    #else
        #define BTS_NATIVE_API
    #endif
    #define BTS_NATIVE_DEPRECATED(message) __declspec(deprecated(message))
#else
    #define BTS_NATIVE_CALL
    #if defined(BTS_NATIVE_SHARED)
        #define BTS_NATIVE_API __attribute__((visibility("default")))
    #else
        #define BTS_NATIVE_API
    #endif
    #define BTS_NATIVE_DEPRECATED(message) __attribute__((deprecated(message)))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct BtsNavigationVolume BtsNavigationVolume;
typedef struct BtsNavigationPath BtsNavigationPath;
typedef struct BtsNavigationCorridor BtsNavigationCorridor;
typedef struct BtsNavigationWorld BtsNavigationWorld;
typedef struct BtsNavigationSnapshot BtsNavigationSnapshot;
typedef struct BtsNavigationScheduler BtsNavigationScheduler;
typedef struct BtsNavigationQuery BtsNavigationQuery;
typedef struct BtsNavigationTrajectory BtsNavigationTrajectory;
typedef struct BtsMovementController BtsMovementController;
typedef struct BtsGroundNavigation BtsGroundNavigation;
typedef struct BtsGroundDebugSnapshot BtsGroundDebugSnapshot;
typedef struct BtsNavigationEngine BtsNavigationEngine;
typedef struct BtsNavigationEngineRequest BtsNavigationEngineRequest;
typedef struct BtsMotionPlan BtsMotionPlan;

typedef int32_t BtsNavigationStatus;
enum {
    BTS_NAVIGATION_SUCCESS = 0,
    BTS_NAVIGATION_INVALID_ARGUMENT = 1,
    BTS_NAVIGATION_BUILD_FAILED = 2,
    BTS_NAVIGATION_NO_PATH = 3,
    BTS_NAVIGATION_OUT_OF_MEMORY = 4,
    BTS_NAVIGATION_INTERNAL_ERROR = 5,
    BTS_NAVIGATION_NOT_READY = 6,
    BTS_NAVIGATION_CANCELLED = 7,
    BTS_NAVIGATION_TIMED_OUT = 8,
    BTS_NAVIGATION_BUDGET_EXCEEDED = 9,
    BTS_NAVIGATION_INCOMPATIBLE_ABI = 10,
    BTS_NAVIGATION_NOT_SUPPORTED = 11
};

enum {
    BTS_PRODUCT_VERSION_MAJOR = 0,
    BTS_PRODUCT_VERSION_MINOR = 2,
    BTS_PRODUCT_VERSION_PATCH = 0,
    BTS_NATIVE_ABI_VERSION_MAJOR = 1,
    BTS_NATIVE_ABI_VERSION_MINOR = 121,
    BTS_NATIVE_ABI_VERSION_PATCH = 0,
    BTS_NATIVE_API_VERSION_MAJOR = BTS_NATIVE_ABI_VERSION_MAJOR,
    BTS_NATIVE_API_VERSION_MINOR = BTS_NATIVE_ABI_VERSION_MINOR,
    BTS_NATIVE_API_VERSION_PATCH = BTS_NATIVE_ABI_VERSION_PATCH,
    BTS_NATIVE_STRUCT_VERSION_1 = 1,
    BTS_NATIVE_STRUCT_VERSION_2 = 2,
    BTS_NATIVE_STRUCT_VERSION_3 = 3
};

typedef uint64_t BtsNativeCapabilityFlags;
enum {
    BTS_NATIVE_CAPABILITY_VOLUME_QUERY = UINT64_C(1) << 0U,
    BTS_NATIVE_CAPABILITY_CLEARANCE = UINT64_C(1) << 1U,
    BTS_NATIVE_CAPABILITY_KINEMATIC_QUERY = UINT64_C(1) << 2U,
    BTS_NATIVE_CAPABILITY_SNAPSHOTS = UINT64_C(1) << 3U,
    BTS_NATIVE_CAPABILITY_ASYNC_QUERIES = UINT64_C(1) << 4U,
    BTS_NATIVE_CAPABILITY_TRAJECTORIES = UINT64_C(1) << 5U,
    BTS_NATIVE_CAPABILITY_MOVEMENT = UINT64_C(1) << 6U,
    BTS_NATIVE_CAPABILITY_DIAGNOSTICS = UINT64_C(1) << 7U,
    BTS_NATIVE_CAPABILITY_VERSIONED_DISPATCH = UINT64_C(1) << 8U,
    BTS_NATIVE_CAPABILITY_GROUND_NAVIGATION = UINT64_C(1) << 9U,
    BTS_NATIVE_CAPABILITY_GROUND_DEBUG = UINT64_C(1) << 10U,
    BTS_NATIVE_CAPABILITY_ENGINE = UINT64_C(1) << 11U,
    BTS_NATIVE_CAPABILITY_GROUND_STREAMING = UINT64_C(1) << 12U,
    BTS_NATIVE_CAPABILITY_AVOIDANCE = UINT64_C(1) << 13U
};

typedef struct BtsStructureHeader {
    uint32_t struct_size;
    uint32_t struct_version;
} BtsStructureHeader;

typedef struct BtsVec3 {
    float x;
    float y;
    float z;
} BtsVec3;

/** Shared application/plugin motion values. Existing plugin layouts remain unchanged. */
typedef struct BtsPluginTransform {
    BtsVec3 translation;
    BtsVec3 forward;
    BtsVec3 up;
} BtsPluginTransform;

typedef struct BtsPluginMotionState {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginTransform transform;
    BtsVec3 linear_velocity;
    BtsVec3 angular_velocity;
    float engine_speed_radians;
    int32_t gear;
} BtsPluginMotionState;

typedef struct BtsPluginMotionControl {
    uint32_t struct_size;
    uint32_t struct_version;
    float throttle;
    float brake;
    float steering;
    float pitch;
    float yaw;
    float roll;
    float lift;
} BtsPluginMotionControl;

typedef struct BtsPluginMotionEnvironment {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 gravity;
    BtsVec3 surface_normal;
    float surface_friction;
    float fluid_density;
    uint32_t grounded;
} BtsPluginMotionEnvironment;

typedef struct BtsPluginMotionStep {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPluginMotionState state;
    BtsVec3 linear_acceleration;
    BtsVec3 angular_acceleration;
    float traction_usage;
    float rollover_risk;
    uint32_t stalled;
} BtsPluginMotionStep;

typedef BtsPluginTransform BtsMotionTransform;
typedef BtsPluginMotionState BtsMotionState;
typedef BtsPluginMotionControl BtsMotionControl;
typedef BtsPluginMotionEnvironment BtsMotionEnvironment;
typedef BtsPluginMotionStep BtsMotionStep;
typedef struct BtsMotionModel BtsMotionModel;
typedef struct BtsMotionModelRegistry BtsMotionModelRegistry;
typedef int32_t(BTS_NATIVE_CALL* BtsMotionStepFunction)(void*, const BtsMotionState*, const BtsMotionControl*, const BtsMotionEnvironment*, float, BtsMotionStep*);
/** Thread-safe callback and paired lifetime hooks. Name and descriptor are copied on creation.
 * Inputs/output are borrowed for this invocation; SUCCESS requires a finite valid output.
 * Return a nonzero status on failure; never throw through C. Hooks are required for user_data. */
typedef struct BtsMotionModelSettings {
    uint32_t struct_size; uint32_t struct_version;
    const char* name; size_t name_size;
    void* user_data;
    BtsMotionStepFunction step;
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsMotionModelSettings;
typedef struct BtsGroundVehicleMotionSettings {
    uint32_t struct_size; uint32_t struct_version;
    float mass;
    float wheel_base;
    float track_width;
    float center_of_mass_height;
    float wheel_radius;
    float maximum_engine_force;
    float maximum_brake_force;
    float aerodynamic_drag;
    float rolling_resistance;
    float maximum_steering_radians;
    float final_drive_ratio;
    float idle_engine_speed;
    float redline_engine_speed;
    const float* gear_ratios; size_t gear_count;
} BtsGroundVehicleMotionSettings;
typedef struct BtsSixDofMotionSettings {
    uint32_t struct_size; uint32_t struct_version;
    float mass; BtsVec3 inertia;
    float maximum_thrust; float maximum_lift; float wing_area;
    float lift_coefficient; float drag_coefficient;
    BtsVec3 maximum_control_torque;
    float stall_speed; float gravity_scale;
} BtsSixDofMotionSettings;
/** Null built-in settings select native defaults. Custom models are stateless retained objects.
 * Registry removal leaves resolved handles usable. No integration is performed by registration.
 * Step validates inputs and publishes output only on SUCCESS; caller initializes its header. */
/** ABI 1.92: bounded stateless actuator fitting. No contact or reservation certificate. */
typedef struct BtsMotionDriverSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float horizon;
    int32_t prediction_steps;
    int32_t sweeps;
    double orientation_weight;
    double angular_velocity_weight;
} BtsMotionDriverSettings;
#define BTS_MOTION_DRIVER_SETTINGS_INIT {sizeof(BtsMotionDriverSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_MOTION_DRIVER_HORIZON, BTS_CONFIG_MOTION_DRIVER_PREDICTION_STEPS, BTS_CONFIG_MOTION_DRIVER_SWEEPS, BTS_CONFIG_MOTION_DRIVER_ORIENTATION_WEIGHT, BTS_CONFIG_MOTION_DRIVER_ANGULAR_VELOCITY_WEIGHT}
typedef struct BtsMotionDriverResult {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsMotionStep motion;
    BtsMotionControl control;
    uint64_t model_steps;
} BtsMotionDriverResult;
static inline BtsMotionDriverResult
bts_motion_driver_result_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    BtsMotionDriverResult result{};
#else
    BtsMotionDriverResult result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
    return result;
}
#define BTS_MOTION_DRIVER_RESULT_INIT bts_motion_driver_result_init()
/** Settings may be null for defaults. Output is unchanged on failure. Models must be stateless. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_drive(
    const BtsMotionModel*, const BtsMotionDriverSettings*, const BtsMotionEnvironment*,
    const BtsMotionState*, const BtsMotionControl*, const BtsVec3*, float, BtsMotionDriverResult*);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_ground_vehicle(const BtsGroundVehicleMotionSettings*, BtsMotionModel**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_six_dof(const BtsSixDofMotionSettings*, BtsMotionModel**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_custom(const BtsMotionModelSettings*, BtsMotionModel**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_motion_model_destroy(BtsMotionModel*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_step(const BtsMotionModel*, const BtsMotionState*, const BtsMotionControl*, const BtsMotionEnvironment*, float, BtsMotionStep*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_create(BtsMotionModelRegistry**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_motion_model_registry_destroy(BtsMotionModelRegistry*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_register(BtsMotionModelRegistry*, uint64_t, const BtsMotionModel*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_unregister(BtsMotionModelRegistry*, uint64_t);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_resolve(const BtsMotionModelRegistry*, uint64_t, BtsMotionModel**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_copy_ids(const BtsMotionModelRegistry*, uint64_t*, size_t, size_t*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_registry_clear(BtsMotionModelRegistry*);

/** Copies UTF-8 name bytes (no terminator); null/zero queries required length. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_model_copy_name(const BtsMotionModel*, char*, size_t, size_t*);

/** ABI 1.31: collision-independent local intent, composed with a host's avoidance solver. */
enum {
    BTS_STEERING_STOP = 0,
    BTS_STEERING_SEEK = 1,
    BTS_STEERING_ARRIVE = 2,
    BTS_STEERING_FLEE = 3,
    BTS_STEERING_PURSUE = 4,
    BTS_STEERING_EVADE = 5,
    BTS_STEERING_ORBIT = 6,
    BTS_STEERING_MATCH_VELOCITY = 7
};
/** ABI 1.32: native avoidance. Calls on a system must be serialized by its owner.
 * ORCA accepts a null volume for free-space stepping. ContextSteering requires a volume;
 * its wall padding belongs to its settings, so per-step boundary_padding must be zero.
 * Context-only calls reject ORCA handles with NOT_SUPPORTED. Disabled modules retain
 * all entry points and return NOT_SUPPORTED. Agent identifiers are local to their system.
 * Shape types: sphere=0, capsule=1, oriented box=2. Capsule half_height excludes endcaps.
 * Null creation/add-agent settings select the corresponding native defaults.
 */
typedef struct BtsAvoidanceSystem BtsAvoidanceSystem;
enum {
    BTS_AVOIDANCE_SPHERE = 0,
    BTS_AVOIDANCE_CAPSULE = 1,
    BTS_AVOIDANCE_ORIENTED_BOX = 2
};
typedef struct BtsAvoidanceShape {
    uint32_t struct_size, struct_version;
    uint32_t type;
    float radius;
    float half_height;
    BtsVec3 half_extents;
    BtsVec3 forward;
    BtsVec3 up;
} BtsAvoidanceShape;
#define BTS_AVOIDANCE_SHAPE_INIT                                                                   \
    {sizeof(BtsAvoidanceShape),                                                                    \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_AVOIDANCE_SPHERE,                                                                         \
     BTS_CONFIG_AVOIDANCE_ORCA_AGENT_RADIUS,                                                       \
     0.0F,                                                                                         \
     {0.0F, 0.0F, 0.0F},                                                                           \
     {1.0F, 0.0F, 0.0F},                                                                           \
     {0.0F, 0.0F, 1.0F}}
typedef struct BtsOrcaSettings {
    uint32_t struct_size, struct_version;
    float time_step;
    float neighbour_distance;
    uint64_t maximum_neighbours;
    float time_horizon;
    float default_radius;
    float default_maximum_speed;
} BtsOrcaSettings;
#define BTS_ORCA_SETTINGS_INIT                                                                     \
    {sizeof(BtsOrcaSettings),                                                                      \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_AVOIDANCE_ORCA_TIME_STEP,                                                          \
     BTS_CONFIG_AVOIDANCE_ORCA_NEIGHBOUR_DISTANCE,                                                 \
     BTS_CONFIG_AVOIDANCE_ORCA_MAXIMUM_NEIGHBOURS,                                                 \
     BTS_CONFIG_AVOIDANCE_ORCA_TIME_HORIZON,                                                       \
     BTS_CONFIG_AVOIDANCE_ORCA_DEFAULT_RADIUS,                                                     \
     BTS_CONFIG_AVOIDANCE_ORCA_DEFAULT_MAXIMUM_SPEED}
typedef struct BtsOrcaAgentSettings {
    uint32_t struct_size, struct_version;
    BtsAvoidanceShape shape;
    float neighbour_distance;
    float time_horizon;
    float maximum_speed;
    BtsVec3 velocity;
    uint64_t maximum_neighbours;
    /** Zero allows 3D avoidance. Otherwise retain the preferred velocity along this normal. */
    BtsVec3 velocity_plane_normal;
} BtsOrcaAgentSettings;
#define BTS_ORCA_AGENT_SETTINGS_INIT                                                               \
    {sizeof(BtsOrcaAgentSettings),                                                                 \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_AVOIDANCE_SHAPE_INIT,                                                                     \
     BTS_CONFIG_AVOIDANCE_ORCA_AGENT_NEIGHBOUR_DISTANCE,                                           \
     BTS_CONFIG_AVOIDANCE_ORCA_AGENT_TIME_HORIZON,                                                 \
     BTS_CONFIG_AVOIDANCE_ORCA_AGENT_MAXIMUM_SPEED,                                                \
     {0.0F, 0.0F, 0.0F},                                                                           \
     BTS_CONFIG_AVOIDANCE_ORCA_AGENT_MAXIMUM_NEIGHBOURS,                                           \
     {0.0F, 0.0F, 0.0F}}
typedef struct BtsContextPairParameters {
    uint32_t struct_size, struct_version;
    float avoidance_weight;
    float repulsion_weight;
    float cohesion_weight;
    float repulsion_distance;
    float cohesion_distance;
    uint32_t ignore;
} BtsContextPairParameters;
#define BTS_CONTEXT_PAIR_PARAMETERS_INIT                                                           \
    {sizeof(BtsContextPairParameters),                                                             \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_AVOIDANCE_PAIR_AVOIDANCE_WEIGHT,                                                   \
     BTS_CONFIG_AVOIDANCE_PAIR_REPULSION_WEIGHT,                                                   \
     BTS_CONFIG_AVOIDANCE_PAIR_COHESION_WEIGHT,                                                    \
     BTS_CONFIG_AVOIDANCE_PAIR_REPULSION_DISTANCE,                                                 \
     BTS_CONFIG_AVOIDANCE_PAIR_COHESION_DISTANCE,                                                  \
     0}
typedef struct BtsContextSteeringSettings {
    uint32_t struct_size, struct_version;
    float time_step;
    float prediction_time;
    float wall_padding;
    float path_weight;
    float velocity_continuity_weight;
    float stuck_speed_threshold;
    float stuck_duration;
    float recovery_duration;
    uint64_t maximum_neighbours;
    BtsContextPairParameters default_pair;
} BtsContextSteeringSettings;
#define BTS_CONTEXT_STEERING_SETTINGS_INIT                                                         \
    {sizeof(BtsContextSteeringSettings),                                                           \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_AVOIDANCE_CONTEXT_TIME_STEP,                                                       \
     BTS_CONFIG_AVOIDANCE_CONTEXT_PREDICTION_TIME,                                                 \
     BTS_CONFIG_AVOIDANCE_CONTEXT_WALL_PADDING,                                                    \
     BTS_CONFIG_AVOIDANCE_CONTEXT_PATH_WEIGHT,                                                     \
     BTS_CONFIG_AVOIDANCE_CONTEXT_VELOCITY_CONTINUITY_WEIGHT,                                      \
     BTS_CONFIG_AVOIDANCE_CONTEXT_STUCK_SPEED_THRESHOLD,                                           \
     BTS_CONFIG_AVOIDANCE_CONTEXT_STUCK_DURATION,                                                  \
     BTS_CONFIG_AVOIDANCE_CONTEXT_RECOVERY_DURATION,                                               \
     BTS_CONFIG_AVOIDANCE_CONTEXT_MAXIMUM_NEIGHBOURS,                                              \
     BTS_CONTEXT_PAIR_PARAMETERS_INIT}
typedef struct BtsContextAgentSettings {
    uint32_t struct_size, struct_version;
    BtsAvoidanceShape shape;
    float maximum_speed;
    float maximum_acceleration;
    float priority;
    uint32_t externally_controlled;
    uint64_t group;
} BtsContextAgentSettings;
#define BTS_CONTEXT_AGENT_SETTINGS_INIT                                                            \
    {sizeof(BtsContextAgentSettings),                                                              \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_AVOIDANCE_SHAPE_INIT,                                                                     \
     BTS_CONFIG_AVOIDANCE_CONTEXT_AGENT_MAXIMUM_SPEED,                                             \
     BTS_CONFIG_AVOIDANCE_CONTEXT_AGENT_MAXIMUM_ACCELERATION,                                      \
     BTS_CONFIG_AVOIDANCE_CONTEXT_AGENT_PRIORITY,                                                  \
     0,                                                                                            \
     0}
typedef struct BtsAvoidanceAgentState {
    uint32_t struct_size, struct_version;
    BtsVec3 position;
    BtsVec3 velocity;
    BtsVec3 preferred_velocity;
    float stuck_time;
    uint32_t recovering;
} BtsAvoidanceAgentState;
#define BTS_AVOIDANCE_AGENT_STATE_INIT                                                             \
    {sizeof(BtsAvoidanceAgentState),                                                               \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0.0F, 0.0F, 0.0F},                                                                           \
     {0.0F, 0.0F, 0.0F},                                                                           \
     {0.0F, 0.0F, 0.0F},                                                                           \
     0.0F,                                                                                         \
     0}

typedef struct BtsSteeringIntent {
    uint32_t struct_size, struct_version, mode;
    BtsVec3 target, target_velocity, up;
    float maximum_speed, stopping_distance, slowing_distance, safe_distance;
    float prediction_seconds, orbit_radius, response_seconds;
    uint32_t clockwise;
} BtsSteeringIntent;
typedef struct BtsSteeringObservation {
    uint32_t struct_size, struct_version;
    BtsVec3 position, velocity, forward;
} BtsSteeringObservation;
#define BTS_STEERING_INTENT_INIT                                                                   \
    {sizeof(BtsSteeringIntent),                                                                    \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_STEERING_ARRIVE,                                                                          \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 1},                                                                                    \
     BTS_CONFIG_STEERING_INTENT_MAXIMUM_SPEED,                                                     \
     BTS_CONFIG_STEERING_INTENT_STOPPING_DISTANCE,                                                 \
     BTS_CONFIG_STEERING_INTENT_SLOWING_DISTANCE,                                                  \
     BTS_CONFIG_STEERING_INTENT_SAFE_DISTANCE,                                                     \
     BTS_CONFIG_STEERING_INTENT_PREDICTION_SECONDS,                                                \
     BTS_CONFIG_STEERING_INTENT_ORBIT_RADIUS,                                                      \
     BTS_CONFIG_STEERING_INTENT_RESPONSE_SECONDS,                                                  \
     0}
#define BTS_STEERING_OBSERVATION_INIT                                                              \
    {sizeof(BtsSteeringObservation), BTS_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, {1, 0, 0}}

typedef struct BtsInt3 {
    int32_t x;
    int32_t y;
    int32_t z;
} BtsInt3;

typedef struct BtsAabb {
    BtsVec3 min;
    BtsVec3 max;
} BtsAabb;

typedef struct BtsTriangle {
    BtsVec3 a;
    BtsVec3 b;
    BtsVec3 c;
} BtsTriangle;

typedef struct BtsPathPoint {
    BtsVec3 position;
    BtsVec3 direction;
    BtsVec3 facing_direction;
    float clearance;
    float recommended_speed;
} BtsPathPoint;

typedef struct BtsNativeVersionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t api_patch;
    BtsNativeCapabilityFlags capabilities;
    uint32_t product_major;
    uint32_t product_minor;
    uint32_t product_patch;
} BtsNativeVersionInfo;

typedef struct BtsErrorInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationStatus status;
    char message[256];
} BtsErrorInfo;

typedef struct BtsNavigationVolumeCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsAabb bounds;
    float voxel_size;
    uint64_t maximum_voxels;
    uint64_t maximum_distance_field_voxels;
    float maximum_propagated_distance;
    /** Former tail padding; checked only when the appended field is present. */
    uint32_t reserved;
    /** ABI 1.54, beyond the complete 64-byte legacy layout. */
    float obstacle_padding;
} BtsNavigationVolumeCreateInfo;

typedef uint32_t BtsNavigationSearchAlgorithm;
enum {
    BTS_NAVIGATION_SEARCH_A_STAR = 1,
    BTS_NAVIGATION_SEARCH_THETA_STAR = 2,
    BTS_NAVIGATION_SEARCH_LAZY_THETA_STAR = 3,
    BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR = 4,
    BTS_NAVIGATION_SEARCH_DIJKSTRA = 5
};

typedef uint32_t BtsNavigationHeuristic;
enum {
    BTS_NAVIGATION_HEURISTIC_EUCLIDEAN = 1,
    BTS_NAVIGATION_HEURISTIC_MANHATTAN = 2
};

typedef struct BtsNavigationAgentProfile {
    uint32_t struct_size;
    uint32_t struct_version;
    /** Per-agent permissions: include the stable ID of "beyond-the-stars.volume" for flight.
     * World registration alone never grants this permission. */
    const uint64_t* domains;
    uint64_t domain_count;
    const uint64_t* actions;
    uint64_t action_count;
    float radius;
    float height;
    float maximum_speed;
    float maximum_acceleration;
    float maximum_deceleration;
    float maximum_jerk;
    float maximum_turn_rate_radians;
    uint32_t move_only_in_facing_direction;
} BtsNavigationAgentProfile;

typedef struct BtsNavigationQueryPolicy BtsNavigationQueryPolicy;
typedef struct BtsQueryPolicyContext {
    uint32_t struct_size, struct_version;
    uint64_t domain, source, revision, reference_frame, frame_revision;
    BtsVec3 from, to;
    uint64_t from_reference, to_reference;
    uint32_t operation;
    float default_value;
} BtsQueryPolicyContext;
enum { BTS_QUERY_POLICY_FILTER = 0, BTS_QUERY_POLICY_TRAVERSAL_COST = 1, BTS_QUERY_POLICY_HEURISTIC = 2 };
/** Immutable callbacks. No exceptions may cross this boundary. Positions are in the caller's
 * spatial frame. Filter returns 0/1; cost and heuristic return finite nonnegative values.
 * Do not mutate or reenter the queried provider. A failed callback invalidates the whole query.
 * Retain/release are paired; required for nonnull user_data. Native queued queries retain the
 * callback owner independently of the public handle. The context argument is borrowed per call.
 */
typedef struct BtsQueryPolicySettings {
    uint32_t struct_size, struct_version, operations, reserved;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* evaluate)(void*, const BtsQueryPolicyContext*, float*);
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsQueryPolicySettings;
#define BTS_QUERY_POLICY_SETTINGS_INIT {sizeof(BtsQueryPolicySettings), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, NULL, NULL, NULL, NULL}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_policy_create(const BtsQueryPolicySettings* settings, BtsNavigationQueryPolicy** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_query_policy_destroy(BtsNavigationQueryPolicy* policy);

/** Retained, thread-safe observation. Callbacks must not throw or mutate the queried world.
 * Telemetry does not affect path validity; callback failures are the host's responsibility. */
typedef struct BtsNavigationQueryObserver BtsNavigationQueryObserver;
typedef struct BtsNavigationEventStream BtsNavigationEventStream;
typedef struct BtsNavigationEvent BtsNavigationEvent;
typedef struct BtsNavigationEventStats BtsNavigationEventStats;
typedef struct BtsNavigationQueryPipeline BtsNavigationQueryPipeline;
typedef struct BtsQueryObserverSettings {
    uint32_t struct_size, struct_version;
    void* user_data;
    void(BTS_NATIVE_CALL* expanded)(void*, uint64_t volume, BtsInt3 coordinate, float cost);
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsQueryObserverSettings;
#define BTS_QUERY_OBSERVER_SETTINGS_INIT                                                           \
    {sizeof(BtsQueryObserverSettings), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_observer_create(const BtsQueryObserverSettings*, BtsNavigationQueryObserver**);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_query_observer_destroy(BtsNavigationQueryObserver*);

typedef struct BtsNavigationPathQuery {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 start;
    BtsVec3 goal;
    float agent_radius;
    BtsNavigationSearchAlgorithm algorithm;
    uint64_t maximum_expanded_nodes;
    float preferred_clearance;
    float clearance_weight;
    float maximum_inter_volume_gap;
    uint32_t allow_partial;
    uint32_t smoothing_subdivisions;
    BtsVec3 initial_direction;
    float minimum_turning_radius;
    float maximum_turn_radians_per_step;
    float maximum_pitch_radians;
    uint32_t allow_reverse;
    BtsNavigationHeuristic heuristic;
    int32_t connectivity;
    float heuristic_weight;
    float fixed_traversal_cost;
    uint32_t shortcut_path;
    float post_process_cost_tolerance;
    float corridor_sample_spacing;
    float trajectory_maximum_speed;
    float trajectory_maximum_lateral_acceleration;
    uint32_t hierarchy_enabled;
    uint64_t hierarchy_minimum_distance_voxels;
    uint64_t hierarchy_maximum_expanded_nodes;
    float vertical_movement_cost_multiplier;
    float reverse_cost_multiplier;
    uint32_t require_goal_direction;
    BtsVec3 goal_direction;
    float goal_direction_tolerance_radians;
    /** Zero keeps legacy capture behavior; positive values request bounded selected-cell topology.
     */
    uint64_t maximum_corridor_cells;
    const BtsNavigationQueryPolicy* custom_policy;
} BtsNavigationPathQuery;

/** ABI 1.47 optional traversal costs, shared by direct and queued requests. */
typedef struct BtsNavigationTraversalCosts {
    float slope_weight, action_weight;
} BtsNavigationTraversalCosts;

/** ABI 1.44: optional standalone query extension. Set path.struct_size to sizeof this
 * structure and pass &path. Embedded queries keep their fixed prefix; asynchronous
 * requests use their own observer tail. The observer is retained on query admission. */
typedef struct BtsNavigationObservedPathQuery {
    BtsNavigationPathQuery path;
    const BtsNavigationQueryObserver* observer;
    /** ABI 1.47 optional tail. */
    BtsNavigationTraversalCosts costs;
} BtsNavigationObservedPathQuery;

typedef struct BtsNavigationPathPointInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsPathPoint point;
} BtsNavigationPathPointInfo;

typedef struct BtsNavigationPathInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t point_count;
    float cost;
    float length;
    float minimum_clearance;
    uint64_t expanded_nodes;
    uint64_t line_of_sight_checks;
} BtsNavigationPathInfo;

typedef struct BtsNavigationWorldCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
} BtsNavigationWorldCreateInfo;

typedef struct BtsNavigationSnapshotInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t generation;
    uint64_t volume_count;
} BtsNavigationSnapshotInfo;

typedef struct BtsNavigationSchedulerCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t worker_count;
    uint64_t maximum_queued_queries;
    /** ABI 1.46 optional retained event stream. */
    const BtsNavigationEventStream* events;
} BtsNavigationSchedulerCreateInfo;

typedef struct BtsNavigationSchedulerStats {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t queued;
    uint64_t running;
    uint64_t submitted;
    uint64_t completed;
    uint64_t cancelled;
    uint64_t timed_out;
    uint64_t rejected;
    uint64_t queue_high_watermark;
    uint64_t total_queue_wait_nanoseconds;
    uint64_t total_execution_nanoseconds;
} BtsNavigationSchedulerStats;

typedef struct BtsNavigationAsyncQuery {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationPathQuery path;
    int32_t priority;
    uint64_t maximum_queue_wait_milliseconds;
    uint64_t maximum_runtime_milliseconds;
    /** ABI 1.44 optional tail, independently retained by queued queries. */
    const BtsNavigationQueryObserver* observer;
    /** ABI 1.47 optional tail. */
    BtsNavigationTraversalCosts costs;
} BtsNavigationAsyncQuery;
/** ABI 1.34 uses struct version 2 for the enlarged embedded path. Version 1 callers
 * retain the
 * ABI 1.33 (184-byte path, 216-byte async query) layout, including extensions. */

typedef uint32_t BtsNavigationQueryState;
enum {
    BTS_NAVIGATION_QUERY_REJECTED = 0,
    BTS_NAVIGATION_QUERY_QUEUED = 1,
    BTS_NAVIGATION_QUERY_RUNNING = 2,
    BTS_NAVIGATION_QUERY_SUCCEEDED = 3,
    BTS_NAVIGATION_QUERY_FAILED = 4,
    BTS_NAVIGATION_QUERY_CANCELLED = 5,
    BTS_NAVIGATION_QUERY_TIMED_OUT = 6
};

typedef struct BtsNavigationTrajectorySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float agent_radius;
    float tangent_scale;
    float maximum_chord_length;
    float maximum_curve_deviation;
    uint64_t maximum_samples;
    uint64_t maximum_repair_iterations;
} BtsNavigationTrajectorySettings;

typedef struct BtsNavigationTrajectoryInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    float length;
    uint64_t segment_count;
    uint64_t sample_count;
    uint64_t volume_revision;
} BtsNavigationTrajectoryInfo;

typedef struct BtsNavigationTrajectorySample {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 position;
    BtsVec3 tangent;
    BtsVec3 facing;
    float distance;
    float normalized_distance;
    float curvature;
    uint64_t segment;
} BtsNavigationTrajectorySample;

/** Policy for an Engine's active Ground motion plan. Fitting radius is additional baked clearance.
 */
enum BtsSmoothingMode {
    BTS_SMOOTHING_LINEAR = 0,
    BTS_SMOOTHING_CUBIC_HERMITE = 1,
    BTS_SMOOTHING_COORDINATE_SEARCH_HERMITE = 2,
    BTS_SMOOTHING_CENTRIPETAL_CATMULL_ROM = 3,
    BTS_SMOOTHING_GRADIENT_DESCENT_HERMITE = 4,
    BTS_SMOOTHING_GRADIENT_DESCENT_CATMULL_ROM = 5,
    BTS_SMOOTHING_COORDINATE_SEARCH_CATMULL_ROM = 6,
    BTS_SMOOTHING_COORDINATE_SEARCH_POLYLINE = 7,
    BTS_SMOOTHING_GRADIENT_DESCENT_POLYLINE = 8,
    BTS_SMOOTHING_NATURAL_CUBIC_SPLINE = 9,
    BTS_SMOOTHING_COORDINATE_SEARCH_NATURAL_SPLINE = 10,
    BTS_SMOOTHING_GRADIENT_DESCENT_NATURAL_SPLINE = 11,
    BTS_SMOOTHING_ROUNDED = BTS_SMOOTHING_CUBIC_HERMITE,
    BTS_SMOOTHING_COMFORT = BTS_SMOOTHING_COORDINATE_SEARCH_HERMITE
};

/** Soft preferences for collision-certified motion, independent of the provider domain. */
typedef struct BtsSmoothingSettings {
    uint32_t mode;
    float maximum_knot_offset;
    float preferred_clearance;
    float curvature_weight;
    float clearance_weight;
    uint32_t iterations;
} BtsSmoothingSettings;

/** Retained host proposal; same knot count and exact endpoints, certified by the common fitter. */
typedef struct BtsSmoothingStrategy BtsSmoothingStrategy;
typedef struct BtsSmoothingContext {
    uint32_t struct_size, struct_version;
    uint64_t domain, source, revision;
    float agent_radius;
    BtsSmoothingSettings settings;
    const BtsVec3* source_knots;
    uint64_t knot_count;
} BtsSmoothingContext;
typedef BtsNavigationStatus(BTS_NATIVE_CALL* BtsSmoothingPropose)(void*, const BtsSmoothingContext*, BtsVec3*);
typedef struct BtsSmoothingStrategySettings {
    uint32_t struct_size, struct_version;
    void* user_data;
    BtsSmoothingPropose propose;
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsSmoothingStrategySettings;
#define BTS_SMOOTHING_STRATEGY_SETTINGS_INIT {sizeof(BtsSmoothingStrategySettings), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_smoothing_strategy_create(const BtsSmoothingStrategySettings*, BtsSmoothingStrategy**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_smoothing_strategy_destroy(BtsSmoothingStrategy*);


typedef struct BtsRoutePreferences {
    float extra_clearance;
    float clearance_weight;
    float slope_weight;
    float action_weight;
} BtsRoutePreferences;

typedef struct BtsMotionPlanSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationTrajectorySettings fitting;
    uint64_t maximum_steering_refinements;
    /** Additional vertical allowance beyond the corridor's recorded raster resolution. */
    float maximum_surface_deviation;
    /** Selected triangle cap; cross-snapshot pair checks are bounded to three times this value. */
    uint64_t maximum_corridor_triangles;
    /** ABI 1.30 tail; old policies keep rounded fitting. */
    BtsSmoothingSettings smoothing;
    BtsRoutePreferences routing;
} BtsMotionPlanSettings;

typedef struct BtsMovementControllerSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float waypoint_tolerance;
    float look_ahead_distance;
    float slowdown_distance;
    float minimum_progress_distance;
    float stall_timeout_seconds;
    float maximum_progress_sample_seconds;
    /** ABI 1.18 tail; omitted older prefixes receive the canonical native policy. */
    BtsMotionPlanSettings motion_plan;
    /** ABI 1.38 optional tail; retained by the created controller/agent. */
    const BtsSmoothingStrategy* custom_smoothing;
    /** ABI 1.86: bounded physical forecast; zero disables, omitted tail uses native default. */
    uint64_t maximum_prediction_steps;
    /** ABI 1.116: final arrival radius; zero preserves waypoint_tolerance. */
    float arrival_tolerance;
} BtsMovementControllerSettings;

typedef int32_t BtsNavigationProgressStatus;
enum {
    BTS_NAVIGATION_PROGRESSING = 0,
    BTS_NAVIGATION_STALLED = 1
};

typedef struct BtsMovementProgress {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t path_point_index;
    float seconds_without_progress;
    float reference_remaining_distance;
    BtsNavigationProgressStatus status;
} BtsMovementProgress;

/** Physical support reported by the host, never inferred from geometric proximity. */
typedef uint32_t BtsNavigationSupportState;
enum {
    BTS_NAVIGATION_SUPPORT_UNKNOWN = 0,
    BTS_NAVIGATION_SUPPORT_UNSUPPORTED = 1,
    BTS_NAVIGATION_SUPPORT_SUPPORTED = 2
};

typedef struct BtsActionTrajectory BtsActionTrajectory;
typedef struct BtsNavigationPlayback BtsNavigationPlayback;

typedef struct BtsMovementState {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 position;
    BtsVec3 velocity;
    BtsVec3 acceleration;
    BtsVec3 forward;
    BtsVec3 up;
    /** ABI 1.28 tail. Missing data means unknown, not supported. */
    BtsNavigationSupportState support;
} BtsMovementState;

typedef struct BtsMovementCommand {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 desired_direction;
    BtsVec3 desired_velocity;
    BtsVec3 desired_acceleration;
    BtsVec3 desired_jerk;
    BtsVec3 desired_forward;
    BtsVec3 desired_up;
    BtsVec3 target;
    float desired_speed;
    float remaining_distance;
    uint64_t path_point_index;
    uint32_t reached_path_end;
    uint32_t valid;
} BtsMovementCommand;

typedef int32_t BtsGroundRegionPartitioning;
enum {
    BTS_GROUND_REGION_PARTITIONING_WATERSHED = 0,
    BTS_GROUND_REGION_PARTITIONING_MONOTONE = 1,
    BTS_GROUND_REGION_PARTITIONING_LAYERS = 2
};

typedef struct BtsGroundNavigationSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float cell_size;
    float cell_height;
    float maximum_walkable_slope_degrees;
    float agent_height;
    float agent_radius;
    float maximum_climb;
    float maximum_edge_length;
    float maximum_edge_error;
    int32_t minimum_region_size;
    int32_t merged_region_size;
    int32_t maximum_vertices_per_polygon;
    float detail_sample_distance;
    float detail_sample_maximum_error;
    int32_t span_merge_threshold;
    uint64_t maximum_triangles;
    uint64_t maximum_cell_count;
    uint64_t maximum_path_polygons;
    uint64_t maximum_straight_path_points;
    float maximum_jump_rise;
    float maximum_jump_distance;
    uint64_t maximum_generated_links;
    float maximum_fall_distance;
    uint64_t candidate_link_oversampling;
    uint64_t maximum_candidate_links;
    uint64_t maximum_rejected_link_diagnostics;
    BtsGroundRegionPartitioning region_partitioning;
    uint64_t maximum_inspection_cells;
} BtsGroundNavigationSettings;

/** Native-owned Ground partitioning and progressive publication policy. */
typedef struct BtsGroundStreamingSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float tile_size;
    float tile_border;
    float coarse_cell_scale;
    uint64_t maximum_tiles;
    uint64_t maximum_input_triangles;
    uint64_t maximum_triangle_references;
    uint32_t asynchronous_refinement;
    float minimum_agent_radius;
    float maximum_agent_radius;
    float traversal_cost_scale;
    uint32_t detail_level;
    uint32_t reserved;
    uint64_t maximum_cached_paths;
} BtsGroundStreamingSettings;

/** Observable result of synchronizing one authoritative geometry snapshot. */
typedef struct BtsGroundStreamingUpdate {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t revision;
    uint64_t input_triangle_count;
    uint64_t active_tile_count;
    uint64_t unchanged_tile_count;
    uint64_t rebuilt_tile_count;
    uint64_t removed_tile_count;
    uint64_t pending_refinement_count;
    uint64_t partition_nanoseconds;
    uint64_t coarse_build_nanoseconds;
    uint64_t publication_nanoseconds;
    uint64_t total_nanoseconds;
} BtsGroundStreamingUpdate;

/** Current published Ground resolution and last background outcome. Counts are a native snapshot;
 * a successful read does not imply successful refinement. Nonzero pending means an unfinished
 * batch. Coarse tiles remain usable on failure; no geometry capture or job wait occurs here. */
typedef struct BtsGroundStreamingState {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t revision;
    uint64_t active_tile_count;
    uint64_t coarse_tile_count;
    uint64_t pending_refinement_count;
    BtsNavigationStatus refinement_status;
} BtsGroundStreamingState;

typedef struct BtsGroundNavigationInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsAabb bounds;
    int32_t width;
    int32_t depth;
    uint64_t triangle_count;
    uint64_t walkable_triangle_count;
    uint64_t span_count;
    uint64_t polygon_count;
    uint64_t generated_link_count;
    uint64_t geometry_nanoseconds;
    uint64_t rasterization_nanoseconds;
    uint64_t regions_nanoseconds;
    uint64_t contours_nanoseconds;
    uint64_t polygon_mesh_nanoseconds;
    uint64_t detail_mesh_nanoseconds;
    uint64_t links_nanoseconds;
    uint64_t navigation_data_nanoseconds;
    uint64_t total_nanoseconds;
} BtsGroundNavigationInfo;

typedef int32_t BtsGroundDebugQueryState;
enum {
    BTS_GROUND_DEBUG_QUERY_NONE = 0,
    BTS_GROUND_DEBUG_QUERY_START_PROJECTION_FAILED = 1,
    BTS_GROUND_DEBUG_QUERY_GOAL_PROJECTION_FAILED = 2,
    BTS_GROUND_DEBUG_QUERY_CORRIDOR_FAILED = 3,
    BTS_GROUND_DEBUG_QUERY_CORRIDOR_PARTIAL = 4,
    BTS_GROUND_DEBUG_QUERY_BUDGET_EXCEEDED = 5,
    BTS_GROUND_DEBUG_QUERY_PATH_EXTRACTION_FAILED = 6,
    BTS_GROUND_DEBUG_QUERY_SUCCESS = 7
};

typedef int32_t BtsGroundPathExtractionFailure;
enum {
    BTS_GROUND_EXTRACTION_NONE = 0,
    BTS_GROUND_EXTRACTION_STRAIGHT_PATH_QUERY = 1,
    BTS_GROUND_EXTRACTION_STRAIGHT_PATH_PARTIAL = 2,
    BTS_GROUND_EXTRACTION_STRAIGHT_PATH_POINT_BUDGET = 3,
    BTS_GROUND_EXTRACTION_EMPTY_STRAIGHT_PATH = 4,
    BTS_GROUND_EXTRACTION_UNRESOLVED_OFF_MESH_CONNECTION = 5,
    BTS_GROUND_EXTRACTION_OFF_MESH_ENDPOINT = 6,
    BTS_GROUND_EXTRACTION_TRAVERSAL_ENVELOPE = 7,
    BTS_GROUND_EXTRACTION_SURFACE_PROJECTION = 8,
    BTS_GROUND_EXTRACTION_VERTICAL_DISCONTINUITY = 9,
    BTS_GROUND_EXTRACTION_OUTPUT_POINT_BUDGET = 10
};

typedef uint32_t BtsGroundDebugPolygonFlags;
enum {
    BTS_GROUND_DEBUG_POLYGON_EXPLORED = UINT32_C(1) << 0U,
    BTS_GROUND_DEBUG_POLYGON_CORRIDOR = UINT32_C(1) << 1U,
    BTS_GROUND_DEBUG_POLYGON_START = UINT32_C(1) << 2U,
    BTS_GROUND_DEBUG_POLYGON_GOAL = UINT32_C(1) << 3U,
    BTS_GROUND_DEBUG_POLYGON_FRONTIER = UINT32_C(1) << 4U
};

typedef uint32_t BtsGroundDebugLinkFlags;
enum {
    BTS_GROUND_DEBUG_LINK_BIDIRECTIONAL = UINT32_C(1) << 0U,
    BTS_GROUND_DEBUG_LINK_CORRIDOR = UINT32_C(1) << 1U,
    BTS_GROUND_DEBUG_LINK_START_ATTACHED = UINT32_C(1) << 2U,
    BTS_GROUND_DEBUG_LINK_END_ATTACHED = UINT32_C(1) << 3U,
    BTS_GROUND_DEBUG_LINK_ATTACHMENT_KNOWN = UINT32_C(1) << 4U
};

enum {
    BTS_GROUND_DEBUG_MAX_POLYGON_VERTICES = 6
};

typedef struct BtsGroundDebugSnapshotInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsGroundDebugQueryState query_state;
    uint32_t has_projected_start;
    uint32_t has_projected_goal;
    BtsGroundPathExtractionFailure extraction_failure;
    BtsVec3 query_start;
    BtsVec3 query_goal;
    BtsVec3 projected_start;
    BtsVec3 projected_goal;
    uint64_t tile_count;
    uint64_t polygon_count;
    uint64_t link_count;
    uint64_t corridor_polygon_count;
} BtsGroundDebugSnapshotInfo;

typedef struct BtsGroundDebugTile {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsAabb bounds;
    int32_t grid_x;
    int32_t grid_y;
    int32_t layer;
    uint32_t reserved;
    uint64_t first_polygon;
    uint64_t polygon_count;
} BtsGroundDebugTile;

typedef struct BtsGroundDebugPolygon {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 vertices[BTS_GROUND_DEBUG_MAX_POLYGON_VERTICES];
    uint64_t reference;
    uint32_t vertex_count;
    BtsGroundDebugPolygonFlags flags;
    uint32_t area;
    uint32_t reserved;
} BtsGroundDebugPolygon;

typedef struct BtsGroundDebugLink {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 start;
    BtsVec3 end;
    float radius;
    uint32_t identifier;
    BtsGroundDebugLinkFlags flags;
    uint32_t reserved;
} BtsGroundDebugLink;

/** Stale-safe identity of a region or agent owned by one navigation engine. */
typedef struct BtsNavigationEngineHandle {
    uint32_t index;
    uint32_t generation;
} BtsNavigationEngineHandle;

typedef int32_t BtsNavigationEngineAgentState;
enum {
    BTS_NAVIGATION_ENGINE_AGENT_UNKNOWN = 0,
    BTS_NAVIGATION_ENGINE_AGENT_IDLE = 1,
    BTS_NAVIGATION_ENGINE_AGENT_MOVING = 2,
    BTS_NAVIGATION_ENGINE_AGENT_TRAVERSING = 3,
    BTS_NAVIGATION_ENGINE_AGENT_SUCCEEDED = 4,
    BTS_NAVIGATION_ENGINE_AGENT_FAILED = 5,
    BTS_NAVIGATION_ENGINE_AGENT_CANCELLED = 6,
    BTS_NAVIGATION_ENGINE_AGENT_AWAITING_PATH = 7
};

typedef int32_t BtsNavigationEngineRequestState;
enum {
    BTS_NAVIGATION_ENGINE_REQUEST_INVALID = 0,
    BTS_NAVIGATION_ENGINE_REQUEST_QUEUED = 1,
    BTS_NAVIGATION_ENGINE_REQUEST_RUNNING = 2,
    BTS_NAVIGATION_ENGINE_REQUEST_SUCCEEDED = 3,
    BTS_NAVIGATION_ENGINE_REQUEST_FAILED = 4,
    BTS_NAVIGATION_ENGINE_REQUEST_CANCELLED = 5
};

typedef int32_t BtsNavigationTemporaryObstacleState;
enum {
    BTS_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT = 0,
    BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING = 1,
    BTS_NAVIGATION_TEMPORARY_OBSTACLE_INTEGRATED = 2
};

/** Product-level engine policy. */
typedef struct BtsNavigationEngineCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_diagnostic_records;
    uint64_t worker_count;
    uint64_t maximum_queued_jobs;
    uint64_t maximum_cached_paths;
    int32_t local_rebuild_priority;
    int32_t near_agent_priority_boost;
    float near_agent_distance;
    float stationary_obstacle_speed;
    float stationary_obstacle_seconds;
    float temporary_obstacle_padding;
    /** Retained path-cache payload shared by all Engine regions; zero disables caching. */
    uint64_t maximum_cached_path_bytes;
    /** Shared cache/Ground/baked/query-pool/owned-plan/corridor/action-execution/registered-link
     * payload, plus multi-domain/Surface and SVO fine/coarse search/reconstruction scratch admitted
     * before allocation. World projection scratch participates; neighbour output is caller-owned.
     * Includes registry/graph index and checkpoint containers. Excludes owner/control-block
     * overhead, generation-report/export buffers, nested paths/results, clearance caches,
     * constraint implementations and other provider/build/fitting scratch. Not a process RSS limit.
     * A ceiling below empty-container storage may refuse engine creation with OUT_OF_MEMORY.
     */
    uint64_t maximum_retained_bytes;
} BtsNavigationEngineCreateInfo;

/** Geometry welding, slope and work budgets for a surface provider. */
typedef struct BtsSurfaceNavigationSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float maximum_projection_distance;
    float edge_weld_tolerance;
    float maximum_normal_angle_degrees;
    float normal_change_cost;
    uint64_t maximum_triangles;
    uint64_t maximum_edges;
} BtsSurfaceNavigationSettings;

/** Region identity and immutable build metadata returned by the engine. */
typedef struct BtsNavigationEngineRegionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationEngineHandle handle;
    uint64_t domain;
    BtsAabb bounds;
} BtsNavigationEngineRegionInfo;

/** Borrowed input/output buffers for one atomic Ground LOD level. Initialize all structures;
 * buffers must not alias. The request is passed through a pointer array, not a fixed ABI stride.
 */
typedef struct BtsGroundLodLevelRequest {
    uint32_t struct_size;
    uint32_t struct_version;
    const BtsGroundNavigationSettings* ground;
    const BtsGroundStreamingSettings* streaming;
    BtsNavigationEngineRegionInfo* output_region;
    BtsGroundStreamingUpdate* output_update;
} BtsGroundLodLevelRequest;

/** Last phase reached by an atomic Ground LOD build. */
typedef uint32_t BtsGroundLodStage;
enum {
    BTS_GROUND_LOD_VALIDATION = 0,
    BTS_GROUND_LOD_CAPTURE = 1,
    BTS_GROUND_LOD_BUILD = 2,
    BTS_GROUND_LOD_PUBLICATION = 3,
    BTS_GROUND_LOD_COMPLETE = 4
};

/** Batch diagnostics. UINT64_MAX means the failure is not specific to one level.
 * Attempted updates form a prefix and include the failed build, when any.
 */
typedef struct BtsGroundLodResultInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsGroundLodStage stage;
    uint32_t reserved;
    uint64_t failed_level;
    uint64_t attempted_level_count;
    uint64_t input_triangle_count;
} BtsGroundLodResultInfo;

#define BTS_GROUND_LOD_LEVEL_REQUEST_INIT                                                          \
    {sizeof(BtsGroundLodLevelRequest), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
#define BTS_GROUND_LOD_RESULT_INFO_INIT                                                            \
    {sizeof(BtsGroundLodResultInfo),                                                               \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_GROUND_LOD_VALIDATION,                                                                    \
     0,                                                                                            \
     UINT64_MAX,                                                                                   \
     0,                                                                                            \
     0}

/** Kinematic model used while traversing an explicit engine connection. */
typedef int32_t BtsNavigationTransitionMotion;
enum {
    BTS_NAVIGATION_TRANSITION_UNCONSTRAINED = 0,
    BTS_NAVIGATION_TRANSITION_BALLISTIC = 1,
    BTS_NAVIGATION_TRANSITION_GUIDED = 2
};

/** Complete explicit connection between two engine-owned navigation regions. */
typedef struct BtsNavigationConnection {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationEngineHandle from_region;
    BtsNavigationEngineHandle to_region;
    BtsVec3 entry;
    BtsVec3 exit;
    uint64_t action;
    uint64_t user_data;
    float traversal_cost;
    uint32_t bidirectional;
    uint32_t enabled;
    BtsNavigationTransitionMotion motion;
    BtsVec3 entry_direction;
    BtsVec3 exit_direction;
    float direction_tolerance_radians;
    float minimum_speed;
    float maximum_speed;
    float duration;
    BtsVec3 gravity;
    const BtsVec3* guide_points;
    uint64_t guide_point_count;
} BtsNavigationConnection;

/** Fixed identity of the immutable collision snapshot and policy supplied by the host. */
typedef struct BtsTrajectoryConstraintStamp {
    uint64_t domain;
    uint64_t source;
    uint64_t revision;
} BtsTrajectoryConstraintStamp;

/** Borrowed synchronous collision oracle. Initialize with BTS_TRAJECTORY_CONSTRAINT_INIT.
 * All callbacks run on the calling thread and must return SUCCESS after writing their output.
 * Contains/sweep write exactly 0 (reject) or 1 (allow). Sweep certifies the ENTIRE swept sphere,
 * including endpoints; unknown space must be rejected. Stamp must change if data/policy changes.
 * No callbacks, data pointers, or output pointers are retained after the connection call.
 * Callbacks must not throw across C or destroy the engine executing the call. Failure aborts
 * publication. This certifies the supplied geometry, not physical contact or future edits.
 */
typedef struct BtsTrajectoryConstraint {
    uint32_t struct_size;
    uint32_t struct_version;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* stamp)(void*, BtsTrajectoryConstraintStamp*);
    BtsNavigationStatus(BTS_NATIVE_CALL* contains)(void*, const BtsVec3*, uint32_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* permits_segment)(
        void*, const BtsVec3*, const BtsVec3*, float, uint32_t*);
    /** Optional ABI 1.66 soft score in [0,horizon]; null uses native bounded probes. */
    BtsNavigationStatus(BTS_NATIVE_CALL* preferred_room)(
        void*, const BtsVec3*, float, float, float*);
} BtsTrajectoryConstraint;

#define BTS_TRAJECTORY_CONSTRAINT_INIT                                                             \
    {sizeof(BtsTrajectoryConstraint), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL, NULL}

/** Accepted movement request metadata. */
typedef struct BtsNavigationEngineStartInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t request_id;
    BtsNavigationStatus path_status;
    uint32_t reserved;
} BtsNavigationEngineStartInfo;

/** One engine update suitable for direct host movement integration. */
typedef struct BtsNavigationEngineFrame {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationEngineHandle agent;
    uint64_t request_id;
    BtsNavigationEngineAgentState state;
    BtsNavigationStatus path_status;
    BtsMovementCommand movement;
    BtsVec3 destination;
    uint64_t segment_index;
    uint64_t segment_count;
    uint32_t has_transition;
    uint32_t reserved;
    BtsMovementProgress progress;
} BtsNavigationEngineFrame;

/** Engine-wide scheduler, automatic-repath and managed-cache counters. */
typedef struct BtsNavigationEngineRuntimeStats {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t queued_jobs;
    uint64_t running_jobs;
    uint64_t submitted_jobs;
    uint64_t completed_jobs;
    uint64_t cancelled_jobs;
    uint64_t automatic_repaths;
    uint64_t local_invalidations;
    uint64_t cached_paths;
    uint64_t cache_hits;
    uint64_t cache_misses;
    uint64_t cache_evictions;
    uint64_t cache_invalidations;
    /** Retained entry/buffer capacities, not allocator metadata or process RSS. */
    uint64_t cache_retained_bytes;
    /** Shared cache/Ground-source/baked-mesh/query-pool/plan/corridor reservations and live
     * multi-domain graph/index/checkpoint storage and query metadata, including live old
     * generations; not process RSS. */
    uint64_t retained_payload_bytes;
} BtsNavigationEngineRuntimeStats;

/** One host-side observation used by automatic stationary-obstacle promotion. */
typedef struct BtsNavigationTemporaryObstacleObservation {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t id;
    BtsAabb bounds;
    float speed;
    float delta_seconds;
    uint32_t enabled;
    uint32_t reserved;
} BtsNavigationTemporaryObstacleObservation;

#define BTS_NATIVE_VERSION_INFO_INIT                                                               \
    {sizeof(BtsNativeVersionInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}
#define BTS_ERROR_INFO_INIT                                                                        \
    {sizeof(BtsErrorInfo), BTS_NATIVE_STRUCT_VERSION_1, BTS_NAVIGATION_SUCCESS, {0}}
#define BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT                                                     \
    {sizeof(BtsNavigationVolumeCreateInfo),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     BTS_CONFIG_VOLUME_BUILD_VOXEL_SIZE,                                                           \
     BTS_CONFIG_VOLUME_BUILD_MAXIMUM_VOXEL_COUNT,                                                  \
     BTS_CONFIG_VOLUME_BUILD_MAXIMUM_DISTANCE_FIELD_VOXEL_COUNT,                                   \
     BTS_CONFIG_VOLUME_BUILD_MAXIMUM_PROPAGATED_DISTANCE,                                          \
     0,                                                                                            \
     BTS_CONFIG_VOLUME_BUILD_OBSTACLE_PADDING}
#define BTS_NAVIGATION_AGENT_PROFILE_INIT                                                          \
    {sizeof(BtsNavigationAgentProfile),                                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     0,                                                                                            \
     NULL,                                                                                         \
     0,                                                                                            \
     0.0F,                                                                                         \
     BTS_CONFIG_RUNTIME_AGENT_HEIGHT,                                                              \
     BTS_CONFIG_RUNTIME_AGENT_MAXIMUM_SPEED,                                                       \
     BTS_CONFIG_RUNTIME_AGENT_MAXIMUM_ACCELERATION,                                                \
     BTS_CONFIG_RUNTIME_AGENT_MAXIMUM_DECELERATION,                                                \
     BTS_CONFIG_RUNTIME_AGENT_MAXIMUM_JERK,                                                        \
     BTS_CONFIG_RUNTIME_AGENT_MAXIMUM_TURN_RATE_RADIANS,                                           \
     0}
#define BTS_NAVIGATION_PATH_QUERY_INIT                                                             \
    {sizeof(BtsNavigationPathQuery),                                                               \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     BTS_CONFIG_PATHFINDING_TRAVERSAL_AGENT_RADIUS,                                                \
     BTS_CONFIG_PATHFINDING_SEARCH_ALGORITHM,                                                      \
     BTS_CONFIG_PATHFINDING_SEARCH_MAXIMUM_EXPANDED_NODES,                                         \
     BTS_CONFIG_PATHFINDING_TRAVERSAL_PREFERRED_CLEARANCE,                                         \
     BTS_CONFIG_PATHFINDING_TRAVERSAL_CLEARANCE_WEIGHT,                                            \
     BTS_CONFIG_PATHFINDING_ROUTING_MAXIMUM_INTER_VOLUME_GAP,                                      \
     BTS_CONFIG_PATHFINDING_SEARCH_ALLOW_PARTIAL,                                                  \
     BTS_CONFIG_PATHFINDING_POST_PROCESS_SMOOTHING_SUBDIVISIONS,                                   \
     {1.0F, 0.0F, 0.0F},                                                                           \
     BTS_CONFIG_PATHFINDING_KINEMATIC_MINIMUM_TURNING_RADIUS,                                      \
     BTS_CONFIG_PATHFINDING_KINEMATIC_MAXIMUM_TURN_RADIANS_PER_STEP,                               \
     BTS_CONFIG_PATHFINDING_KINEMATIC_MAXIMUM_PITCH_RADIANS,                                       \
     BTS_CONFIG_PATHFINDING_KINEMATIC_ALLOW_REVERSE,                                               \
     BTS_CONFIG_PATHFINDING_SEARCH_HEURISTIC,                                                      \
     BTS_CONFIG_PATHFINDING_SEARCH_CONNECTIVITY,                                                   \
     BTS_CONFIG_PATHFINDING_SEARCH_HEURISTIC_WEIGHT,                                               \
     BTS_CONFIG_PATHFINDING_TRAVERSAL_FIXED_TRAVERSAL_COST,                                        \
     BTS_CONFIG_PATHFINDING_POST_PROCESS_SHORTCUT_PATH,                                            \
     BTS_CONFIG_PATHFINDING_POST_PROCESS_COST_TOLERANCE,                                           \
     BTS_CONFIG_PATHFINDING_POST_PROCESS_CORRIDOR_SAMPLE_SPACING,                                  \
     BTS_CONFIG_PATHFINDING_TRAJECTORY_MAXIMUM_SPEED,                                              \
     BTS_CONFIG_PATHFINDING_TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION,                               \
     BTS_CONFIG_PATHFINDING_HIERARCHY_ENABLED,                                                     \
     BTS_CONFIG_PATHFINDING_HIERARCHY_MINIMUM_DISTANCE_VOXELS,                                     \
     BTS_CONFIG_PATHFINDING_HIERARCHY_MAXIMUM_EXPANDED_NODES,                                      \
     BTS_CONFIG_PATHFINDING_KINEMATIC_VERTICAL_MOVEMENT_COST_MULTIPLIER,                           \
     BTS_CONFIG_PATHFINDING_KINEMATIC_REVERSE_COST_MULTIPLIER,                                     \
     BTS_CONFIG_PATHFINDING_KINEMATIC_REQUIRE_GOAL_DIRECTION,                                      \
     {1.0F, 0.0F, 0.0F},                                                                           \
     BTS_CONFIG_PATHFINDING_KINEMATIC_GOAL_DIRECTION_TOLERANCE_RADIANS,                            \
     BTS_CONFIG_PATHFINDING_POST_PROCESS_MAXIMUM_CORRIDOR_CELLS, NULL}
#define BTS_NAVIGATION_PATH_POINT_INFO_INIT                                                        \
    {sizeof(BtsNavigationPathPointInfo),                                                           \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0}}
#define BTS_NAVIGATION_PATH_INFO_INIT                                                              \
    {sizeof(BtsNavigationPathInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0}
#define BTS_NAVIGATION_WORLD_CREATE_INFO_INIT                                                      \
    {sizeof(BtsNavigationWorldCreateInfo), BTS_NATIVE_STRUCT_VERSION_1}
#define BTS_NAVIGATION_SNAPSHOT_INFO_INIT                                                          \
    {sizeof(BtsNavigationSnapshotInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0}
#define BTS_NAVIGATION_SCHEDULER_CREATE_INFO_INIT                                                  \
    {sizeof(BtsNavigationSchedulerCreateInfo),                                                     \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_RUNTIME_SCHEDULER_WORKER_COUNT,                                                    \
     BTS_CONFIG_RUNTIME_SCHEDULER_MAXIMUM_QUEUED_QUERIES,                                          \
     NULL}
#define BTS_NAVIGATION_SCHEDULER_STATS_INIT                                                        \
    {sizeof(BtsNavigationSchedulerStats), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
#define BTS_NAVIGATION_ASYNC_QUERY_INIT                                                            \
    {sizeof(BtsNavigationAsyncQuery),                                                              \
     BTS_NATIVE_STRUCT_VERSION_3,                                                                  \
     BTS_NAVIGATION_PATH_QUERY_INIT,                                                               \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     {0, 0}}
#define BTS_NAVIGATION_TRAJECTORY_SETTINGS_INIT                                                    \
    {sizeof(BtsNavigationTrajectorySettings),                                                      \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_TRAJECTORY_FITTING_AGENT_RADIUS,                                                   \
     BTS_CONFIG_TRAJECTORY_FITTING_TANGENT_SCALE,                                                  \
     BTS_CONFIG_TRAJECTORY_FITTING_MAXIMUM_CHORD_LENGTH,                                           \
     BTS_CONFIG_TRAJECTORY_FITTING_MAXIMUM_CURVE_DEVIATION,                                        \
     BTS_CONFIG_TRAJECTORY_FITTING_MAXIMUM_SAMPLES,                                                \
     BTS_CONFIG_TRAJECTORY_FITTING_MAXIMUM_REPAIR_ITERATIONS}
#define BTS_NAVIGATION_TRAJECTORY_INFO_INIT                                                        \
    {sizeof(BtsNavigationTrajectoryInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
#define BTS_NAVIGATION_TRAJECTORY_SAMPLE_INIT                                                      \
    {sizeof(BtsNavigationTrajectorySample),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_SMOOTHING_SETTINGS_INIT                                                                \
    {BTS_CONFIG_TRAJECTORY_SMOOTHING_MODE,                                                         \
     BTS_CONFIG_TRAJECTORY_SMOOTHING_MAXIMUM_KNOT_OFFSET,                                          \
     BTS_CONFIG_TRAJECTORY_SMOOTHING_PREFERRED_CLEARANCE,                                          \
     BTS_CONFIG_TRAJECTORY_SMOOTHING_CURVATURE_WEIGHT,                                             \
     BTS_CONFIG_TRAJECTORY_SMOOTHING_CLEARANCE_WEIGHT,                                             \
     BTS_CONFIG_TRAJECTORY_SMOOTHING_ITERATIONS}
#define BTS_MOTION_PLAN_SETTINGS_INIT                                                              \
    {sizeof(BtsMotionPlanSettings),                                                                \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_NAVIGATION_TRAJECTORY_SETTINGS_INIT,                                                      \
     BTS_CONFIG_TRAJECTORY_GROUND_MAXIMUM_STEERING_REFINEMENTS,                                    \
     BTS_CONFIG_TRAJECTORY_GROUND_MAXIMUM_SURFACE_DEVIATION,                                       \
     BTS_CONFIG_TRAJECTORY_GROUND_MAXIMUM_CORRIDOR_TRIANGLES,                                      \
     BTS_SMOOTHING_SETTINGS_INIT,                                                                  \
     {0, 0, 0, 0}}
#define BTS_MOVEMENT_CONTROLLER_SETTINGS_INIT                                                      \
    {sizeof(BtsMovementControllerSettings),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_RUNTIME_CONTROLLER_WAYPOINT_TOLERANCE,                                             \
     BTS_CONFIG_RUNTIME_CONTROLLER_LOOK_AHEAD_DISTANCE,                                            \
     BTS_CONFIG_RUNTIME_CONTROLLER_SLOWDOWN_DISTANCE,                                              \
     BTS_CONFIG_RUNTIME_CONTROLLER_MINIMUM_PROGRESS_DISTANCE,                                      \
     BTS_CONFIG_RUNTIME_CONTROLLER_STALL_TIMEOUT_SECONDS,                                          \
     BTS_CONFIG_RUNTIME_CONTROLLER_MAXIMUM_PROGRESS_SAMPLE_SECONDS,                                \
     BTS_MOTION_PLAN_SETTINGS_INIT, NULL, BTS_CONFIG_RUNTIME_CONTROLLER_MAXIMUM_PREDICTION_STEPS, \
     BTS_CONFIG_RUNTIME_CONTROLLER_ARRIVAL_TOLERANCE}
#define BTS_MOVEMENT_PROGRESS_INIT                                                                 \
    {sizeof(BtsMovementProgress), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, BTS_NAVIGATION_PROGRESSING}
#define BTS_MOVEMENT_STATE_INIT                                                                    \
    {sizeof(BtsMovementState),                                                                     \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {1, 0, 0},                                                                                    \
     {0, 0, 1},                                                                                    \
     BTS_NAVIGATION_SUPPORT_UNKNOWN}
#define BTS_MOVEMENT_COMMAND_INIT                                                                  \
    {sizeof(BtsMovementCommand),                                                                   \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_GROUND_NAVIGATION_SETTINGS_INIT                                                        \
    {sizeof(BtsGroundNavigationSettings),                                                          \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_GROUND_RASTER_CELL_SIZE,                                                           \
     BTS_CONFIG_GROUND_RASTER_CELL_HEIGHT,                                                         \
     BTS_CONFIG_GROUND_RASTER_MAXIMUM_WALKABLE_SLOPE_DEGREES,                                      \
     BTS_CONFIG_GROUND_AGENT_HEIGHT,                                                               \
     BTS_CONFIG_GROUND_AGENT_RADIUS,                                                               \
     BTS_CONFIG_GROUND_TRAVERSAL_MAXIMUM_CLIMB,                                                    \
     BTS_CONFIG_GROUND_POLYGONIZATION_MAXIMUM_EDGE_LENGTH,                                         \
     BTS_CONFIG_GROUND_POLYGONIZATION_MAXIMUM_EDGE_ERROR,                                          \
     BTS_CONFIG_GROUND_POLYGONIZATION_MINIMUM_REGION_SIZE,                                         \
     BTS_CONFIG_GROUND_POLYGONIZATION_MERGED_REGION_SIZE,                                          \
     BTS_CONFIG_GROUND_POLYGONIZATION_MAXIMUM_VERTICES_PER_POLYGON,                                \
     BTS_CONFIG_GROUND_DETAIL_SAMPLE_DISTANCE,                                                     \
     BTS_CONFIG_GROUND_DETAIL_SAMPLE_MAXIMUM_ERROR,                                                \
     BTS_CONFIG_GROUND_RASTER_SPAN_MERGE_THRESHOLD,                                                \
     BTS_CONFIG_GROUND_BUDGET_MAXIMUM_TRIANGLES,                                                   \
     BTS_CONFIG_GROUND_BUDGET_MAXIMUM_CELL_COUNT,                                                  \
     BTS_CONFIG_GROUND_BUDGET_MAXIMUM_PATH_POLYGONS,                                               \
     BTS_CONFIG_GROUND_BUDGET_MAXIMUM_STRAIGHT_PATH_POINTS,                                        \
     BTS_CONFIG_GROUND_TRAVERSAL_MAXIMUM_JUMP_RISE,                                                \
     BTS_CONFIG_GROUND_TRAVERSAL_MAXIMUM_JUMP_DISTANCE,                                            \
     BTS_CONFIG_GROUND_BUDGET_MAXIMUM_GENERATED_LINKS,                                             \
     BTS_CONFIG_GROUND_TRAVERSAL_MAXIMUM_FALL_DISTANCE,                                            \
     BTS_CONFIG_GROUND_BUDGET_CANDIDATE_OVERSAMPLING,                                              \
     BTS_CONFIG_GROUND_BUDGET_MAXIMUM_CANDIDATE_LINKS,                                             \
     BTS_CONFIG_GROUND_DIAGNOSTICS_MAXIMUM_REJECTED_LINKS,                                         \
     BTS_GROUND_REGION_PARTITIONING_WATERSHED,                                                     \
     0}
#define BTS_GROUND_STREAMING_SETTINGS_INIT                                                         \
    {sizeof(BtsGroundStreamingSettings),                                                           \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_GROUND_STREAMING_TILE_SIZE,                                                        \
     BTS_CONFIG_GROUND_STREAMING_TILE_BORDER,                                                      \
     BTS_CONFIG_GROUND_STREAMING_COARSE_CELL_SCALE,                                                \
     BTS_CONFIG_GROUND_STREAMING_MAXIMUM_TILES,                                                    \
     BTS_CONFIG_GROUND_STREAMING_MAXIMUM_INPUT_TRIANGLES,                                          \
     BTS_CONFIG_GROUND_STREAMING_MAXIMUM_TRIANGLE_REFERENCES,                                      \
     1,                                                                                            \
     0.0F,                                                                                         \
     FLT_MAX,                                                                                      \
     1.0F,                                                                                         \
     0,                                                                                            \
     0,                                                                                            \
     BTS_CONFIG_RUNTIME_ENGINE_MAXIMUM_CACHED_PATHS}
#define BTS_GROUND_STREAMING_UPDATE_INIT                                                           \
    {sizeof(BtsGroundStreamingUpdate), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}

#define BTS_GROUND_STREAMING_STATE_INIT                                                            \
    {sizeof(BtsGroundStreamingState),                                                              \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     BTS_NAVIGATION_SUCCESS}
#define BTS_GROUND_NAVIGATION_INFO_INIT                                                            \
    {sizeof(BtsGroundNavigationInfo),                                                              \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_GROUND_DEBUG_SNAPSHOT_INFO_INIT                                                        \
    {sizeof(BtsGroundDebugSnapshotInfo),                                                           \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_GROUND_DEBUG_QUERY_NONE,                                                                  \
     BTS_GROUND_EXTRACTION_NONE,                                                                   \
     0,                                                                                            \
     0,                                                                                            \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_GROUND_DEBUG_TILE_INIT                                                                 \
    {sizeof(BtsGroundDebugTile),                                                                   \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_GROUND_DEBUG_POLYGON_INIT                                                              \
    {sizeof(BtsGroundDebugPolygon),                                                                \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},                           \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_GROUND_DEBUG_LINK_INIT                                                                 \
    {sizeof(BtsGroundDebugLink), BTS_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, 0, 0, 0, 0}
#define BTS_NAVIGATION_ENGINE_HANDLE_INVALID {UINT32_MAX, 0}
#define BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT                                                     \
    {sizeof(BtsNavigationEngineCreateInfo),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_RUNTIME_ENGINE_MAXIMUM_DIAGNOSTIC_RECORDS,                                         \
     BTS_CONFIG_RUNTIME_SCHEDULER_WORKER_COUNT,                                                    \
     BTS_CONFIG_RUNTIME_SCHEDULER_MAXIMUM_QUEUED_QUERIES,                                          \
     BTS_CONFIG_RUNTIME_ENGINE_MAXIMUM_CACHED_PATHS,                                               \
     BTS_CONFIG_RUNTIME_ENGINE_LOCAL_REBUILD_PRIORITY,                                             \
     BTS_CONFIG_RUNTIME_ENGINE_NEAR_AGENT_PRIORITY_BOOST,                                          \
     BTS_CONFIG_RUNTIME_ENGINE_NEAR_AGENT_DISTANCE,                                                \
     BTS_CONFIG_RUNTIME_ENGINE_STATIONARY_OBSTACLE_SPEED,                                          \
     BTS_CONFIG_RUNTIME_ENGINE_STATIONARY_OBSTACLE_SECONDS,                                        \
     BTS_CONFIG_RUNTIME_ENGINE_TEMPORARY_OBSTACLE_PADDING,                                         \
     BTS_CONFIG_RUNTIME_ENGINE_MAXIMUM_CACHED_PATH_BYTES,                                          \
     BTS_CONFIG_RUNTIME_ENGINE_MAXIMUM_RETAINED_BYTES}
#define BTS_SURFACE_NAVIGATION_SETTINGS_INIT                                                       \
    {sizeof(BtsSurfaceNavigationSettings),                                                         \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     1.0F,                                                                                         \
     0.0001F,                                                                                      \
     100.0F,                                                                                       \
     0.25F,                                                                                        \
     UINT64_C(100000),                                                                             \
     UINT64_C(500000)}
#define BTS_NAVIGATION_ENGINE_REGION_INFO_INIT                                                     \
    {                                                                                              \
        sizeof(BtsNavigationEngineRegionInfo), BTS_NATIVE_STRUCT_VERSION_1,                        \
            BTS_NAVIGATION_ENGINE_HANDLE_INVALID, 0, {                                             \
            {0, 0, 0}, {0, 0, 0}                                                                   \
        }                                                                                          \
    }
#define BTS_NAVIGATION_CONNECTION_INIT                                                             \
    {sizeof(BtsNavigationConnection),                                                              \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_NAVIGATION_ENGINE_HANDLE_INVALID,                                                         \
     BTS_NAVIGATION_ENGINE_HANDLE_INVALID,                                                         \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0.0F,                                                                                         \
     1,                                                                                            \
     1,                                                                                            \
     BTS_NAVIGATION_TRANSITION_UNCONSTRAINED,                                                      \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     3.14159265358979323846F,                                                                      \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     {0, 0, 0},                                                                                    \
     NULL,                                                                                         \
     0}
#define BTS_NAVIGATION_ENGINE_START_INFO_INIT                                                      \
    {sizeof(BtsNavigationEngineStartInfo),                                                         \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     BTS_NAVIGATION_NOT_READY,                                                                     \
     0}
#define BTS_NAVIGATION_ENGINE_FRAME_INIT                                                           \
    {sizeof(BtsNavigationEngineFrame),                                                             \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_NAVIGATION_ENGINE_HANDLE_INVALID,                                                         \
     0,                                                                                            \
     BTS_NAVIGATION_ENGINE_AGENT_UNKNOWN,                                                          \
     BTS_NAVIGATION_NOT_READY,                                                                     \
     BTS_MOVEMENT_COMMAND_INIT,                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     BTS_MOVEMENT_PROGRESS_INIT}
#define BTS_NAVIGATION_ENGINE_RUNTIME_STATS_INIT                                                   \
    {sizeof(BtsNavigationEngineRuntimeStats),                                                      \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT                                         \
    {sizeof(BtsNavigationTemporaryObstacleObservation),                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     1,                                                                                            \
     0}

/** @name Version discovery and diagnostics
 * @{ */
// Strict C requires an explicit void parameter list for this public prototype.
// NOLINTNEXTLINE(modernize-redundant-void-arg)
BTS_NATIVE_API uint32_t BTS_NATIVE_CALL bts_native_api_version(void);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_native_get_version(BtsNativeVersionInfo* version_info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_last_error(BtsErrorInfo* error);
/** @} */

/** @name Volume construction and incremental occupancy
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_create(
    const BtsNavigationVolumeCreateInfo* create_info, BtsNavigationVolume** output_volume);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_create_empty(
    BtsAabb bounds, float voxel_size, uint64_t maximum_voxels, BtsNavigationVolume** output_volume);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_volume_destroy(BtsNavigationVolume* volume);
BTS_NATIVE_API uint64_t BTS_NATIVE_CALL bts_navigation_volume_id(const BtsNavigationVolume* volume);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, int32_t x, int32_t y, int32_t z, int occupied);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_volume_replace_occupied(BtsNavigationVolume* volume,
                                       const BtsAabb* area,
                                       const BtsInt3* occupied_coordinates,
                                       uint64_t occupied_count,
                                       uint64_t* output_changed_count);
/** @} */

/** @name Synchronous path queries and owned path results
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_find_path(const BtsNavigationVolume* volume,
                         BtsVec3 start,
                         BtsVec3 goal,
                         float agent_radius,
                         BtsNavigationPath** output_path);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_find(const BtsNavigationVolume* volume,
                         const BtsNavigationPathQuery* query,
                         BtsNavigationPath** output_path);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_path_destroy(BtsNavigationPath* path);
BTS_NATIVE_API size_t BTS_NATIVE_CALL
bts_navigation_path_point_count(const BtsNavigationPath* path);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_get_count(const BtsNavigationPath* path, uint64_t* output_count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_point(const BtsNavigationPath* path, size_t index, BtsPathPoint* output_point);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_get_point(
    const BtsNavigationPath* path, uint64_t index, BtsNavigationPathPointInfo* output_point);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_get_info(const BtsNavigationPath* path, BtsNavigationPathInfo* output_info);
/** @} */

/** @name Atomic worlds and immutable snapshots
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_create(
    const BtsNavigationWorldCreateInfo* create_info, BtsNavigationWorld** output_world);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_world_destroy(BtsNavigationWorld* world);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_add_volume(BtsNavigationWorld* world, const BtsNavigationVolume* volume);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_remove_volume(BtsNavigationWorld* world, uint64_t volume_id);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_capture_snapshot(
    const BtsNavigationWorld* world, BtsNavigationSnapshot** output_snapshot);

BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_snapshot_destroy(BtsNavigationSnapshot* snapshot);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_snapshot_get_info(
    const BtsNavigationSnapshot* snapshot, BtsNavigationSnapshotInfo* output_info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_snapshot_find_path(const BtsNavigationSnapshot* snapshot,
                                  const BtsNavigationPathQuery* query,
                                  BtsNavigationPath** output_path);
/** @} */

/** @name Asynchronous scheduler and cancellable query handles
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_scheduler_create(
    const BtsNavigationSchedulerCreateInfo* create_info, BtsNavigationScheduler** output_scheduler);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_scheduler_destroy(BtsNavigationScheduler* scheduler);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_scheduler_get_stats(
    const BtsNavigationScheduler* scheduler, BtsNavigationSchedulerStats* output_stats);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_scheduler_submit(BtsNavigationScheduler* scheduler,
                                const BtsNavigationSnapshot* snapshot,
                                const BtsNavigationAsyncQuery* query,
                                BtsNavigationQuery** output_query);

BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_query_destroy(BtsNavigationQuery* query);
BTS_NATIVE_API uint64_t BTS_NATIVE_CALL bts_navigation_query_id(const BtsNavigationQuery* query);
BTS_NATIVE_API BtsNavigationQueryState BTS_NATIVE_CALL
bts_navigation_query_state(const BtsNavigationQuery* query);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_cancel(BtsNavigationQuery* query);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_wait(BtsNavigationQuery* query, uint64_t timeout_milliseconds);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_get_result(const BtsNavigationQuery* query, BtsNavigationPath** output_path);
/** @} */

/** @name Continuous collision-checked trajectories
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_create(const BtsNavigationPath* path,
                                 const BtsNavigationVolume* volume,
                                 const BtsNavigationTrajectorySettings* settings,
                                 BtsNavigationTrajectory** output_trajectory);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_trajectory_destroy(BtsNavigationTrajectory* trajectory);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_trajectory_get_info(
    const BtsNavigationTrajectory* trajectory, BtsNavigationTrajectoryInfo* output_info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_sample(const BtsNavigationTrajectory* trajectory,
                                 float distance,
                                 BtsNavigationTrajectorySample* output_sample);
/** @} */

/** @name Engine-neutral movement controller
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_create(const BtsNavigationAgentProfile* agent,
                               const BtsMovementControllerSettings* settings,
                               BtsMovementController** output_controller);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_movement_controller_destroy(BtsMovementController* controller);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_path(BtsMovementController* controller, const BtsNavigationPath* path);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_trajectory(BtsMovementController* controller,
                                       const BtsNavigationPath* path,
                                       const BtsNavigationVolume* volume,
                                       const BtsNavigationTrajectorySettings* settings);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_update(BtsMovementController* controller,
                               const BtsMovementState* state,
                               float delta_time,
                               BtsMovementCommand* output_command);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_movement_controller_clear(BtsMovementController* controller);
/** Installs one continuous immutable plan, retaining its constraints independently of the handle.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_set_motion_plan(
    BtsMovementController* controller, const BtsMotionPlan* plan);
/** Isolated continuous MotionPlan controller. NOT_READY if no supported retained plan exists.
 * Shared constraint callbacks must be thread-safe before using the snapshot on another thread. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_snapshot(
    const BtsMovementController* controller, BtsMovementController** output_controller);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_get_progress(
    const BtsMovementController* controller, BtsMovementProgress* output_progress);
/** @} */

/** @name Ground navigation mesh
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_ground_navigation_create(const BtsTriangle* triangles,
                             uint64_t triangle_count,
                             const BtsAabb* bounds,
                             const BtsGroundNavigationSettings* settings,
                             BtsGroundNavigation** output_navigation);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_ground_navigation_destroy(BtsGroundNavigation* navigation);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_navigation_get_info(
    const BtsGroundNavigation* navigation, BtsGroundNavigationInfo* output_info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_ground_navigation_find_path(const BtsGroundNavigation* navigation,
                                const BtsNavigationPathQuery* query,
                                BtsNavigationPath** output_path);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_navigation_capture_debug(
    const BtsGroundNavigation* navigation, BtsGroundDebugSnapshot** output_snapshot);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_ground_debug_snapshot_destroy(BtsGroundDebugSnapshot* snapshot);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_info(
    const BtsGroundDebugSnapshot* snapshot, BtsGroundDebugSnapshotInfo* output_info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_tile(
    const BtsGroundDebugSnapshot* snapshot, uint64_t index, BtsGroundDebugTile* output_tile);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_polygon(
    const BtsGroundDebugSnapshot* snapshot, uint64_t index, BtsGroundDebugPolygon* output_polygon);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_link(
    const BtsGroundDebugSnapshot* snapshot, uint64_t index, BtsGroundDebugLink* output_link);
/** @} */

/** @name High-level navigation engine
 *
 * Engine mutation, navigation and update calls require external serialization. Region and agent
 * handles are meaningful only to the engine that issued them and reject stale generations.
 * @{ */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_create(
    const BtsNavigationEngineCreateInfo* create_info, BtsNavigationEngine** output_engine);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_engine_destroy(BtsNavigationEngine* engine);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_add_volume(BtsNavigationEngine* engine,
                                 const BtsNavigationVolume* volume,
                                 BtsNavigationEngineRegionInfo* output_region);
/** Builds an SVO volume directly from triangle geometry and registers the resulting region. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_volume(BtsNavigationEngine* engine,
                                   const BtsTriangle* triangles,
                                   uint64_t triangle_count,
                                   const BtsNavigationVolumeCreateInfo* settings,
                                   BtsNavigationEngineRegionInfo* output_region);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_surface(BtsNavigationEngine* engine,
                                    const BtsTriangle* triangles,
                                    uint64_t triangle_count,
                                    const BtsSurfaceNavigationSettings* settings,
                                    BtsNavigationEngineRegionInfo* output_region);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground(BtsNavigationEngine* engine,
                                   const BtsTriangle* triangles,
                                   uint64_t triangle_count,
                                   const BtsAabb* bounds,
                                   const BtsGroundNavigationSettings* settings,
                                   BtsNavigationEngineRegionInfo* output_region);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground_stream(BtsNavigationEngine* engine,
                                          const BtsTriangle* triangles,
                                          uint64_t triangle_count,
                                          const BtsAabb* bounds,
                                          const BtsGroundNavigationSettings* ground_settings,
                                          const BtsGroundStreamingSettings* streaming_settings,
                                          BtsNavigationEngineRegionInfo* output_region,
                                          BtsGroundStreamingUpdate* output_update);
/** Polls a live persistent Ground region. Invalid/stale/non-stream handles return INVALID_ARGUMENT;
 * builds without Ground return NOT_SUPPORTED. On failure output fields are unchanged. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_ground_stream_state(const BtsNavigationEngine* engine,
                                              const BtsNavigationEngineHandle* region,
                                              BtsGroundStreamingState* output_state);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_synchronize_ground_stream(
    BtsNavigationEngine* engine,
    const BtsNavigationEngineHandle* region,
    const BtsTriangle* triangles,
    uint64_t triangle_count,
    const BtsAabb* bounds,
    const BtsGroundNavigationSettings* ground_settings,
    const BtsGroundStreamingSettings* streaming_settings,
    BtsGroundStreamingUpdate* output_update);
/** Captures once and publishes every LOD in one native transaction. All pointed-to structures
 * must be initialized. Valid output buffers are cleared before processing. On build/publication
 * failure no level is registered; existing regions remain unchanged. Last-error text and info
 * identify the failure. Successful output regions remain independently removable. Borrowed
 * input is never retained after this synchronous call; optional refinement is native-owned.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground_lod(BtsNavigationEngine* engine,
                                       const BtsTriangle* triangles,
                                       uint64_t triangle_count,
                                       const BtsAabb* bounds,
                                       const BtsGroundLodLevelRequest* const* levels,
                                       uint64_t level_count,
                                       BtsGroundLodResultInfo* output_info);

/** Removes a registered region. Graph publication requires temporary metadata headroom;
 * allocation failure is reported as OUT_OF_MEMORY, never as a C++ exception across this ABI.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_remove_region(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* region);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_connect_regions(
    BtsNavigationEngine* engine, const BtsNavigationConnection* connection, uint64_t* output_link);

/** Validates an exact guided rail and publishes once, preserving all connection metadata.
 * Radius must be finite/nonnegative. Output is zero on failure, including callback failures.
 * Collision is borrowed only for this call; future changes require explicit invalidation.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_connect_guided_regions(BtsNavigationEngine* engine,
                                             const BtsNavigationConnection* connection,
                                             const BtsTrajectoryConstraint* collision,
                                             float agent_radius,
                                             uint64_t* output_link);
/** ABI 1.76: route observation independent of locomotion; flags are strict 0/1. */
typedef struct BtsNavigationObservationSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t no_locomotion;
    uint32_t replan_on_deviation;
    float maximum_deviation;
    float replan_interval_seconds;
} BtsNavigationObservationSettings;
#define BTS_NAVIGATION_OBSERVATION_SETTINGS_INIT                                                   \
    {sizeof(BtsNavigationObservationSettings),                                                     \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     BTS_CONFIG_TRAJECTORY_TRACKING_MAXIMUM_DEVIATION,                                             \
     BTS_CONFIG_RUNTIME_NAVIGATOR_REPLAN_CHECK_INTERVAL}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_agent_create_configured(BtsNavigationEngine* engine,
                                              const BtsNavigationAgentProfile* agent,
                                              const BtsMovementControllerSettings* movement,
                                              const BtsNavigationObservationSettings* observation,
                                              BtsNavigationEngineHandle* output_agent);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_agent_create(BtsNavigationEngine* engine,
                                   const BtsNavigationAgentProfile* agent,
                                   const BtsMovementControllerSettings* movement,
                                   BtsNavigationEngineHandle* output_agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_agent_destroy(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate(BtsNavigationEngine* engine,
                               const BtsNavigationEngineHandle* agent,
                               const BtsVec3* current_position,
                               const BtsVec3* destination,
                               BtsNavigationEngineStartInfo* output_start);
/** Stops the agent and discards its remaining destinations; world maintenance continues. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_cancel(BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_update(BtsNavigationEngine* engine,
                             const BtsNavigationEngineHandle* agent,
                             const BtsMovementState* state,
                             float delta_time,
                             BtsNavigationEngineFrame* output_frame);
/** ABI 1.101: admit a pure host proposal before advancing the external action. Apply
 * proposed only when output_frame->movement.valid; rejection preserves its clock and ack. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_update_action(BtsNavigationEngine* engine,
                                    const BtsNavigationEngineHandle* agent,
                                    uint64_t execution,
                                    uint64_t request,
                                    const BtsMovementState* observed,
                                    const BtsMovementState* proposed,
                                    float delta_time,
                                    BtsNavigationEngineFrame* output_frame);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_status(const BtsNavigationEngine* engine,
                                 const BtsNavigationEngineHandle* agent,
                                 BtsNavigationEngineFrame* output_frame);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_route(const BtsNavigationEngine* engine,
                                const BtsNavigationEngineHandle* agent,
                                BtsNavigationPath** output_path);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_capture_ground_debug(BtsNavigationEngine* engine,
                                           const BtsNavigationEngineHandle* region,
                                           BtsGroundDebugSnapshot** output_snapshot);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_ground_info(const BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* region,
                                      BtsGroundNavigationInfo* output_info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_query(BtsNavigationEngine* engine,
                                     const BtsNavigationEngineHandle* agent,
                                     const BtsNavigationPathQuery* query,
                                     BtsNavigationEngineStartInfo* output_start);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_async(BtsNavigationEngine* engine,
                                     const BtsNavigationEngineHandle* agent,
                                     const BtsVec3* current_position,
                                     const BtsVec3* destination,
                                     BtsNavigationEngineRequest** output_request);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_through(BtsNavigationEngine* engine,
                                       const BtsNavigationEngineHandle* agent,
                                       const BtsVec3* current_position,
                                       const BtsVec3* destinations,
                                       uint64_t destination_count,
                                       BtsNavigationEngineStartInfo* output_start);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_append_destination(BtsNavigationEngine* engine,
                                         const BtsNavigationEngineHandle* agent,
                                         const BtsVec3* destination);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_engine_request_destroy(BtsNavigationEngineRequest* request);
BTS_NATIVE_API uint64_t BTS_NATIVE_CALL
bts_navigation_engine_request_id(const BtsNavigationEngineRequest* request);
BTS_NATIVE_API BtsNavigationEngineRequestState BTS_NATIVE_CALL
bts_navigation_engine_request_state(const BtsNavigationEngineRequest* request);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_request_cancel(BtsNavigationEngineRequest* request);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_request_wait(
    const BtsNavigationEngineRequest* request, uint64_t timeout_milliseconds);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_request_get_result(
    const BtsNavigationEngineRequest* request, BtsNavigationEngineStartInfo* output_start);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_notify_changed(BtsNavigationEngine* engine, const BtsAabb* changed_bounds);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_get_runtime_stats(
    const BtsNavigationEngine* engine, BtsNavigationEngineRuntimeStats* output_stats);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_observe_temporary_obstacle(
    BtsNavigationEngine* engine,
    const BtsNavigationTemporaryObstacleObservation* observation,
    BtsNavigationTemporaryObstacleState* output_state);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_remove_temporary_obstacle(BtsNavigationEngine* engine, uint64_t obstacle_id);
/** @} */

/** A complete provider route owns leaf plans and explicit departures; composite plans have no
 * single curve. */
enum {
    BTS_MOTION_PLAN_INVALID = 0,
    BTS_MOTION_PLAN_CERTIFIED_GROUND = 1,
    BTS_MOTION_PLAN_MISSING_CORRIDOR = 2,
    BTS_MOTION_PLAN_REQUIRES_ACTION_SPLIT = 3,
    BTS_MOTION_PLAN_INCOMPATIBLE_BODY = 4,
    BTS_MOTION_PLAN_INVALID_CORRIDOR = 5,
    BTS_MOTION_PLAN_FITTING_FAILED = 6,
    BTS_MOTION_PLAN_COMPOSITE = 7,
    /** Curve certified against a retained provider snapshot; inspect its domain/revision. */
    BTS_MOTION_PLAN_CERTIFIED_PROVIDER = 8,
    /** Prepared storage failed admission; no executable path or segment. */
    BTS_MOTION_PLAN_BUDGET_EXCEEDED = 9,
    /** Requested discrete following; no smooth curve is claimed. */
    BTS_MOTION_PLAN_DISCRETE = 10
};

/** Stable fitter outcomes, independent of C++ enumeration ordinals. */
enum {
    BTS_TRAJECTORY_FITTING_NOT_ATTEMPTED = 0,
    BTS_TRAJECTORY_FITTING_SUCCESS = 1,
    BTS_TRAJECTORY_FITTING_INVALID_SETTINGS = 2,
    BTS_TRAJECTORY_FITTING_INVALID_PATH = 3,
    BTS_TRAJECTORY_FITTING_NO_COLLISION_FREE_CURVE = 4,
    BTS_TRAJECTORY_FITTING_SAMPLE_BUDGET_EXCEEDED = 5,
    BTS_TRAJECTORY_FITTING_CUSTOM_SMOOTHING_FAILED = 6
};

/** Immutable fitting outcome and domain-neutral identity of the constraint used for fitting.
 * A stamp on a failed fit is diagnostic information, NOT a certificate. When no constraint was
 * submitted, has_constraint_stamp and all identity fields are zero. Ground revision identifies
 * the surface-deviation policy; it is not the revision of the live Minecraft world.
 */
typedef struct BtsMotionPlanDiagnostics {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t fitting_status;
    uint32_t has_constraint_stamp;
    uint64_t constraint_domain;
    uint64_t constraint_source;
    uint64_t constraint_revision;
} BtsMotionPlanDiagnostics;

#define BTS_MOTION_PLAN_DIAGNOSTICS_INIT                                                           \
    {sizeof(BtsMotionPlanDiagnostics),                                                             \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_TRAJECTORY_FITTING_NOT_ATTEMPTED,                                                         \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}

/** Captures an independently owned immutable complete provider-route plan; caller destroys it. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_motion_plan(const BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* agent,
                                      BtsMotionPlan** output_plan);
/** Releases a captured plan, including its retained corridor. Null is accepted. */
BTS_NATIVE_API void BTS_NATIVE_CALL bts_motion_plan_destroy(BtsMotionPlan* plan);
/** Returns plan status and curve metadata. Discrete fallbacks have zero curve metadata. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_info(
    const BtsMotionPlan* plan, uint32_t* output_status, BtsNavigationTrajectoryInfo* output_curve);
/** Samples a certified curve; returns NOT_READY for a discrete fallback. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_sample(
    const BtsMotionPlan* plan, float distance, BtsNavigationTrajectorySample* output_sample);
/** Copies the original discrete path, preserving its metadata and query-owned corridor. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_plan_get_path(const BtsMotionPlan* plan, BtsNavigationPath** output_path);

/** Provider-local range within the captured plan's original path. */
typedef struct BtsMotionPlanSegmentInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t provider;
    uint64_t domain;
    uint64_t first_path_point;
    uint64_t last_path_point;
    uint32_t has_departure;
    uint32_t reserved;
} BtsMotionPlanSegmentInfo;

/** Explicit departure after a provider span; guidance and physics are never inferred from a curve.
 */
typedef struct BtsMotionPlanActionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t transition;
    uint64_t from_provider;
    uint64_t to_provider;
    uint64_t action;
    uint64_t user_data;
    uint64_t path_point_index;
    float traversal_cost;
    BtsNavigationTransitionMotion motion;
    BtsVec3 entry_direction;
    BtsVec3 exit_direction;
    float direction_tolerance_radians;
    float minimum_speed;
    float maximum_speed;
    float duration;
    BtsVec3 gravity;
    BtsVec3 takeoff;
    BtsVec3 landing;
    uint64_t guide_point_count;
    /** ABI 1.22 tail: zero for a registered transition; otherwise provider-local link provenance.
     * transition is zero for these links. The reference is NOT a global transition identifier. */
    uint64_t provider_domain;
    uint64_t provider_source;
    uint64_t provider_reference;
} BtsMotionPlanActionInfo;

#define BTS_MOTION_PLAN_SEGMENT_INFO_INIT                                                          \
    {sizeof(BtsMotionPlanSegmentInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0}
#define BTS_MOTION_PLAN_ACTION_INFO_INIT                                                           \
    {sizeof(BtsMotionPlanActionInfo),                                                              \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     BTS_NAVIGATION_TRANSITION_UNCONSTRAINED,                                                      \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}

/** Number of provider-local segments; a standalone leaf has one segment. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_plan_get_segment_count(const BtsMotionPlan* plan, uint64_t* output_count);
/** Returns range metadata and an independently owned leaf capture. Both outputs are required. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_motion_plan_get_segment(const BtsMotionPlan* plan,
                            uint64_t index,
                            BtsMotionPlanSegmentInfo* output_info,
                            BtsMotionPlan** output_segment);
/** Returns NOT_READY for a segment with no departure. Accepts the ABI 1.20 prefix (152 bytes);
 * provider provenance is written only when the full ABI 1.22 tail fits in struct_size. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_departure(
    const BtsMotionPlan* plan, uint64_t index, BtsMotionPlanActionInfo* output_action);
/** Reads one immutable guide point, bounded by departure.guide_point_count. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_departure_guide_point(
    const BtsMotionPlan* plan, uint64_t segment_index, uint64_t point_index, BtsVec3* output_point);

/** Reads diagnostics without materializing samples or copying corridor geometry. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_motion_plan_get_diagnostics(
    const BtsMotionPlan* plan, BtsMotionPlanDiagnostics* output_diagnostics);

/** Immutable selected topology metadata. Path indices address the capturing path, not debug traces.
 * storage_bytes reports native payload capacity, excluding handles and allocator metadata.
 * A corridor describes geometry at query time; its presence does not certify a swept-agent curve.
 */
typedef enum BtsNavigationCorridorGeometry {
    BTS_NAVIGATION_CORRIDOR_SURFACE = 0,
    BTS_NAVIGATION_CORRIDOR_VOLUME = 1
} BtsNavigationCorridorGeometry;

typedef struct BtsNavigationCorridorInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t domain;
    uint64_t source;
    uint64_t first_path_point;
    uint64_t last_path_point;
    uint64_t vertex_count;
    uint64_t triangle_count;
    uint64_t cell_count;
    uint64_t storage_bytes;
    float baked_agent_radius;
    float baked_agent_height;
    float baked_vertical_resolution;
    uint32_t reserved;
    uint32_t geometry;
    uint32_t reserved_geometry;
    uint64_t revision;
    uint64_t reference_frame;
    uint64_t frame_revision;
} BtsNavigationCorridorInfo;

#define BTS_NAVIGATION_CORRIDOR_INFO_INIT                                                          \
    {sizeof(BtsNavigationCorridorInfo),                                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}

/** Packed bulk-copy cell. Boundary vertices precede detail vertices; indices address the snapshot.
 */
typedef struct BtsNavigationCorridorCell {
    uint64_t reference;
    uint64_t first_vertex;
    uint64_t boundary_vertex_count;
    uint64_t vertex_count;
    uint64_t first_triangle;
    uint64_t triangle_count;
    uint32_t transition;
    uint32_t reserved;
} BtsNavigationCorridorCell;

/** Three indices into the corridor vertex buffer, not into the source world's geometry. */
typedef struct BtsNavigationCorridorTriangle {
    uint64_t vertices[3];
} BtsNavigationCorridorTriangle;

/** Number of topology spans captured by a path. Zero means no topology evidence is available. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_get_corridor_count(const BtsNavigationPath* path, uint64_t* output);
/** Retains one immutable query snapshot without copying its buffers; caller destroys the handle.
 * Capture survives path/provider/Engine destruction and can be read concurrently, but must not
 * be destroyed concurrently with readers. Invalid ranges/data are rejected before publication. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_capture_corridor(
    const BtsNavigationPath* path, uint64_t index, BtsNavigationCorridor** output);
/** Releases a corridor capture; null is permitted. */
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_corridor_destroy(BtsNavigationCorridor* corridor);
/** Reads immutable metadata into an initialized output structure. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_corridor_get_info(
    const BtsNavigationCorridor* corridor, BtsNavigationCorridorInfo* output);
/** Copies exactly count vertices starting at first. Caller supplies count elements of storage.
 * Invalid ranges are rejected before writing anything; count zero permits a null output.
 * This contract also applies to copy_triangles and copy_cells. Work O(count), no native allocation.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_corridor_copy_vertices(
    const BtsNavigationCorridor* corridor, uint64_t first, uint64_t count, BtsVec3* output);
/** Bulk copies triangle indices; see copy_vertices for bounds, lifetime and output requirements. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_corridor_copy_triangles(const BtsNavigationCorridor* corridor,
                                       uint64_t first,
                                       uint64_t count,
                                       BtsNavigationCorridorTriangle* output);
/** Bulk copies ordered cells, including explicit transition flags; same contract as copy_vertices.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_corridor_copy_cells(const BtsNavigationCorridor* corridor,
                                   uint64_t first,
                                   uint64_t count,
                                   BtsNavigationCorridorCell* output);

/** Explicit registration target: semantic action, provider-local domain, or global transition. */
typedef uint32_t BtsNavigationActionTarget;
enum {
    BTS_ACTION_TARGET_ACTION = 0,
    BTS_ACTION_TARGET_DOMAIN = 1,
    BTS_ACTION_TARGET_TRANSITION = 2
};
/** Only these outcomes may be acknowledged. Cancellation and timeout remain native-owned. */
typedef uint32_t BtsNavigationActionOutcome;
enum {
    BTS_ACTION_SUCCEEDED = 0,
    BTS_ACTION_FAILED = 1
};
/** External execution policy. Positive capacity and finite positive timeout are required. */
typedef struct BtsNavigationActionPolicy {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t capacity;
    float timeout_seconds;
    uint32_t reserved;
    /** ABI 1.28 tail: success requires a fresh SUPPORTED state. Exactly 0 or 1. */
    uint32_t require_landing_support;
} BtsNavigationActionPolicy;
#define BTS_NAVIGATION_ACTION_POLICY_INIT                                                          \
    {sizeof(BtsNavigationActionPolicy),                                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     1,                                                                                            \
     BTS_CONFIG_RUNTIME_ACTION_TIMEOUT_SECONDS,                                                    \
     0,                                                                                            \
     0}
/** Identity and timing of an immutable pending action capture. Polling never advances time. */
/** Full-body action prediction outcomes. INTERRUPTED requires braking intent and a resting body. */
enum { BTS_DRIVEN_ACTION_RUNNING = 0, BTS_DRIVEN_ACTION_SUCCEEDED = 1, BTS_DRIVEN_ACTION_INTERRUPTED = 2 };
typedef struct BtsNavigationActionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t execution_id;
    uint64_t request_id;
    float elapsed_seconds;
    float timeout_seconds;
    uint64_t segment_index;
    /** ABI 1.28 tail: support requirement captured with this execution. */
    uint32_t require_landing_support;
    /** ABI 1.117: braking intent; occupies previously unused tail padding. */
    uint32_t braking_requested;
} BtsNavigationActionInfo;
#define BTS_NAVIGATION_ACTION_INFO_INIT                                                            \
    {sizeof(BtsNavigationActionInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}
/** Independently owned immutable action snapshot; survives cancellation, replanning and Engine
 * destruction. */
typedef struct BtsNavigationAction BtsNavigationAction;
/** Mutate on the Engine owner thread. Existing registrations are not replaced, and active ones
 * cannot be removed. Registration does not grant an agent the action capability. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_register_external_action(BtsNavigationEngine* engine,
                                               BtsNavigationActionTarget target,
                                               uint64_t identity,
                                               const BtsNavigationActionPolicy* policy);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_unregister_external_action(
    BtsNavigationEngine* engine, BtsNavigationActionTarget target, uint64_t identity);
/** Captures metadata and exact plan endpoints atomically. NOT_READY means no pending external
 * action (including an unknown/stale agent). Output is null on failure. Caller must destroy it. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_capture_pending_action(const BtsNavigationEngine* engine,
                                             const BtsNavigationEngineHandle* agent,
                                             BtsNavigationAction** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_action_destroy(BtsNavigationAction* action);
/** Reads immutable data, including the full shared motion-envelope contract. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_action_get_info(const BtsNavigationAction* action,
                               BtsNavigationActionInfo* info,
                               BtsMotionPlanActionInfo* traversal);
/** Paged copy; first/count must fit the captured guide. Null output is allowed only for zero count.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_action_copy_guide_points(
    const BtsNavigationAction* action, uint64_t first, uint64_t count, BtsVec3* output);
/** Queues one result for the exact agent/request/execution; rejected acknowledgements return
 * INVALID_ARGUMENT. Next Engine update consumes it with fresh position; timeout and cancellation
 * have priority, and host success never bypasses Ground landing validation. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_complete_action(BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* agent,
                                      uint64_t execution,
                                      uint64_t request,
                                      BtsNavigationActionOutcome outcome);

/** ABI 1.36: per-provider query applicability. Bit i identifies C++ QueryFeature i.
 * Algorithm masks use bit (BtsNavigationSearchAlgorithm - 1).
 * Adapted features use the documented native backend semantics; zero masks mean unknown.
 * This descriptor does not replace validation of an individual body, world or request. */
enum {
    BTS_QUERY_FEATURE_HEURISTIC = 1U << 0U,
    BTS_QUERY_FEATURE_HEURISTIC_WEIGHT = 1U << 1U,
    BTS_QUERY_FEATURE_CONNECTIVITY = 1U << 2U,
    BTS_QUERY_FEATURE_EXPANSION_BUDGET = 1U << 3U,
    BTS_QUERY_FEATURE_PARTIAL_PATH = 1U << 4U,
    BTS_QUERY_FEATURE_AGENT_RADIUS = 1U << 5U,
    BTS_QUERY_FEATURE_CLEARANCE_PREFERENCE = 1U << 6U,
    BTS_QUERY_FEATURE_FIXED_TRAVERSAL_COST = 1U << 7U,
    BTS_QUERY_FEATURE_SLOPE_COST = 1U << 8U,
    BTS_QUERY_FEATURE_ACTION_COST = 1U << 9U,
    BTS_QUERY_FEATURE_SHORTCUT = 1U << 10U,
    BTS_QUERY_FEATURE_SUBDIVISION_SMOOTHING = 1U << 11U,
    BTS_QUERY_FEATURE_POST_PROCESS_COST_TOLERANCE = 1U << 12U,
    BTS_QUERY_FEATURE_CORRIDOR_SAMPLING = 1U << 13U,
    BTS_QUERY_FEATURE_CORRIDOR_CAPTURE = 1U << 14U,
    BTS_QUERY_FEATURE_TRAJECTORY_SPEED = 1U << 15U,
    BTS_QUERY_FEATURE_HIERARCHY = 1U << 16U,
    BTS_QUERY_FEATURE_KINEMATIC_LIMITS = 1U << 17U,
    BTS_QUERY_FEATURE_HEURISTIC_CALLBACK = 1U << 18U,
    BTS_QUERY_FEATURE_TRAVERSAL_COST_CALLBACK = 1U << 19U,
    BTS_QUERY_FEATURE_FILTER_CALLBACK = 1U << 20U,
    BTS_QUERY_FEATURE_OBSERVATION = 1U << 21U,
    BTS_QUERY_FEATURE_CANCELLATION = 1U << 22U,
    BTS_QUERY_FEATURE_DEADLINE = 1U << 23U,
    BTS_QUERY_FEATURE_SCRATCH_ADMISSION = 1U << 24U,
    BTS_QUERY_FEATURE_GENERIC_POLICY = 1U << 25U,
    BTS_QUERY_FEATURE_RETAINED_FINE_ROUTING = 1U << 26U,
};

typedef struct BtsQueryCapabilities {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t native_algorithms;
    uint32_t adapted_algorithms;
    uint64_t supported_features;
    uint64_t adapted_features;
    uint64_t unavailable_features;
} BtsQueryCapabilities;
#define BTS_QUERY_CAPABILITIES_INIT { sizeof(BtsQueryCapabilities), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0 }
/** Built-in backend profile; unknown domains and disabled backends return NOT_SUPPORTED. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_capabilities(uint64_t domain, BtsQueryCapabilities* output);
/** Resolves the actual registered provider, including custom-provider declarations. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_query_capabilities(const BtsNavigationEngine* engine,
                                          const BtsNavigationEngineHandle* region,
                                          BtsQueryCapabilities* output);

/** ABI 1.33: owned, domain-neutral inspection. Layer absence and truncation are explicit. */
typedef struct BtsNavigationInspection BtsNavigationInspection;
enum {
    BTS_INSPECTION_OCCUPIED_CELLS = 1U << 0U,
    BTS_INSPECTION_SURFACE = 1U << 1U,
    BTS_INSPECTION_REGIONS = 1U << 2U,
    BTS_INSPECTION_PARTITIONS = 1U << 3U,
    BTS_INSPECTION_LINKS = 1U << 4U,
    BTS_INSPECTION_ALL_LAYERS = 31U,
    BTS_INSPECTION_POINT = 0,
    BTS_INSPECTION_LINE = 1,
    BTS_INSPECTION_TRIANGLE = 2,
    BTS_INSPECTION_BOX = 3,
    BTS_INSPECTION_SUCCESS = 0,
    BTS_INSPECTION_INVALID_REQUEST = 1,
    BTS_INSPECTION_UNAVAILABLE = 2, BTS_INSPECTION_BUDGET_EXCEEDED = 3
};
typedef struct BtsInspectionSettings {
    uint32_t struct_size, struct_version;
    uint32_t layers, reserved;
    uint64_t maximum_primitives;
    uint64_t maximum_work_items, maximum_scratch_bytes;
} BtsInspectionSettings;
typedef struct BtsInspectionInfo {
    uint32_t struct_size, struct_version;
    uint32_t status, supported_layers, available_layers, truncated_layers;
    uint64_t domain, source, revision, reference_frame, frame_revision, primitive_count;
    uint64_t work_items;
} BtsInspectionInfo;
typedef struct BtsInspectionPrimitive {
    uint32_t struct_size, struct_version;
    uint32_t kind, layer;
    uint64_t reference, source;
    uint32_t region, reserved;
    BtsVec3 points[8];
} BtsInspectionPrimitive;
#define BTS_INSPECTION_SETTINGS_INIT {sizeof(BtsInspectionSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_INSPECTION_ALL_LAYERS, 0, BTS_CONFIG_INSPECTION_CAPTURE_MAXIMUM_PRIMITIVES, BTS_CONFIG_INSPECTION_CAPTURE_MAXIMUM_WORK_ITEMS, BTS_CONFIG_INSPECTION_CAPTURE_MAXIMUM_SCRATCH_BYTES}
#define BTS_INSPECTION_INFO_INIT {sizeof(BtsInspectionInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
#define BTS_INSPECTION_PRIMITIVE_INIT {sizeof(BtsInspectionPrimitive), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, {{0, 0, 0}}}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_inspect(
    const BtsNavigationVolume*, const BtsInspectionSettings*, BtsNavigationInspection**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_ground_navigation_inspect(
    const BtsGroundNavigation*, const BtsInspectionSettings*, BtsNavigationInspection**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_inspect(const BtsNavigationEngine*,
                              const BtsNavigationEngineHandle*,
                              const BtsInspectionSettings*,
                              BtsNavigationInspection**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_inspection_destroy(BtsNavigationInspection*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_inspection_get_info(const BtsNavigationInspection*, BtsInspectionInfo*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_inspection_get_primitive(
    const BtsNavigationInspection*, uint64_t, BtsInspectionPrimitive*);

/** Retained host provider using the shared plugin query contract. The descriptor is copied.
 * user_data owns all pointers used by descriptor; retain/release must be paired and nonthrowing.
 * Callbacks must be thread-safe. Native policies without plugin invocation ports are refused.
 */
/** ABI 1.43: forward a complete existing native path into an active host callback.
 * Copies owned metadata and retains immutable topology. The source may be destroyed after return.
 * Must be called once, on the callback thread, before using the point/summary writer.
 * Mixing writers, invalid input or a repeated transfer invalidates the whole result.
 * Both arguments must belong to this native runtime; the request is borrowed during the callback.
 */
struct BtsPluginPathRequest;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_write_result(
    const BtsNavigationPath* path, const struct BtsPluginPathRequest* request);

typedef struct BtsNavigationProvider BtsNavigationProvider;
struct BtsPluginProviderDescriptor;
struct BtsRetainedConstraint;
typedef struct BtsNavigationProviderSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    const struct BtsPluginProviderDescriptor* descriptor;
    void* user_data;
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
    /** Optional ABI 1.66 callbacks. Each result is owned and transfers to native.
     * path is borrowed only for capture; it must never be destroyed or retained by the host. */
    BtsNavigationStatus(BTS_NATIVE_CALL* inspect)(void*,
                                                  const BtsInspectionSettings*,
                                                  BtsNavigationInspection**);
    BtsNavigationStatus(BTS_NATIVE_CALL* capture_constraint)(void*,
                                                             const BtsNavigationPath*,
                                                             struct BtsRetainedConstraint**);
} BtsNavigationProviderSettings;
#define BTS_NAVIGATION_PROVIDER_SETTINGS_INIT                                                      \
    {sizeof(BtsNavigationProviderSettings),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_create(const BtsNavigationProviderSettings*, BtsNavigationProvider**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_provider_destroy(BtsNavigationProvider*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_find_path(
    const BtsNavigationProvider*, const BtsNavigationPathQuery*, BtsNavigationPath**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_add_provider(
    BtsNavigationEngine*, const BtsNavigationProvider*, BtsNavigationEngineRegionInfo*);

/** ABI 1.41: retained Volume planner extensions using the common plugin request/writer. */
typedef struct BtsNavigationPlanner BtsNavigationPlanner;
typedef struct BtsNavigationPlannerRegistry BtsNavigationPlannerRegistry;
struct BtsPluginPlannerDescriptor;
typedef struct BtsNavigationPlannerSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    const struct BtsPluginPlannerDescriptor* descriptor;
    void* user_data;
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsNavigationPlannerSettings;
#define BTS_NAVIGATION_PLANNER_SETTINGS_INIT                                                       \
    {sizeof(BtsNavigationPlannerSettings), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
/** Selects one built-in search; its algorithm takes precedence over the query selection. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_builtin(
    BtsNavigationSearchAlgorithm algorithm, BtsNavigationPlanner** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_create(
    const BtsNavigationPlannerSettings* settings, BtsNavigationPlanner** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_planner_destroy(BtsNavigationPlanner* planner);
/** Host planners read an immutable Volume snapshot and retain callback owners through return. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_find_path(const BtsNavigationPlanner* planner,
                                 const BtsNavigationVolume* volume,
                                 const BtsNavigationPathQuery* query,
                                 BtsNavigationPath** output);
/** Returns a BTS_SEARCH_* value, or zero for a host implementation. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_get_algorithm(
    const BtsNavigationPlanner* planner, BtsNavigationSearchAlgorithm* algorithm);
/** Copies UTF-8 bytes without a terminator; null output/capacity zero queries the byte count. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_copy_name(
    const BtsNavigationPlanner* planner, char* output, size_t capacity, size_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_registry_create(BtsNavigationPlannerRegistry** output);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_planner_registry_destroy(BtsNavigationPlannerRegistry* registry);
/** Handles encode index/generation and are meaningful only in their issuing registry. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_register(
    BtsNavigationPlannerRegistry* registry, const BtsNavigationPlanner* planner, uint64_t* handle);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_registry_unregister(BtsNavigationPlannerRegistry* registry, uint64_t handle);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_resolve(
    const BtsNavigationPlannerRegistry* registry, uint64_t handle, BtsNavigationPlanner** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_contains(
    const BtsNavigationPlannerRegistry* registry, uint64_t handle, uint32_t* found);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_planner_registry_get_count(
    const BtsNavigationPlannerRegistry* registry, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_registry_clear(BtsNavigationPlannerRegistry* registry);

/* Included by native_api.h after its common value types. All buffers are counted;
 * creation copies them, capture owns them independently of the source path. */
typedef struct BtsNavigationPathDataOwner BtsNavigationPathDataOwner;

typedef struct BtsPathDataPoint {
    BtsVec3 position;
    BtsInt3 voxel;
    uint64_t volume;
    BtsVec3 direction, facing_direction;
    float clearance, curvature, recommended_speed;
    uint32_t reserved;
    uint64_t reference_frame;
} BtsPathDataPoint;

typedef struct BtsPathDataSample {
    BtsVec3 center;
    BtsInt3 voxel;
    float available_radius;
    uint32_t reserved;
    uint64_t volume, reference_frame;
} BtsPathDataSample;

typedef struct BtsPathDataRevision {
    uint64_t volume, revision;
} BtsPathDataRevision;

typedef struct BtsPathDataFrame {
    uint64_t frame, revision;
    BtsVec3 translation, forward, up;
    uint32_t reserved;
} BtsPathDataFrame;

typedef struct BtsPathDataPortal {
    uint64_t from, to;
    BtsVec3 exit, entry;
    float traversal_cost;
    uint32_t reserved;
    uint64_t user_data, path_point;
} BtsPathDataPortal;

typedef struct BtsPathDataDiscontinuity {
    uint64_t source, reference, entry_path_point, exit_path_point;
} BtsPathDataDiscontinuity;

typedef struct BtsPathDataSummary {
    float cost, length, minimum_clearance;
    uint32_t hierarchy_layer;
    uint64_t expanded_nodes, line_of_sight_checks, volume_revision, hierarchy_expanded_nodes;
    uint32_t hierarchy_fallback, reserved;
    uint64_t raw_point_count, final_point_count, shortcut_attempts, accepted_shortcuts;
    uint64_t smoothing_attempts, accepted_smooth_segments, validation_samples, reverted_to_raw_path;
} BtsPathDataSummary;

/** Full snapshot geometry. Spans may share a snapshot and select different cell ranges. */
typedef struct BtsPathDataSnapshot {
    uint64_t domain, source, revision, reference_frame, frame_revision;
    float baked_agent_radius, baked_agent_height, baked_vertical_resolution;
    uint32_t geometry;
    uint64_t vertex_count;
    const BtsVec3* vertices;
    uint64_t triangle_count;
    const BtsNavigationCorridorTriangle* triangles;
    uint64_t cell_count;
    const BtsNavigationCorridorCell* cells;
} BtsPathDataSnapshot;

typedef struct BtsPathDataSpan {
    const BtsPathDataSnapshot* snapshot;
    uint64_t first_cell, cell_count, first_path_point, last_path_point;
} BtsPathDataSpan;

/** Complete Path value, excluding query outcome and physical oracles (not Path fields).
 * Counters/identities are uint64; hierarchy_layer UINT32_MAX means no hierarchy.
 * Clearance may be +infinity; coordinates, costs and speeds must be finite.
 * Reserved fields must be zero, booleans exactly 0/1. A capture's pointers are
 * valid until its owner is destroyed; never modify or free them individually.
 * Create validates data structure, not collision safety or host executability. */
typedef struct BtsNavigationPathData {
    uint32_t struct_size, struct_version;
    BtsPathDataSummary summary;
    uint64_t point_count;
    const BtsPathDataPoint* points;
    uint64_t sample_count;
    const BtsPathDataSample* samples;
    uint64_t volume_revision_count;
    const BtsPathDataRevision* volume_revisions;
    uint64_t frame_revision_count;
    const BtsPathDataFrame* frame_revisions;
    uint64_t portal_count;
    const BtsPathDataPortal* portals;
    uint64_t span_count;
    const BtsPathDataSpan* spans;
    uint64_t discontinuity_count;
    const BtsPathDataDiscontinuity* discontinuities;
} BtsNavigationPathData;

/** Copies all input arrays and shares repeated snapshot pointers within this call.
 * Caller owns output path; failure leaves it null. Input lifetime ends on return. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_create_data(const BtsNavigationPathData*, BtsNavigationPath**);
/** Allocates an immutable copy of every field. Initialize output struct_size/version.
 * Owner survives source destruction. On failure owner is null and data is unchanged. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_capture_data(
    const BtsNavigationPath*, BtsNavigationPathData*, BtsNavigationPathDataOwner**);
/** Releases all captured buffers. Null permitted; no concurrent readers while destroying. */
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_path_data_destroy(BtsNavigationPathDataOwner*);

typedef struct BtsNavigationChunk BtsNavigationChunk;
typedef struct BtsNavigationStreaming BtsNavigationStreaming;
typedef struct BtsNavigationChunkLoadRequest BtsNavigationChunkLoadRequest;

typedef struct BtsNavigationStreamingSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_loaded_chunks;
    uint64_t memory_budget_bytes;
    float maximum_connection_gap;
    uint32_t reserved;
    const BtsNavigationEventStream* events;
} BtsNavigationStreamingSettings;

/** Retained synchronous loader. Complete the borrowed request once during load().
 * Hooks must not throw. Mutating the same streaming system from a callback is rejected.
 * Descriptor bounds and byte estimates describe the payload supplied by the host. */
typedef struct BtsNavigationChunkLoaderSettings {
    uint32_t struct_size, struct_version;
    uint64_t id;
    BtsAabb bounds;
    uint64_t estimated_bytes;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* load)(void*, BtsNavigationChunkLoadRequest*);
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsNavigationChunkLoaderSettings;

typedef struct BtsNavigationStreamingInvoker {
    uint64_t id;
    BtsVec3 position;
    float load_radius, unload_radius;
    uint32_t reserved;
} BtsNavigationStreamingInvoker;

typedef struct BtsNavigationStreamingStats {
    uint32_t struct_size, struct_version;
    uint64_t registered_chunks, loaded_chunks, loaded_volumes, estimated_loaded_bytes;
    uint64_t load_count, unload_count, failed_load_count;
} BtsNavigationStreamingStats;

/** Creates a chunk retaining the supplied Volume owners. No generated boundary data yet. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_create(
    const BtsNavigationVolume* const*, uint64_t count, BtsNavigationChunk**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_chunk_destroy(BtsNavigationChunk*);
/** Retains a payload immediately; caller may destroy its chunk handle before callback return.
 * Duplicate/invalid completion poisons this invocation; requests cannot escape the callback. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_load_complete(BtsNavigationChunkLoadRequest*, const BtsNavigationChunk*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_create(const BtsNavigationStreamingSettings*, BtsNavigationStreaming**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_streaming_destroy(BtsNavigationStreaming*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_register_chunk(
    BtsNavigationStreaming*, const BtsNavigationChunkLoaderSettings*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_unregister_chunk(BtsNavigationStreaming*, uint64_t id);
/** id must be zero on addition; returned identity is native-owned. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_add_invoker(
    BtsNavigationStreaming*, const BtsNavigationStreamingInvoker*, uint64_t* output_id);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_update_invoker(
    BtsNavigationStreaming*, const BtsNavigationStreamingInvoker*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_remove_invoker(BtsNavigationStreaming*, uint64_t id);
/** Native residency transaction. Individual loader failures are counters/events, not a failed
 * update; inability to publish required unloads returns BUILD_FAILED. Calls are serialized by
 * admission: overlapping or reentrant operations return NOT_READY instead of blocking. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_update(BtsNavigationStreaming*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_clear(BtsNavigationStreaming*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_get_stats(const BtsNavigationStreaming*, BtsNavigationStreamingStats*);
/** Null buffer/capacity zero queries count. Short buffers are rejected before writing. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_loaded_chunks(
    const BtsNavigationStreaming*, uint64_t* output, uint64_t capacity, uint64_t* count);
/** Captures the same immutable registry generation consumed by existing query/scheduler APIs. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_capture_snapshot(const BtsNavigationStreaming*, BtsNavigationSnapshot**);

typedef struct BtsNavigationWorldArchive BtsNavigationWorldArchive;

/** Borrowed input, either a synchronous callback or a contiguous immutable buffer (not both).
 * read returns SUCCESS with 0 bytes only at EOF; counts above capacity are rejected.
 * Do not mutate archive/chunk inputs from stream callbacks. Descriptors live only for the call. */
typedef struct BtsNavigationReadStream {
    uint32_t struct_size, struct_version;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* read)(void*, uint8_t*, uint64_t capacity, uint64_t* count);
    const uint8_t* data;
    uint64_t data_size;
} BtsNavigationReadStream;
/** Synchronous borrowed output. A successful callback must consume the entire buffer.
 * Native writes are buffered; callback data must be copied before returning. */
typedef struct BtsNavigationWriteStream {
    uint32_t struct_size, struct_version;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* write)(void*, const uint8_t*, uint64_t count);
} BtsNavigationWriteStream;
typedef struct BtsNavigationChunkLimits {
    uint32_t struct_size, struct_version;
    uint64_t maximum_volumes, maximum_boundary_voxels, maximum_adjacency_entries;
    uint64_t maximum_voxel_count, maximum_occupied_voxel_count;
} BtsNavigationChunkLimits;
typedef struct BtsNavigationWorldArchiveLimits {
    uint32_t struct_size, struct_version;
    uint64_t maximum_archive_bytes, maximum_chunks, maximum_deltas, maximum_delta_voxels;
    BtsNavigationChunkLimits chunk_limits;
} BtsNavigationWorldArchiveLimits;

typedef struct BtsNavigationChunkBuildSettings {
    uint32_t struct_size, struct_version;
    float maximum_connection_gap;
    uint32_t reserved;
    uint64_t maximum_boundary_voxels_per_chunk;
    uint64_t maximum_neighbours_per_voxel;
    uint64_t worker_count;
} BtsNavigationChunkBuildSettings;
typedef struct BtsNavigationChunkBuildStats {
    uint32_t struct_size, struct_version;
    uint64_t chunks, chunks_evaluated, chunks_rebuilt, chunks_reused, volumes;
    uint64_t boundary_voxels, connections, spatial_buckets, candidate_pairs_tested, workers_used;
} BtsNavigationChunkBuildStats;
typedef struct BtsNavigationChunkUpdateStats {
    uint32_t struct_size, struct_version;
    uint64_t volumes_touched, voxels_changed, hierarchy_nodes_touched;
} BtsNavigationChunkUpdateStats;
typedef struct BtsNavigationWorldDeltaStats {
    uint32_t struct_size, struct_version;
    uint64_t deltas_applied, volumes_touched, voxels_changed, hierarchy_nodes_touched;
} BtsNavigationWorldDeltaStats;

typedef struct BtsNavigationChunkInfo {
    uint32_t struct_size, struct_version;
    uint64_t volume_count, boundary_count;
    BtsAabb bounds;
    uint32_t has_bounds, reserved;
} BtsNavigationChunkInfo;
typedef struct BtsNavigationChunkAdjacentVoxel {
    uint64_t volume, spatial_code;
} BtsNavigationChunkAdjacentVoxel;
typedef struct BtsNavigationChunkBoundaryVoxel {
    uint64_t spatial_code, volume_index;
    uint32_t layer, boundary_faces, navigable, reserved;
    uint64_t adjacency_count;
    const BtsNavigationChunkAdjacentVoxel* adjacent;
} BtsNavigationChunkBoundaryVoxel;

typedef struct BtsNavigationWorldChunkRecord {
    uint64_t id, estimated_bytes;
    BtsNavigationChunk* data;
} BtsNavigationWorldChunkRecord;
typedef struct BtsNavigationWorldDelta {
    uint64_t sequence, chunk;
    BtsAabb bounds;
    uint64_t occupied_count;
    const BtsInt3* occupied;
} BtsNavigationWorldDelta;
typedef struct BtsNavigationWorldArchiveInfo {
    uint32_t struct_size, struct_version;
    uint64_t chunk_count, delta_count;
} BtsNavigationWorldArchiveInfo;

/** Native chunk stream codecs; data/limits are borrowed, returned chunks are owned. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_read(
    const BtsNavigationReadStream*, const BtsNavigationChunkLimits*, BtsNavigationChunk**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_write(const BtsNavigationChunk*, const BtsNavigationWriteStream*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_get_info(const BtsNavigationChunk*, BtsNavigationChunkInfo*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_get_volume(const BtsNavigationChunk*, uint64_t index, BtsNavigationVolume**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_add_volume(BtsNavigationChunk*, const BtsNavigationVolume*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_clear_volumes(BtsNavigationChunk*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_set_boundaries(
    BtsNavigationChunk*, const BtsNavigationChunkBoundaryVoxel*, uint64_t count);
/** Null adjacency buffer/capacity zero reads metadata. Otherwise copies every adjacency entry
 * into caller storage and sets output.adjacent to that storage. Short buffers change no output. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_get_boundary(const BtsNavigationChunk*,
                                  uint64_t index,
                                  BtsNavigationChunkBoundaryVoxel*,
                                  BtsNavigationChunkAdjacentVoxel* adjacency,
                                  uint64_t capacity);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_replace_occupied(BtsNavigationChunk*,
                                      const BtsAabb*,
                                      const BtsInt3*,
                                      uint64_t count,
                                      BtsNavigationChunkUpdateStats*);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_create(BtsNavigationWorldArchive**);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_world_archive_destroy(BtsNavigationWorldArchive*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_read(const BtsNavigationReadStream*,
                                  const BtsNavigationWorldArchiveLimits*,
                                  BtsNavigationWorldArchive**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_write(
    const BtsNavigationWorldArchive*, const BtsNavigationWriteStream*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_add_chunk(
    BtsNavigationWorldArchive*, const BtsNavigationWorldChunkRecord*);
/** Initializes an empty generated archive, or incrementally replaces records when rebuild=1.
 * Native preparation works on copies. No partial prepared generation is published on failure. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_prepare(BtsNavigationWorldArchive*,
                                     const BtsNavigationWorldChunkRecord*,
                                     uint64_t count,
                                     const BtsNavigationChunkBuildSettings*,
                                     uint32_t rebuild,
                                     BtsNavigationChunkBuildStats*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_add_delta(BtsNavigationWorldArchive*, const BtsNavigationWorldDelta*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_apply_deltas(
    BtsNavigationWorldArchive*, BtsNavigationWorldDeltaStats*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_install(const BtsNavigationWorldArchive*, BtsNavigationStreaming*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_clear(BtsNavigationWorldArchive*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_get_info(
    const BtsNavigationWorldArchive*, BtsNavigationWorldArchiveInfo*);
/** Returns an independently owned chunk handle in output.data. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_get_chunk(
    const BtsNavigationWorldArchive*, uint64_t index, BtsNavigationWorldChunkRecord*);
/** Null coordinates/capacity zero reads metadata. Otherwise copies the complete occupied list;
 * insufficient capacity leaves output untouched. output.occupied refers to caller storage. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_get_delta(const BtsNavigationWorldArchive*,
                                       uint64_t index,
                                       BtsNavigationWorldDelta*,
                                       BtsInt3* coordinates,
                                       uint64_t capacity);

typedef struct BtsNavigationConnectivityGraph BtsNavigationConnectivityGraph;
typedef struct BtsNavigationCoarseRoute BtsNavigationCoarseRoute;
typedef struct BtsNavigationTopologyNode {
    uint64_t id;
    BtsAabb bounds;
} BtsNavigationTopologyNode;
typedef struct BtsNavigationTopologyPortal {
    uint64_t from, to;
    BtsVec3 exit, entry;
    float traversal_cost;
    uint32_t reserved;
    uint64_t user_data;
} BtsNavigationTopologyPortal;
enum {
    BTS_CONNECTIVITY_GEOMETRIC = 0,
    BTS_CONNECTIVITY_EXPLICIT = 1,
    BTS_CONNECTIVITY_WEIGHTED = 2
};
/** GEOMETRIC generates portals using maximum_connection_gap. EXPLICIT accepts
 * directed portals and adds geometry to traversal_cost. WEIGHTED accepts portals
 * whose traversal_cost is the complete objective, without adding geometry.
 * Both explicit modes require maximum_connection_gap=0. CBS always measures
 * physical traversal time from geometry and agent speed, independently of costs. */
typedef struct BtsNavigationConnectivityInput {
    uint32_t struct_size, struct_version;
    float maximum_connection_gap;
    uint32_t mode;
    uint64_t node_count;
    const BtsNavigationTopologyNode* nodes;
    uint64_t portal_count;
    const BtsNavigationTopologyPortal* portals;
} BtsNavigationConnectivityInput;
typedef struct BtsNavigationTopologyInfo {
    uint32_t struct_size, struct_version;
    uint64_t node_count, portal_count, generation;
} BtsNavigationTopologyInfo;
typedef struct BtsNavigationCoarseRouteInfo {
    uint32_t struct_size, struct_version;
    uint64_t node_count, portal_count, generation;
    float estimated_cost;
    uint32_t reserved;
} BtsNavigationCoarseRouteInfo;
/** Coarse routing is based on registered bounds, regardless of residency. It is not a fine path.
 * Successful output is owned and independent of subsequent topology changes. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_route(
    const BtsNavigationStreaming*, const BtsVec3*, const BtsVec3*, BtsNavigationCoarseRoute**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_create(BtsNavigationConnectivityGraph**);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_connectivity_destroy(BtsNavigationConnectivityGraph*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_connectivity_rebuild(
    BtsNavigationConnectivityGraph*, const BtsNavigationConnectivityInput*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_clear(BtsNavigationConnectivityGraph*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_connectivity_get_info(
    const BtsNavigationConnectivityGraph*, BtsNavigationTopologyInfo*);
/** Range getters validate before writing. Serialize a multi-call graph inspection against rebuild.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_copy_nodes(const BtsNavigationConnectivityGraph*,
                                       uint64_t first,
                                       uint64_t count,
                                       BtsNavigationTopologyNode*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_copy_portals(const BtsNavigationConnectivityGraph*,
                                         uint64_t first,
                                         uint64_t count,
                                         BtsNavigationTopologyPortal*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_route_nodes(const BtsNavigationConnectivityGraph*,
                                        uint64_t start,
                                        uint64_t goal,
                                        BtsNavigationCoarseRoute**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_route_points(const BtsNavigationConnectivityGraph*,
                                         const BtsVec3*,
                                         const BtsVec3*,
                                         BtsNavigationCoarseRoute**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_coarse_route_destroy(BtsNavigationCoarseRoute*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_coarse_route_get_info(
    const BtsNavigationCoarseRoute*, BtsNavigationCoarseRouteInfo*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_coarse_route_copy_nodes(
    const BtsNavigationCoarseRoute*, uint64_t first, uint64_t count, uint64_t*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_coarse_route_copy_portals(
    const BtsNavigationCoarseRoute*, uint64_t first, uint64_t count, BtsNavigationTopologyPortal*);

/** Native Surface residency. Callbacks are retained; same-owner reentrancy is rejected. */
typedef struct BtsSurfaceStreaming BtsSurfaceStreaming;
typedef struct BtsSurfaceLoadRequest BtsSurfaceLoadRequest;

/** Automatic inter-provider topology policy. An action labels a transition; it does not execute it.
 */
typedef struct BtsNavigationTransitionGenerationSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float maximum_gap;
    float endpoint_inset;
    float base_traversal_cost;
    float cost_per_unit;
    uint64_t maximum_provider_pairs;
    uint64_t maximum_generated_transitions;
    uint64_t action;
    uint32_t bidirectional;
    uint32_t validate_endpoints;
    uint32_t require_matching_domains;
    uint32_t reserved;
} BtsNavigationTransitionGenerationSettings;
#define BTS_NAVIGATION_TRANSITION_GENERATION_SETTINGS_INIT                                         \
    {sizeof(BtsNavigationTransitionGenerationSettings),                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_RUNTIME_TRANSITION_MAXIMUM_GAP,                                                    \
     BTS_CONFIG_RUNTIME_TRANSITION_ENDPOINT_INSET,                                                 \
     0,                                                                                            \
     BTS_CONFIG_RUNTIME_TRANSITION_COST_PER_UNIT,                                                  \
     BTS_CONFIG_RUNTIME_TRANSITION_MAXIMUM_PROVIDER_PAIRS,                                         \
     BTS_CONFIG_RUNTIME_TRANSITION_MAXIMUM_GENERATED_TRANSITIONS,                                  \
     0,                                                                                            \
     1,                                                                                            \
     1,                                                                                            \
     1,                                                                                            \
     0}

typedef struct BtsSurfaceStreamingSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_loaded_tiles;
    uint64_t memory_budget_bytes;
    BtsNavigationTransitionGenerationSettings transitions;
} BtsSurfaceStreamingSettings;
#define BTS_SURFACE_STREAMING_SETTINGS_INIT                                                        \
    {sizeof(BtsSurfaceStreamingSettings),                                                          \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_SURFACE_STREAMING_MAXIMUM_LOADED_TILES,                                            \
     BTS_CONFIG_SURFACE_STREAMING_MEMORY_BUDGET_BYTES,                                             \
     BTS_NAVIGATION_TRANSITION_GENERATION_SETTINGS_INIT}

/** Load request is borrowed for one callback. complete copies the geometry; no host pointer
 * escapes. */
typedef struct BtsSurfaceTileSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t id;
    BtsAabb bounds;
    uint64_t estimated_bytes;
    BtsSurfaceNavigationSettings build;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* load)(void*, BtsSurfaceLoadRequest*);
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsSurfaceTileSettings;
#define BTS_SURFACE_TILE_SETTINGS_INIT                                                             \
    {sizeof(BtsSurfaceTileSettings),                                                               \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     0,                                                                                            \
     BTS_SURFACE_NAVIGATION_SETTINGS_INIT,                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}

typedef struct BtsSurfaceStreamingStats {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t registered_tiles;
    uint64_t loaded_tiles;
    uint64_t loaded_bytes;
    uint64_t load_count;
    uint64_t unload_count;
    uint64_t rebuild_count;
    uint64_t failed_build_count;
} BtsSurfaceStreamingStats;
#define BTS_SURFACE_STREAMING_STATS_INIT                                                           \
    {sizeof(BtsSurfaceStreamingStats), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}

typedef struct BtsSurfaceProjection {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t patch;
    BtsVec3 position;
    BtsVec3 normal;
    float distance;
    uint32_t found;
} BtsSurfaceProjection;
#define BTS_SURFACE_PROJECTION_INIT                                                                \
    {sizeof(BtsSurfaceProjection), BTS_NATIVE_STRUCT_VERSION_1, 0, {0, 0, 0}, {0, 0, 0}, 0, 0}

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_create(
    const BtsSurfaceStreamingSettings* settings, BtsSurfaceStreaming** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_surface_streaming_destroy(BtsSurfaceStreaming* stream);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_register(BtsSurfaceStreaming* stream, const BtsSurfaceTileSettings* settings);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_unregister(BtsSurfaceStreaming* stream, uint64_t id);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_add_invoker(
    BtsSurfaceStreaming* stream, const BtsNavigationStreamingInvoker* invoker, uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_update_invoker(
    BtsSurfaceStreaming* stream, const BtsNavigationStreamingInvoker* invoker);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_remove_invoker(BtsSurfaceStreaming* stream, uint64_t id);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_update(BtsSurfaceStreaming* stream);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_clear(BtsSurfaceStreaming* stream);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_rebuild(
    BtsSurfaceStreaming* stream, uint64_t id, const BtsTriangle* triangles, uint64_t count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_find_path(const BtsSurfaceStreaming* stream,
                                const BtsNavigationPathQuery* query,
                                BtsNavigationPath** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_project(
    const BtsSurfaceStreaming* stream, const BtsVec3* point, BtsSurfaceProjection* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_tile(
    const BtsSurfaceStreaming* stream, uint64_t id, BtsNavigationProvider** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_surface_streaming_stats(const BtsSurfaceStreaming* stream, BtsSurfaceStreamingStats* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_load_complete(
    BtsSurfaceLoadRequest* request, const BtsTriangle* triangles, uint64_t count);
typedef struct BtsPluginVolumeView BtsPluginVolumeView;

/// Captures immutable query data. The provider survives mutations and destruction of the volume.
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_capture_provider(
    const BtsNavigationVolume* volume, BtsNavigationProvider** output);
/// Borrows read-only voxels until provider destruction. Non-volume providers return NOT_SUPPORTED.
/// The output must have its size/version initialized with the plugin view contract.
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_volume_view(
    const BtsNavigationProvider* provider, BtsPluginVolumeView* output);

typedef struct BtsNavigationResolution BtsNavigationResolution;
typedef struct BtsResolutionSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_regions;
    float maximum_connection_gap;
    uint32_t reject_overlaps;
} BtsResolutionSettings;
#define BTS_RESOLUTION_SETTINGS_INIT                                                               \
    {sizeof(BtsResolutionSettings),                                                                \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_VOLUME_RESOLUTION_MAXIMUM_REGIONS,                                                 \
     BTS_CONFIG_VOLUME_RESOLUTION_MAXIMUM_CONNECTION_GAP,                                          \
     1}
typedef struct BtsResolutionRegion {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsNavigationVolumeCreateInfo volume;
    const char* name;
    uint64_t name_length;
} BtsResolutionRegion;
#define BTS_RESOLUTION_REGION_INIT                                                                 \
    {sizeof(BtsResolutionRegion),                                                                  \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT,                                                       \
     NULL,                                                                                         \
     0}
typedef uint32_t BtsResolutionBuildStatus;
enum {
    BTS_RESOLUTION_SUCCESS = 0,
    BTS_RESOLUTION_INVALID_REGION = 1,
    BTS_RESOLUTION_OVERLAPPING_REGIONS = 2,
    BTS_RESOLUTION_REGION_BUDGET_EXCEEDED = 3,
    BTS_RESOLUTION_BUILD_FAILED = 4
};
typedef struct BtsResolutionBuildResult {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsResolutionBuildStatus status;
    uint32_t reserved;
    uint64_t built_regions;
    char message[256];
} BtsResolutionBuildResult;
#define BTS_RESOLUTION_BUILD_RESULT_INIT                                                           \
    {sizeof(BtsResolutionBuildResult),                                                             \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_RESOLUTION_INVALID_REGION,                                                                \
     0,                                                                                            \
     0,                                                                                            \
     {0}}
typedef struct BtsResolutionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t region_count;
    uint64_t generation;
} BtsResolutionInfo;
#define BTS_RESOLUTION_INFO_INIT {sizeof(BtsResolutionInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0}
/// Operations are serialized per owner. Build failures preserve the previous publication.
/// Build returns SUCCESS when the result record is valid; inspect its separate build status.
/// Region names are length-delimited UTF-8. A zero-capacity region read reports required length;
/// otherwise capacity must hold name_length bytes (no terminating NUL is written).
/// Providers retain immutable generations independently of rebuild, clear and destruction.

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_create(BtsNavigationResolution** output);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_resolution_destroy(BtsNavigationResolution* resolution);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_build(BtsNavigationResolution* resolution,
                                const BtsTriangle* triangles,
                                uint64_t triangle_count,
                                const BtsResolutionRegion* regions,
                                uint64_t region_count,
                                const BtsResolutionSettings* settings,
                                BtsResolutionBuildResult* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_find_path(const BtsNavigationResolution* resolution,
                                    const BtsNavigationPathQuery* query,
                                    BtsNavigationPath** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_clear(BtsNavigationResolution* resolution);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_resolution_info(
    const BtsNavigationResolution* resolution, BtsResolutionInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_region(const BtsNavigationResolution* resolution,
                                 uint64_t index,
                                 BtsResolutionRegion* output,
                                 char* name,
                                 uint64_t capacity);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_resolution_provider(
    const BtsNavigationResolution* resolution, uint64_t index, BtsNavigationProvider** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_resolution_provider_at(const BtsNavigationResolution* resolution,
                                      const BtsVec3* point,
                                      BtsNavigationProvider** output);

/** ABI 1.55: immutable semantic generations and native shared query policies.
 * Modifier costs are [1,15], flags compose with OR and costs with max.
 * Policies sample directed-edge destinations in the provider frame; they are not swept obstacles.
 * Snapshots/policies survive mutation and destruction of their source store. */
typedef struct BtsNavigationModifiers BtsNavigationModifiers;
typedef struct BtsModifierSnapshot BtsModifierSnapshot;
typedef struct BtsModifierVolume {
    uint32_t struct_size, struct_version;
    uint64_t id;
    BtsAabb bounds;
    float cost_multiplier;
    uint32_t usage_flags, enabled, reserved;
} BtsModifierVolume;
#define BTS_MODIFIER_VOLUME_INIT                                                                   \
    {sizeof(BtsModifierVolume),                                                                    \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     1.F,                                                                                          \
     0,                                                                                            \
     1,                                                                                            \
     0}
typedef struct BtsUsagePolicy {
    uint32_t struct_size, struct_version, allowed, required, blocked;
} BtsUsagePolicy;
#define BTS_USAGE_POLICY_INIT                                                                      \
    {sizeof(BtsUsagePolicy), BTS_NATIVE_STRUCT_VERSION_1, UINT32_MAX, 0, 0}
typedef struct BtsModifierSnapshotInfo {
    uint32_t struct_size, struct_version;
    uint64_t revision, count;
} BtsModifierSnapshotInfo;
#define BTS_MODIFIER_SNAPSHOT_INFO_INIT                                                            \
    {sizeof(BtsModifierSnapshotInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_create(uint64_t maximum_history, BtsNavigationModifiers** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_modifiers_destroy(BtsNavigationModifiers* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifiers_add(
    BtsNavigationModifiers* value, const BtsModifierVolume* modifier, uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_update(BtsNavigationModifiers* value, const BtsModifierVolume* modifier);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_remove(BtsNavigationModifiers* value, uint64_t id);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_clear(BtsNavigationModifiers* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_revision(const BtsNavigationModifiers* value, uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifiers_path_affected(const BtsNavigationModifiers* value,
                                       const BtsNavigationPath* path,
                                       uint64_t since_revision,
                                       uint32_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifiers_snapshot(
    const BtsNavigationModifiers* value, BtsModifierSnapshot** output);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_modifier_snapshot_destroy(BtsModifierSnapshot* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifier_snapshot_info(
    const BtsModifierSnapshot* value, BtsModifierSnapshotInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifier_snapshot_volume(
    const BtsModifierSnapshot* value, uint64_t index, BtsModifierVolume* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_modifier_snapshot_sample(
    const BtsModifierSnapshot* value, const BtsVec3* point, uint32_t* usage, float* cost);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_modifier_snapshot_policy(const BtsModifierSnapshot* value,
                                        const BtsUsagePolicy* policy,
                                        BtsNavigationQueryPolicy** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_policy_retain(
    const BtsNavigationQueryPolicy* value, BtsNavigationQueryPolicy** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_policy_evaluate(
    const BtsNavigationQueryPolicy* value, const BtsQueryPolicyContext* context, float* output);

/** ABI 1.56: shared admission ledger and autonomous dynamic voxel ownership.
 * The ledger admits owner/voxel storage, not all Volume publication scratch or process RSS.
 * Null budget disables admission. Occlusions retain the Volume and budget state independently.
 * clear() must succeed for immediate removal confirmation; destruction retains native deferred
 * cleanup semantics on allocation failure. Serialize operations and destruction of each owner. */
typedef BtsAvoidanceShape BtsNavigationShape;
typedef struct BtsRetainedBudget BtsRetainedBudget;
typedef struct BtsNavigationOcclusion BtsNavigationOcclusion;
typedef struct BtsRetainedBudgetInfo {
    uint32_t struct_size, struct_version;
    uint64_t maximum_bytes, used_bytes;
} BtsRetainedBudgetInfo;
typedef struct BtsOcclusionInfo {
    uint32_t struct_size, struct_version;
    uint64_t volume_id, voxel_count;
} BtsOcclusionInfo;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_retained_budget_create(uint64_t maximum_bytes, BtsRetainedBudget** output);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_retained_budget_destroy(BtsRetainedBudget* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_retained_budget_info(const BtsRetainedBudget* value, BtsRetainedBudgetInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_create(const BtsNavigationVolume* volume,
                                const BtsRetainedBudget* budget,
                                BtsNavigationOcclusion** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_occlusion_destroy(BtsNavigationOcclusion* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_occlusion_update(
    BtsNavigationOcclusion* value, const BtsInt3* voxels, uint64_t count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_update_shape(BtsNavigationOcclusion* value,
                                      const BtsNavigationShape* shape,
                                      const BtsMotionTransform* transform,
                                      uint64_t maximum_voxel_tests);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_clear(BtsNavigationOcclusion* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_occlusion_info(const BtsNavigationOcclusion* value, BtsOcclusionInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_occlusion_copy_voxels(
    const BtsNavigationOcclusion* value, BtsInt3* output, uint64_t capacity, uint64_t* count);

/** ABI 1.57: direct provider contracts and independently retained immutable oracles.
 * No domain capabilities are inferred. A missing constraint reports NOT_SUPPORTED.
 * Estimate query failures are data (BtsEstimateInfo.status); ABI failures return a status.
 * Inspection uses the existing explicit availability/status contract. */
typedef struct BtsRetainedConstraint BtsRetainedConstraint;
typedef struct BtsNavigationEstimate BtsNavigationEstimate;
typedef struct BtsProviderInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t domain;
    BtsAabb bounds;
    uint64_t revision;
    uint64_t query_revision;
    uint32_t valid;
    uint32_t has_query_revision;
} BtsProviderInfo;
/** Exact PathStatus values shared by estimates and route repair. */
typedef enum BtsPathResultStatus {
    BTS_PATH_SUCCESS = 0,
    BTS_PATH_PARTIAL = 1,
    BTS_PATH_NO_PATH = 2,
    BTS_PATH_INVALID_REQUEST = 3,
    BTS_PATH_BUDGET_EXCEEDED = 4,
    BTS_PATH_STALE_VOLUME = 5,
    BTS_PATH_CANCELLED = 6,
    BTS_PATH_TIMED_OUT = 7
} BtsPathResultStatus;
typedef struct BtsEstimateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t status;
    float cost;
    BtsVec3 endpoint;
    float endpoint_projection_tolerance;
    uint32_t has_path;
    uint32_t reserved;
} BtsEstimateInfo;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_info(const BtsNavigationProvider* value, BtsProviderInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_query_capabilities(
    const BtsNavigationProvider* value, BtsQueryCapabilities* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_inspect(const BtsNavigationProvider* value,
                                const BtsInspectionSettings* settings,
                                BtsNavigationInspection** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_capture_constraint(const BtsNavigationProvider* value,
                                           const BtsNavigationPath* path,
                                           BtsRetainedConstraint** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_constraint_destroy(BtsRetainedConstraint* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_stamp(
    const BtsRetainedConstraint* value, BtsTrajectoryConstraintStamp* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_contains(
    const BtsRetainedConstraint* value, const BtsVec3* point, uint32_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_constraint_permits_segment(const BtsRetainedConstraint* value,
                                          const BtsVec3* start,
                                          const BtsVec3* end,
                                          float radius,
                                          uint32_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_constraint_preferred_room(const BtsRetainedConstraint* value,
                                         const BtsVec3* point,
                                         float radius,
                                         float horizon,
                                         float* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_estimate(const BtsNavigationProvider* value,
                                 const BtsNavigationPathQuery* query,
                                 BtsNavigationEstimate** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_estimate_destroy(BtsNavigationEstimate* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_estimate_info(const BtsNavigationEstimate* value, BtsEstimateInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_estimate_path(const BtsNavigationEstimate* value, BtsNavigationPath** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_estimate_message(
    const BtsNavigationEstimate* value, char* output, uint64_t capacity, uint64_t* count);

/** Borrowed callback view; keep the owner alive and serialize its destruction throughout use. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_callbacks(
    const BtsRetainedConstraint* value, BtsTrajectoryConstraint* output);
/** ABI 1.58: bounded native repair of single-volume routes; topology/actions are refused. */
typedef struct BtsNavigationReplan BtsNavigationReplan;
typedef enum BtsReplanLevel {
    BTS_REPLAN_LOCAL_AVOIDANCE = 0,
    BTS_REPLAN_PARTIAL_REPLAN = 1,
    BTS_REPLAN_FULL_REPLAN = 2,
    BTS_REPLAN_FAILED = 3
} BtsReplanLevel;
typedef struct BtsReplanSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_validated_segments;
    uint64_t maximum_repair_candidates;
    uint32_t enable_partial_replan;
    uint32_t reserved;
} BtsReplanSettings;
#define BTS_REPLAN_SETTINGS_INIT                                                                   \
    {sizeof(BtsReplanSettings),                                                                    \
     1,                                                                                            \
     BTS_CONFIG_PLANNING_REPAIR_MAXIMUM_VALIDATED_SEGMENTS,                                        \
     BTS_CONFIG_PLANNING_REPAIR_MAXIMUM_REPAIR_CANDIDATES,                                         \
     BTS_CONFIG_PLANNING_REPAIR_ENABLE_PARTIAL_REPLAN,                                             \
     0}
typedef struct BtsReplanInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t level;
    uint32_t status;
    uint64_t rejoin_point_index;
    uint64_t validated_segments;
    uint64_t repair_candidates_evaluated;
    uint64_t reused_path_points;
    uint64_t searched_nodes;
    uint32_t has_path;
    uint32_t reserved;
} BtsReplanInfo;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_volume_repair(const BtsNavigationVolume* volume,
                             const BtsNavigationPath* path,
                             const BtsNavigationPathQuery* query,
                             const BtsReplanSettings* settings,
                             BtsNavigationReplan** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_replan_destroy(BtsNavigationReplan* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_replan_info(const BtsNavigationReplan* value, BtsReplanInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_replan_path(const BtsNavigationReplan* value, BtsNavigationPath** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_replan_message(
    const BtsNavigationReplan* value, char* output, uint64_t capacity, uint64_t* count);

/** ABI 1.59: revisioned semantic areas; captured policies use the shared spatial contract. */
typedef struct BtsSemanticLayer BtsSemanticLayer;
typedef struct BtsSemanticSnapshot BtsSemanticSnapshot;
typedef enum BtsSemanticKind {
    BTS_SEMANTIC_NONE = 0,
    BTS_SEMANTIC_DOOR = 1,
    BTS_SEMANTIC_STAIRS = 2,
    BTS_SEMANTIC_WATER = 3,
    BTS_SEMANTIC_ROAD = 4,
    BTS_SEMANTIC_AIR = 5,
    BTS_SEMANTIC_VENT = 6,
    BTS_SEMANTIC_COVER = 7,
    BTS_SEMANTIC_DANGER = 8,
    BTS_SEMANTIC_RESTRICTED = 9
} BtsSemanticKind;
typedef struct BtsSemanticArea {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t id;
    BtsAabb bounds;
    uint64_t action;
    uint64_t user_data;
    uint32_t semantic;
    float traversal_cost_multiplier;
    int32_t priority;
    uint32_t blocked;
} BtsSemanticArea;
/** No header: bulk output records contain a versioned area and its path point index. */
typedef struct BtsSemanticAnnotation {
    uint64_t path_point_index;
    BtsSemanticArea area;
} BtsSemanticAnnotation;
typedef struct BtsSemanticPolicySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t allowed_semantics_mask;
    uint32_t allow_blocked_areas;
} BtsSemanticPolicySettings;
#define BTS_SEMANTIC_POLICY_SETTINGS_INIT                                                          \
    {sizeof(BtsSemanticPolicySettings), BTS_NATIVE_STRUCT_VERSION_1, UINT32_MAX, 0}
/** put: id zero adds; nonzero updates an existing area. No match returns NOT_READY.
 * Snapshots own coherent generations; policies retain them. resolve/find return NOT_READY
 * on absence. annotate uses a sizing call (null output, capacity zero); insufficient capacity
 * returns BUDGET_EXCEEDED without partial writes. All owners require their destroy function. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_create(BtsSemanticLayer** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_semantic_destroy(BtsSemanticLayer* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_put(BtsSemanticLayer* value, const BtsSemanticArea* area, uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_remove(BtsSemanticLayer* value, uint64_t id);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_clear(BtsSemanticLayer* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_revision(const BtsSemanticLayer* value, uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_snapshot(const BtsSemanticLayer* value, BtsSemanticSnapshot** output);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_semantic_snapshot_destroy(BtsSemanticSnapshot* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_info(
    const BtsSemanticSnapshot* value, uint64_t* revision, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_area(
    const BtsSemanticSnapshot* value, uint64_t index, BtsSemanticArea* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_find(
    const BtsSemanticSnapshot* value, uint64_t id, BtsSemanticArea* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_semantic_snapshot_resolve(
    const BtsSemanticSnapshot* value, const BtsVec3* point, BtsSemanticArea* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_snapshot_annotate(const BtsSemanticSnapshot* value,
                                          const BtsNavigationPath* path,
                                          BtsSemanticAnnotation* output,
                                          uint64_t capacity,
                                          uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_semantic_snapshot_policy(const BtsSemanticSnapshot* value,
                                        const BtsSemanticPolicySettings* settings,
                                        BtsNavigationQueryPolicy** output);

/** ABI 1.60: native read-only Volume spatial queries. The direct-volume owner observes
 * edits (serialize queries and mutation); the provider owner retains its captured generation.
 * These factories never clone the source. Non-Volume providers report NOT_SUPPORTED. */
typedef struct BtsSpatialQueries BtsSpatialQueries;
typedef struct BtsSpatialQuerySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float agent_radius;
    float maximum_projection_distance;
    uint64_t maximum_visited_voxels;
    uint64_t random_attempt_budget;
    uint64_t random_seed;
    /** Optional retained ledger for projection scratch only, borrowed for this call. */
    const BtsRetainedBudget* scratch_budget;
} BtsSpatialQuerySettings;
#define BTS_SPATIAL_QUERY_SETTINGS_INIT                                                            \
    {sizeof(BtsSpatialQuerySettings),                                                              \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     BTS_CONFIG_VOLUME_QUERY_MAXIMUM_PROJECTION_DISTANCE,                                          \
     BTS_CONFIG_VOLUME_QUERY_MAXIMUM_VISITED_VOXELS,                                               \
     BTS_CONFIG_VOLUME_QUERY_RANDOM_ATTEMPT_BUDGET,                                                \
     BTS_CONFIG_VOLUME_QUERY_RANDOM_SEED,                                                          \
     NULL}
typedef struct BtsSpatialProjection {
    uint32_t struct_size;
    uint32_t struct_version;
    BtsVec3 position;
    BtsInt3 voxel;
    float distance;
    uint32_t found;
} BtsSpatialProjection;
#define BTS_SPATIAL_PROJECTION_INIT                                                                \
    {sizeof(BtsSpatialProjection), BTS_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, 0, 0}
/** Scalar projection returns NOT_READY when no point is found. Batch output retains one
 * record per input, with found=0 for misses. Arrays require count elements; random output
 * requires requested_count elements and reports the actual count (possibly smaller).
 * Invalid requests and scratch exhaustion never partially write the output arrays. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_spatial_queries(
    const BtsNavigationVolume* volume, BtsSpatialQueries** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_spatial_queries(
    const BtsNavigationProvider* provider, BtsSpatialQueries** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_spatial_destroy(BtsSpatialQueries* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_spatial_navigable(
    const BtsSpatialQueries* value, const BtsVec3* point, float radius, uint32_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_navigable_batch(const BtsSpatialQueries* value,
                                       const BtsVec3* points,
                                       uint64_t count,
                                       float radius,
                                       uint32_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_project(const BtsSpatialQueries* value,
                               const BtsVec3* point,
                               const BtsSpatialQuerySettings* settings,
                               BtsSpatialProjection* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_project_batch(const BtsSpatialQueries* value,
                                     const BtsVec3* points,
                                     uint64_t count,
                                     const BtsSpatialQuerySettings* settings,
                                     BtsSpatialProjection* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_random(const BtsSpatialQueries* value,
                              const BtsAabb* region,
                              uint64_t requested_count,
                              const BtsSpatialQuerySettings* settings,
                              BtsVec3* output,
                              uint64_t* count);

/** ABI 1.61: exact native ray/cone results. All sources share one coordinate frame.
 * No cross-volume gap is inferred to be occupied. Source handles must remain valid for the call;
 * returned results own all their data and survive source closure. */
typedef struct BtsRaycastResult BtsRaycastResult;
typedef struct BtsConeCastResult BtsConeCastResult;
typedef struct BtsRaycastQuery {
    uint32_t struct_size, struct_version;
    BtsVec3 start, end;
    float radius;
    uint32_t collect_traversal;
} BtsRaycastQuery;
#define BTS_RAYCAST_QUERY_INIT                                                                     \
    {sizeof(BtsRaycastQuery), BTS_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, 0, 0}
/** Volume-qualified cell. Identity zero denotes no hit, never an implicit world volume. */
typedef struct BtsVolumeVoxel {
    uint64_t volume;
    BtsInt3 voxel;
    uint32_t reserved;
} BtsVolumeVoxel;
typedef struct BtsRaycastInfo {
    uint32_t struct_size, struct_version;
    uint32_t blocked;
    float fraction;
    BtsVec3 position, normal;
    BtsInt3 voxel;
    uint32_t reserved;
    uint64_t visited_voxel_count;
    uint64_t volume;
    uint64_t traversal_count;
    uint64_t hit_traversal_count;
} BtsRaycastInfo;
#define BTS_RAYCAST_INFO_INIT                                                                      \
    {sizeof(BtsRaycastInfo),                                                                       \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct BtsConeCastQuery {
    uint32_t struct_size, struct_version;
    BtsVec3 origin, direction;
    float length, half_angle_radians;
    uint64_t maximum_results;
} BtsConeCastQuery;
#define BTS_CONE_CAST_QUERY_INIT                                                                   \
    {sizeof(BtsConeCastQuery),                                                                     \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {1, 0, 0},                                                                                    \
     BTS_CONFIG_VOLUME_QUERY_CONE_LENGTH,                                                          \
     BTS_CONFIG_VOLUME_QUERY_CONE_HALF_ANGLE_RADIANS,                                              \
     BTS_CONFIG_VOLUME_QUERY_MAXIMUM_CONE_RESULTS}
typedef struct BtsConeCastInfo {
    uint32_t struct_size, struct_version;
    uint64_t tested_voxel_count;
    uint64_t voxel_count;
    uint32_t truncated, reserved;
} BtsConeCastInfo;
#define BTS_CONE_CAST_INFO_INIT {sizeof(BtsConeCastInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
/** Traversal collection is optional. hit_only=0 copies every volume visit in source order;
 * hit_only=1 copies the selected hit's native traversal. Single-volume queries preserve their
 * complete native traversal even without a hit. Ranges are validated before any output write.
 * Cone maximum_results bounds emitted cells, not total tested cells or occupied-cell scratch.
 * Invalid cone geometry keeps the native empty-result semantics; truncated preserves native rules.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_spatial_trace(
    const BtsSpatialQueries* source, const BtsRaycastQuery* query, BtsRaycastResult** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_trace_many(const BtsSpatialQueries* const* sources,
                                  uint64_t count,
                                  const BtsRaycastQuery* query,
                                  BtsRaycastResult** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_raycast_destroy(BtsRaycastResult* result);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_raycast_info(const BtsRaycastResult* result, BtsRaycastInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_raycast_traversal(const BtsRaycastResult* result,
                                 uint32_t hit_only,
                                 uint64_t first,
                                 uint64_t count,
                                 BtsVolumeVoxel* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_spatial_cone(
    const BtsSpatialQueries* source, const BtsConeCastQuery* query, BtsConeCastResult** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_cone_many(const BtsSpatialQueries* const* sources,
                                 uint64_t count,
                                 const BtsConeCastQuery* query,
                                 BtsConeCastResult** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_cone_destroy(BtsConeCastResult* result);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_cone_info(const BtsConeCastResult* result, BtsConeCastInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_cone_voxels(
    const BtsConeCastResult* result, uint64_t first, uint64_t count, BtsVolumeVoxel* output);

/** ABI 1.62: connectivity queries use the same native query policy/observer contracts.
 * Only complete routes certify reachability. Batch misses preserve input order.
 * query.start is the origin; query.goal is ignored by batch/random operations.
 * Random sampling filters at most requested_count candidates, without refilling rejected points.
 * Scratch settings cover spatial projection, not searches or result arrays.
 * Source mutation/closure must be serialized with calls. */
typedef struct BtsReachabilityDistance {
    float length;
    uint32_t found;
} BtsReachabilityDistance;
typedef struct BtsReachablePoint {
    BtsVec3 position;
    float path_length;
} BtsReachablePoint;
/** Owned geometric samples. Quota admission failure returns BUDGET_EXCEEDED without a result.
 * Sampling interpolates action spans too; it is not a physical trajectory certificate. */
typedef struct BtsPathSamples BtsPathSamples;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_path_length(const BtsSpatialQueries* source,
                                   const BtsNavigationPathQuery* query,
                                   BtsReachabilityDistance* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_path_lengths(const BtsSpatialQueries* source,
                                    const BtsNavigationPathQuery* query,
                                    const BtsVec3* goals,
                                    uint64_t count,
                                    BtsReachabilityDistance* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_random_reachable(const BtsSpatialQueries* source,
                                        const BtsNavigationPathQuery* query,
                                        const BtsAabb* region,
                                        uint64_t requested_count,
                                        const BtsSpatialQuerySettings* settings,
                                        BtsReachablePoint* output,
                                        uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_sample(const BtsNavigationPath* path,
                           float spacing,
                           uint64_t maximum_samples,
                           BtsPathSamples** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_path_samples_destroy(BtsPathSamples* samples);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_samples_count(const BtsPathSamples* samples, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_samples_copy(
    const BtsPathSamples* samples, uint64_t first, uint64_t count, BtsVec3* output);

/** ABI 1.63: revision-bound tactical data and native candidate ranking.
 * Results retain the source Volume and own region data. Live-source mutations invalidate ranking,
 * not reading the retained graph. Failed builds still return an owned diagnostic result.
 * Region limits cap retained output, not all construction work or peak memory. */
typedef struct BtsTacticalResult BtsTacticalResult;
typedef enum BtsTacticalBuildStatus {
    BTS_TACTICAL_SUCCESS = 0,
    BTS_TACTICAL_INVALID_SETTINGS = 1,
    BTS_TACTICAL_BUDGET_EXCEEDED = 2,
    BTS_TACTICAL_STALE_VOLUME = 3
} BtsTacticalBuildStatus;
typedef enum BtsVisibilityPreference {
    BTS_VISIBILITY_IGNORE = 0,
    BTS_VISIBILITY_PREFER_VISIBLE = 1,
    BTS_VISIBILITY_PREFER_HIDDEN = 2
} BtsVisibilityPreference;
typedef struct BtsTacticalSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_enumerated_voxels, maximum_regions, maximum_visibility_pairs;
    uint32_t build_visibility, reserved;
} BtsTacticalSettings;
#define BTS_TACTICAL_SETTINGS_INIT                                                                 \
    {sizeof(BtsTacticalSettings),                                                                  \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_PLANNING_TACTICAL_MAXIMUM_ENUMERATED_VOXELS,                                       \
     BTS_CONFIG_PLANNING_TACTICAL_MAXIMUM_REGIONS,                                                 \
     BTS_CONFIG_PLANNING_TACTICAL_MAXIMUM_VISIBILITY_PAIRS,                                        \
     BTS_CONFIG_PLANNING_TACTICAL_BUILD_VISIBILITY,                                                \
     0}
typedef struct BtsTacticalInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t volume, revision, region_count;
} BtsTacticalInfo;
#define BTS_TACTICAL_INFO_INIT                                                                     \
    {sizeof(BtsTacticalInfo),                                                                      \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_TACTICAL_INVALID_SETTINGS,                                                                \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct BtsTacticalRegion {
    uint32_t struct_size, struct_version, id, reserved;
    BtsAabb bounds;
    BtsVec3 center;
    uint32_t reserved2;
    uint64_t voxel_count, adjacent_count, visible_count;
} BtsTacticalRegion;
#define BTS_TACTICAL_REGION_INIT                                                                   \
    {sizeof(BtsTacticalRegion),                                                                    \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct BtsTacticalQuery {
    uint32_t struct_size, struct_version;
    BtsVec3 origin;
    uint32_t visibility;
    const BtsVec3* observers;
    uint64_t observer_count;
    float distance_weight, visibility_weight, space_weight;
    uint32_t reserved;
    uint64_t maximum_results;
} BtsTacticalQuery;
#define BTS_TACTICAL_QUERY_INIT                                                                    \
    {sizeof(BtsTacticalQuery),                                                                     \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     BTS_CONFIG_PLANNING_TACTICAL_QUERY_VISIBILITY,                                                \
     NULL,                                                                                         \
     0,                                                                                            \
     BTS_CONFIG_PLANNING_TACTICAL_QUERY_DISTANCE_WEIGHT,                                           \
     BTS_CONFIG_PLANNING_TACTICAL_QUERY_VISIBILITY_WEIGHT,                                         \
     BTS_CONFIG_PLANNING_TACTICAL_QUERY_SPACE_WEIGHT,                                              \
     0,                                                                                            \
     BTS_CONFIG_PLANNING_TACTICAL_QUERY_MAXIMUM_RESULTS}
typedef struct BtsTacticalCandidate {
    uint32_t region, reserved;
    BtsVec3 position;
    float score;
    uint64_t visible_observer_count;
} BtsTacticalCandidate;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_create(const BtsSpatialQueries* source,
                               const BtsTacticalSettings* settings,
                               BtsTacticalResult** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_tactical_destroy(BtsTacticalResult* result);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_info(const BtsTacticalResult* result, BtsTacticalInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tactical_message(
    const BtsTacticalResult* result, char* output, uint64_t capacity, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tactical_region(
    const BtsTacticalResult* result, uint64_t index, BtsTacticalRegion* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_region_indices(const BtsTacticalResult* result,
                                       uint64_t index,
                                       uint32_t visible,
                                       uint64_t first,
                                       uint64_t count,
                                       uint32_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_find_best(const BtsTacticalResult* result,
                                  const BtsTacticalQuery* query,
                                  BtsTacticalCandidate* output,
                                  uint64_t capacity,
                                  uint64_t* count);

/** ABI 1.64: retained Volume trajectory tracking. Single owner; serialize updates.
 * Updating may retarget the supplied trajectory, never performs a new graph search.
 * Replan/invalid outcomes preserve the last projection, matching the native tracker. */
typedef struct BtsTrajectoryTracker BtsTrajectoryTracker;
typedef enum BtsTrajectoryTrackingStatus {
    BTS_TRACKING_CURRENT = 0,
    BTS_TRACKING_RETARGETED = 1,
    BTS_TRACKING_REPLAN_REQUIRED = 2,
    BTS_TRACKING_INVALID = 3
} BtsTrajectoryTrackingStatus;
typedef struct BtsTrajectoryTrackingSettings {
    uint32_t struct_size, struct_version;
    float maximum_deviation, target_movement_threshold, projection_spacing;
    uint32_t reserved;
    uint64_t maximum_projection_samples;
} BtsTrajectoryTrackingSettings;
#define BTS_TRAJECTORY_TRACKING_SETTINGS_INIT                                                      \
    {sizeof(BtsTrajectoryTrackingSettings),                                                        \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_TRAJECTORY_TRACKING_MAXIMUM_DEVIATION,                                             \
     BTS_CONFIG_TRAJECTORY_TRACKING_TARGET_MOVEMENT_THRESHOLD,                                     \
     BTS_CONFIG_TRAJECTORY_TRACKING_PROJECTION_SPACING,                                            \
     0,                                                                                            \
     BTS_CONFIG_TRAJECTORY_TRACKING_MAXIMUM_PROJECTION_SAMPLES}
typedef struct BtsTrajectoryTrackingInfo {
    uint32_t struct_size, struct_version, status;
    float projected_distance, deviation;
    uint32_t reserved;
} BtsTrajectoryTrackingInfo;
#define BTS_TRAJECTORY_TRACKING_INFO_INIT                                                          \
    {sizeof(BtsTrajectoryTrackingInfo), BTS_NATIVE_STRUCT_VERSION_1, BTS_TRACKING_INVALID, 0, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tracker_create(const BtsSpatialQueries* source,
                              const BtsTrajectoryTrackingSettings* settings,
                              BtsTrajectoryTracker** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_tracker_destroy(BtsTrajectoryTracker* tracker);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tracker_update(BtsTrajectoryTracker* tracker,
                              BtsNavigationTrajectory* trajectory,
                              const BtsVec3* agent,
                              const BtsVec3* target,
                              BtsTrajectoryTrackingInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tracker_info(const BtsTrajectoryTracker* tracker, BtsTrajectoryTrackingInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tracker_reset(BtsTrajectoryTracker* tracker);

/** ABI 1.65: native autonomous Volume navigation over retained world/scheduler/modifiers.
 * Single gameplay owner; update with observed motion. No physics or key input is simulated. */
typedef struct BtsNavigator BtsNavigator;
typedef struct BtsNavigatorEvents BtsNavigatorEvents;
typedef enum BtsNavigationMoveState {
    BTS_MOVE_IDLE = 0,
    BTS_MOVE_AWAITING_PATH = 1,
    BTS_MOVE_MOVING = 2,
    BTS_MOVE_HOLDING = 3,
    BTS_MOVE_SUCCEEDED = 4,
    BTS_MOVE_FAILED = 5,
    BTS_MOVE_CANCELLED = 6
} BtsNavigationMoveState;
typedef enum BtsNavigationMoveEventType {
    BTS_MOVE_EVENT_REQUESTED = 0,
    BTS_MOVE_EVENT_PATH_READY = 1,
    BTS_MOVE_EVENT_REPLANNING = 2,
    BTS_MOVE_EVENT_DESTINATION_REACHED = 3,
    BTS_MOVE_EVENT_COMPLETED = 4,
    BTS_MOVE_EVENT_FAILED = 5,
    BTS_MOVE_EVENT_CANCELLED = 6
} BtsNavigationMoveEventType;
typedef enum BtsNavigatorRequestKind {
    BTS_NAVIGATOR_MOVE_TO = 0,
    BTS_NAVIGATOR_MOVE_THROUGH = 1,
    BTS_NAVIGATOR_TRACK = 2
} BtsNavigatorRequestKind;
typedef struct BtsNavigationMoveSettings {
    uint32_t struct_size, struct_version;
    const BtsNavigationPathQuery* query;
    const BtsUsagePolicy* usage;
    float maximum_inter_volume_gap, arrival_distance, tracked_target_repath_distance,
        replan_check_interval;
    int32_t query_priority;
    uint32_t reserved;
    uint64_t maximum_replans, maximum_query_runtime_ms;
} BtsNavigationMoveSettings;
#define BTS_NAVIGATION_MOVE_SETTINGS_INIT                                                          \
    {sizeof(BtsNavigationMoveSettings),                                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     BTS_CONFIG_RUNTIME_NAVIGATOR_MAXIMUM_INTER_VOLUME_GAP,                                        \
     BTS_CONFIG_RUNTIME_NAVIGATOR_ARRIVAL_DISTANCE,                                                \
     BTS_CONFIG_RUNTIME_NAVIGATOR_TRACKED_TARGET_REPATH_DISTANCE,                                  \
     BTS_CONFIG_RUNTIME_NAVIGATOR_REPLAN_CHECK_INTERVAL,                                           \
     BTS_CONFIG_RUNTIME_NAVIGATOR_QUERY_PRIORITY,                                                  \
     0,                                                                                            \
     BTS_CONFIG_RUNTIME_NAVIGATOR_MAXIMUM_REPLANS,                                                 \
     BTS_CONFIG_RUNTIME_NAVIGATOR_MAXIMUM_QUERY_RUNTIME}
typedef struct BtsNavigatorInfo {
    uint32_t struct_size, struct_version, state, reserved;
    uint64_t request;
} BtsNavigatorInfo;
#define BTS_NAVIGATOR_INFO_INIT                                                                    \
    {sizeof(BtsNavigatorInfo), BTS_NATIVE_STRUCT_VERSION_1, BTS_MOVE_IDLE, 0, 0}
typedef struct BtsNavigatorOutput {
    uint32_t struct_size, struct_version, state, reserved;
    uint64_t request;
    BtsMovementCommand movement;
    BtsVec3 destination;
    uint32_t reserved2;
    uint64_t destinations_remaining, replan_count;
} BtsNavigatorOutput;
#define BTS_NAVIGATOR_OUTPUT_INIT                                                                  \
    {sizeof(BtsNavigatorOutput),                                                                   \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_MOVE_IDLE,                                                                                \
     0,                                                                                            \
     0,                                                                                            \
     BTS_MOVEMENT_COMMAND_INIT,                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct BtsNavigationMoveEvent {
    uint32_t type, path_status;
    uint64_t request;
    BtsVec3 destination;
    uint32_t reserved;
} BtsNavigationMoveEvent;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_create(const BtsNavigationWorld* world,
                                const BtsNavigationScheduler* scheduler,
                                const BtsNavigationModifiers* modifiers,
                                const BtsNavigationAgentProfile* agent,
                                const BtsMovementControllerSettings* controller,
                                BtsNavigator** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_navigator_destroy(BtsNavigator* navigator);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_request(BtsNavigator* navigator,
                                 uint32_t kind,
                                 const BtsVec3* position,
                                 const BtsVec3* destinations,
                                 uint64_t count,
                                 const BtsNavigationMoveSettings* settings,
                                 uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_update_target(
    BtsNavigator* navigator, const BtsVec3* target, uint32_t* accepted);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_append_destination(
    BtsNavigator* navigator, const BtsVec3* destination, uint32_t* accepted);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_look_target(
    BtsNavigator* navigator, const BtsVec3* target, uint32_t* accepted);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_stop(BtsNavigator* navigator, uint32_t* accepted);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_cancel(BtsNavigator* navigator, uint32_t* accepted);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_reset(BtsNavigator* navigator);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_update(BtsNavigator* navigator,
                                const BtsMovementState* state,
                                float delta_time,
                                BtsNavigatorOutput* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_info(const BtsNavigator* navigator, BtsNavigatorInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_drain_events(BtsNavigator* navigator, BtsNavigatorEvents** output);
BTS_NATIVE_API void BTS_NATIVE_CALL
bts_navigation_navigator_events_destroy(BtsNavigatorEvents* events);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_events_count(const BtsNavigatorEvents* events, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_event(
    const BtsNavigatorEvents* events, uint64_t index, BtsNavigationMoveEvent* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_event_message(const BtsNavigatorEvents* events,
                                       uint64_t index,
                                       char* output,
                                       uint64_t capacity,
                                       uint64_t* count);

/** ABI 1.66: retained host oracle. Callbacks and user_data are copied/retained.
 * The snapshot must be immutable and match the path's exact source and revision. */
typedef struct BtsRetainedConstraintSettings {
    uint32_t struct_size, struct_version;
    const BtsTrajectoryConstraint* callbacks;
    void* user_data;
    void(BTS_NATIVE_CALL* retain)(void*);
    void(BTS_NATIVE_CALL* release)(void*);
} BtsRetainedConstraintSettings;
#define BTS_RETAINED_CONSTRAINT_SETTINGS_INIT                                                      \
    {sizeof(BtsRetainedConstraintSettings), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
/** Copies validated owned inspection geometry. Host callbacks must honor the supplied budgets.
 * Callback output handles transfer ownership to native even when the callback returns an error. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_inspection_create(const BtsInspectionInfo* info,
                                 const BtsInspectionPrimitive* primitives,
                                 uint64_t count,
                                 BtsNavigationInspection** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_create(
    const BtsRetainedConstraintSettings* settings, BtsRetainedConstraint** output);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_retain(
    const BtsRetainedConstraint* source, BtsRetainedConstraint** output);

/** ABI 1.67: existing single-Volume post-processing services. No search is performed.
 * Validation checks consecutive geometric segments, not path provenance or actions.
 * Processing copies the path; unsupported topology/actions or failed validation return NOT_READY.
 * Source edits must be serialized. Query endpoints are used only by evaluate_segment. */
typedef struct BtsSegmentEvaluation {
    uint32_t struct_size, struct_version, valid;
    float cost, minimum_clearance;
    uint32_t reserved;
    uint64_t validation_samples;
} BtsSegmentEvaluation;
#define BTS_SEGMENT_EVALUATION_INIT                                                                \
    {sizeof(BtsSegmentEvaluation), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0}
typedef struct BtsPathValidation {
    uint32_t struct_size, struct_version, valid, reserved;
    uint64_t validation_samples;
} BtsPathValidation;
#define BTS_PATH_VALIDATION_INIT {sizeof(BtsPathValidation), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_evaluate_segment(const BtsSpatialQueries* source,
                                        const BtsNavigationPathQuery* query,
                                        BtsSegmentEvaluation* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_validate_path(const BtsSpatialQueries* source,
                                     const BtsNavigationPath* path,
                                     const BtsNavigationPathQuery* query,
                                     BtsPathValidation* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_process_path(const BtsSpatialQueries* source,
                                    const BtsNavigationPath* path,
                                    const BtsNavigationPathQuery* query,
                                    BtsNavigationPath** output);

/** ABI 1.69: shared opt-in Volume/Surface residency policy. Pins never bypass budgets. */
typedef struct BtsNavigationResidencySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float prediction_seconds;
    float retention_distance;
    float rebuild_cost_weight;
    uint32_t evict_under_pressure;
} BtsNavigationResidencySettings;
#define BTS_NAVIGATION_RESIDENCY_SETTINGS_INIT \
    {sizeof(BtsNavigationResidencySettings), BTS_NATIVE_STRUCT_VERSION_1, \
     BTS_CONFIG_RUNTIME_RESIDENCY_PREDICTION_SECONDS, BTS_CONFIG_RUNTIME_RESIDENCY_RETENTION_DISTANCE, \
     BTS_CONFIG_RUNTIME_RESIDENCY_REBUILD_COST_WEIGHT, BTS_CONFIG_RUNTIME_RESIDENCY_EVICT_UNDER_PRESSURE}
typedef struct BtsNavigationResidencyHint {
    uint32_t struct_size;
    uint32_t struct_version;
    float rebuild_cost_ms;
    uint32_t pinned;
} BtsNavigationResidencyHint;
#define BTS_NAVIGATION_RESIDENCY_HINT_INIT \
    {sizeof(BtsNavigationResidencyHint), BTS_NATIVE_STRUCT_VERSION_1, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_residency(BtsNavigationStreaming* stream, const BtsNavigationResidencySettings* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_residency_hint(BtsNavigationStreaming* stream, uint64_t id, const BtsNavigationResidencyHint* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_invoker_velocity(BtsNavigationStreaming* stream, uint64_t id, const BtsVec3* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_residency(BtsSurfaceStreaming* stream, const BtsNavigationResidencySettings* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_residency_hint(BtsSurfaceStreaming* stream, uint64_t id, const BtsNavigationResidencyHint* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_surface_streaming_invoker_velocity(BtsSurfaceStreaming* stream, uint64_t id, const BtsVec3* value);

/** ABI 1.68: native one-shot path batches. Only cancellation may overlap execution.
 * Each result receives an equal share of the payload quota, excluding query scratch.
 * Query policies and the provider are retained. Destroy only after execution returns. */
typedef struct BtsPathBatch BtsPathBatch;
typedef struct BtsPathBatchSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_queries;
    uint64_t maximum_result_bytes;
    uint64_t worker_count;
} BtsPathBatchSettings;
#define BTS_PATH_BATCH_SETTINGS_INIT                                                               \
    {sizeof(BtsPathBatchSettings),                                                                 \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_PATHFINDING_BATCH_MAXIMUM_QUERIES,                                                 \
     BTS_CONFIG_PATHFINDING_BATCH_MAXIMUM_RESULT_BYTES,                                            \
     BTS_CONFIG_PATHFINDING_BATCH_WORKER_COUNT}
/** Result status uses BTS_PATH_*; a non-null returned path is independently owned. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_create(
    const BtsNavigationProvider*, const BtsPathBatchSettings*, BtsPathBatch**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_batch_add(BtsPathBatch*, const BtsNavigationPathQuery*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_execute(BtsPathBatch*);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_batch_cancel(BtsPathBatch*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_count(const BtsPathBatch*,
                                                                              uint64_t*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_result(const BtsPathBatch*,
                                                                               uint64_t,
                                                                               uint32_t*,
                                                                               BtsNavigationPath**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_batch_destroy(BtsPathBatch*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_ground_capture_provider(const BtsGroundNavigation*, BtsNavigationProvider**);

/** ABI 1.74: bounded formation target assignment. Capacity spheres of custom slots
 * must be disjoint. Routing/execution is a separate host operation. Only cancel
 * may overlap execution; other operations and destruction must be serialized. */
typedef struct BtsNavigationFormation BtsNavigationFormation;
enum BtsFormationShape {
    BTS_FORMATION_LINE = 0, BTS_FORMATION_COLUMN = 1, BTS_FORMATION_GRID = 2,
    BTS_FORMATION_WEDGE = 3, BTS_FORMATION_CIRCLE = 4, BTS_FORMATION_CUSTOM = 5
};
typedef struct BtsFormationSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_slots, maximum_evaluations;
    uint32_t shape, reserved;
    uint64_t columns;
    float spacing, corridor_width, clearance_margin;
    uint32_t reserved2;
    double switch_penalty;
    /** ABI 1.114: optional candidate limit; old 72-byte input preserves one matching. */
    uint64_t maximum_assignments;
} BtsFormationSettings;
#define BTS_FORMATION_SETTINGS_INIT {sizeof(BtsFormationSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_PATHFINDING_FORMATION_MAXIMUM_AGENTS, BTS_CONFIG_PATHFINDING_FORMATION_MAXIMUM_SLOTS, BTS_CONFIG_PATHFINDING_FORMATION_MAXIMUM_EVALUATIONS, BTS_CONFIG_PATHFINDING_FORMATION_SHAPE, 0, BTS_CONFIG_PATHFINDING_FORMATION_COLUMNS, BTS_CONFIG_PATHFINDING_FORMATION_SPACING, BTS_CONFIG_PATHFINDING_FORMATION_CORRIDOR_WIDTH, BTS_CONFIG_PATHFINDING_FORMATION_CLEARANCE_MARGIN, 0, BTS_CONFIG_PATHFINDING_FORMATION_SWITCH_PENALTY, BTS_CONFIG_PATHFINDING_FORMATION_MAXIMUM_ASSIGNMENTS}
typedef struct BtsFormationAgent {
    uint64_t id;
    BtsVec3 position;
    float radius, maximum_speed;
    uint32_t reserved;
    uint64_t previous_slot;
} BtsFormationAgent;
typedef struct BtsFormationSlot { uint64_t id; BtsVec3 position; float clearance; } BtsFormationSlot;
typedef struct BtsFormationAssignment {
    uint64_t agent, slot;
    BtsVec3 position;
    uint32_t reserved;
    double cost;
} BtsFormationAssignment;
typedef struct BtsFormationInfo {
    uint32_t struct_size, struct_version, status, shape, narrowed, reserved;
    uint64_t columns, evaluations, assignment_count;
    double total_cost;
} BtsFormationInfo;
#define BTS_FORMATION_INFO_INIT {sizeof(BtsFormationInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0}
/** ABI 1.90: generated layout only; no terrain or physical routing is implied.
 * Supply count output slots. Failure leaves slots untouched and publishes no partial layout. */
typedef struct BtsFormationLayoutInfo {
    uint32_t struct_size, struct_version, status, shape, narrowed, reserved;
    uint64_t columns, evaluations, slot_count;
} BtsFormationLayoutInfo;
#define BTS_FORMATION_LAYOUT_INFO_INIT {sizeof(BtsFormationLayoutInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_layout(
    const BtsFormationSettings*, const BtsPluginTransform*, uint64_t count, float radius,
    BtsFormationLayoutInfo*, BtsFormationSlot*, uint64_t capacity);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_create(const BtsFormationSettings* settings, BtsNavigationFormation** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_formation_destroy(BtsNavigationFormation* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_frame(BtsNavigationFormation* value, const BtsPluginTransform* frame);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_add(BtsNavigationFormation* value, const BtsFormationAgent* agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_slots(BtsNavigationFormation* value, const BtsFormationSlot* slots, uint64_t count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_costs(BtsNavigationFormation* value, const double* costs, uint64_t count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_execute(BtsNavigationFormation* value, double timeout_seconds);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_next(BtsNavigationFormation* value);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_formation_cancel(BtsNavigationFormation* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_info(const BtsNavigationFormation* value, BtsFormationInfo* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_formation_copy_assignments(const BtsNavigationFormation* value, uint64_t first, uint64_t count, BtsFormationAssignment* output);

/** ABI 1.73: bounded coarse CBS schedules. Only cancel may overlap execution;
 * results remain immutable and generation-tagged. Fine terrain/execution need adapters. */
typedef struct BtsNavigationMapf BtsNavigationMapf;
typedef struct BtsTimedPoint BtsTimedPoint;
typedef struct BtsMapfSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_nodes, maximum_portals, maximum_time_steps, maximum_high_level_nodes, maximum_low_level_states, maximum_expansions, maximum_retained_steps;
    double time_step_seconds;
} BtsMapfSettings;
#define BTS_MAPF_SETTINGS_INIT {sizeof(BtsMapfSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_AGENTS, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_NODES, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_PORTALS, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_TIME_STEPS, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_HIGH_LEVEL_NODES, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_LOW_LEVEL_STATES, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_EXPANSIONS, BTS_CONFIG_PATHFINDING_MAPF_MAXIMUM_RETAINED_STEPS, BTS_CONFIG_PATHFINDING_MAPF_TIME_STEP_SECONDS}
typedef struct BtsMapfAgent {
    uint64_t id, start, goal;
    float radius, maximum_speed;
} BtsMapfAgent;
typedef struct BtsMapfInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t generation, high_level_nodes, expanded_states, conflicts, route_count;
    double sum_arrival_seconds;
} BtsMapfInfo;
#define BTS_MAPF_INFO_INIT {sizeof(BtsMapfInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0}
typedef struct BtsMapfStep {
    uint64_t from, to, portal_index;
    double begin_seconds, end_seconds;
} BtsMapfStep;
typedef struct BtsMapfRouteInfo {
    uint32_t struct_size, struct_version;
    uint64_t agent;
    double arrival_seconds;
    uint64_t point_count, step_count;
} BtsMapfRouteInfo;
#define BTS_MAPF_ROUTE_INFO_INIT {sizeof(BtsMapfRouteInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_create(const BtsNavigationConnectivityGraph* graph, const BtsMapfSettings* settings, BtsNavigationMapf** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_mapf_destroy(BtsNavigationMapf* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_add(BtsNavigationMapf* value, const BtsMapfAgent* agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_execute(BtsNavigationMapf* value, double timeout_seconds);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_mapf_cancel(BtsNavigationMapf* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_info(const BtsNavigationMapf* value, BtsMapfInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_route_info(const BtsNavigationMapf* value, uint64_t route, BtsMapfRouteInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_copy_points(const BtsNavigationMapf* value, uint64_t route, uint64_t first, uint64_t count, BtsTimedPoint* output);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_mapf_copy_steps(const BtsNavigationMapf* value, uint64_t route, uint64_t first, uint64_t count, BtsMapfStep* output);

/** ABI 1.72: coarse reverse LPA* and flow fields. Status in info uses BTS_PATH_* values.
 * Fine paths/body clearance remain the responsibility of the domain query. */
typedef struct BtsNavigationIncremental BtsNavigationIncremental;
typedef struct BtsDomainRoutes BtsDomainRoutes;
typedef struct BtsProviderRoutes BtsProviderRoutes;
typedef struct BtsNavigationFlowField BtsNavigationFlowField;
enum {
    BTS_INCREMENTAL_REVERSE_LPA = 0,
    BTS_INCREMENTAL_D_STAR_LITE = 1,
    BTS_INCREMENTAL_BATCH_BELLMAN_FORD = 2
};
typedef struct BtsIncrementalSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_nodes, maximum_portals, maximum_expansions;
    /** ABI 1.77. Older 32-byte settings select reverse LPA*. */
    uint32_t algorithm, reserved;
    /** ABI 1.111: require fine terrain graphs for domain routes. Older sizes select 0. */
    uint32_t fine_graph, reserved2;
    /** ABI 1.113: optional retained graph/search ledger, shared beyond this handle's lifetime. */
    const BtsRetainedBudget* memory_budget;
    /** ABI 1.116: optional hardware backend. Earlier settings select CPU. */
    uint32_t compute_backend, reserved3;
} BtsIncrementalSettings;
#define BTS_INCREMENTAL_SETTINGS_INIT {sizeof(BtsIncrementalSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_PATHFINDING_INCREMENTAL_MAXIMUM_NODES, BTS_CONFIG_PATHFINDING_INCREMENTAL_MAXIMUM_PORTALS, BTS_CONFIG_PATHFINDING_INCREMENTAL_MAXIMUM_EXPANSIONS, BTS_CONFIG_PATHFINDING_INCREMENTAL_ALGORITHM, 0, BTS_CONFIG_PATHFINDING_INCREMENTAL_FINE_GRAPH, 0, NULL, BTS_CONFIG_PATHFINDING_INCREMENTAL_COMPUTE_BACKEND, 0}
enum { BTS_COMPUTE_CPU = 0, BTS_COMPUTE_VULKAN = 1 };
enum { BTS_COMPUTE_HARDWARE = 1, BTS_COMPUTE_BINARY64_COSTS = 2, BTS_COMPUTE_TIMESTAMPS = 4 };
typedef struct BtsComputeCapabilities {
    uint32_t struct_size, struct_version, backend, status, flags, algorithm;
    uint64_t maximum_storage_bytes;
    char device[256], message[256];
} BtsComputeCapabilities;
#define BTS_COMPUTE_CAPABILITIES_INIT {sizeof(BtsComputeCapabilities), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, {0}, {0}}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_compute_capabilities(uint32_t backend, uint32_t algorithm, BtsComputeCapabilities* output);


typedef struct BtsIncrementalInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t generation, goal, node_count, portal_count, expanded_nodes, reused_nodes, queued_nodes;
} BtsIncrementalInfo;
#define BTS_INCREMENTAL_INFO_INIT {sizeof(BtsIncrementalInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0}
typedef struct BtsFlowEntry {
    uint64_t node, next;
    double cost;
    BtsVec3 direction;
    uint32_t reachable;
    uint64_t portal_index;
} BtsFlowEntry;

/** ABI 1.103: retained complete routing through fine providers. flow=1 repairs all
 * landing states. Agent attachment retains ownership; null detaches future queries.
 * Changes to goal, policy or provider revisions invalidate cached fine costs. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_create(const BtsIncrementalSettings* settings, uint32_t flow, BtsDomainRoutes** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_domain_routes_destroy(BtsDomainRoutes* routes);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_clear(BtsDomainRoutes* routes);
/** ABI 1.112: independent retained copies and exact flow origins. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_copy(const BtsProviderRoutes*, BtsProviderRoutes**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_flow_copy_positions(const BtsNavigationFlowField*, uint64_t, uint64_t, BtsVec3*);

/** ABI 1.111: provider-owned fine graph queries and internal terrain diagnostics. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_source(BtsProviderRoutes*, const BtsNavigationProvider*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_create(const BtsNavigationProvider*, const BtsIncrementalSettings*, uint32_t, BtsProviderRoutes**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_provider_routes_destroy(BtsProviderRoutes*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_find(BtsProviderRoutes*, const BtsNavigationPathQuery*, BtsNavigationPath**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_field(BtsProviderRoutes*, const BtsNavigationPathQuery*, BtsNavigationFlowField**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_info(const BtsProviderRoutes*, BtsIncrementalInfo*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_routes_clear(BtsProviderRoutes*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_provider_info(const BtsDomainRoutes*, uint64_t, BtsIncrementalInfo*);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_domain_routes_info(const BtsDomainRoutes* routes, BtsIncrementalInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_set_domain_routes(BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent, const BtsDomainRoutes* routes);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_incremental_create(const BtsNavigationConnectivityGraph* graph, const BtsIncrementalSettings* settings, BtsNavigationIncremental** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_incremental_destroy(BtsNavigationIncremental* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_incremental_refresh(BtsNavigationIncremental* value, uint64_t goal, BtsIncrementalInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_incremental_find(BtsNavigationIncremental* value, uint64_t start, BtsNavigationCoarseRoute** route, BtsIncrementalInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_incremental_flow(BtsNavigationIncremental* value, BtsNavigationFlowField** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_incremental_info(const BtsNavigationIncremental* value, BtsIncrementalInfo* info);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_flow_destroy(BtsNavigationFlowField* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_flow_info(const BtsNavigationFlowField* value, BtsIncrementalInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_flow_copy_entries(const BtsNavigationFlowField* value, uint64_t first, uint64_t count, BtsFlowEntry* output);

/** ABI 1.71: congestion snapshots and continuous spherical space-time reservations.
 * Reserve the complete occupancy schedule, including waits and goal dwell. Reservations
 * do not certify terrain collision or execution; invalidate them when the world/frame changes. */
typedef struct BtsCongestion BtsCongestion;
typedef struct BtsReservations BtsReservations;
enum {
    BTS_RESERVATION_SUCCESS = 0, BTS_RESERVATION_INVALID_REQUEST = 1,
    BTS_RESERVATION_CONFLICT = 2, BTS_RESERVATION_STALE = 3,
    BTS_RESERVATION_BUDGET_EXCEEDED = 4
};
enum { BTS_CONGESTION_PROVIDER = 0, BTS_CONGESTION_WORLD = 1 };
typedef struct BtsCongestionSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_observations;
    double half_life_seconds, expiry_seconds;
    float blend_factor, deadband, maximum_penalty;
    uint32_t scope;
} BtsCongestionSettings;
#define BTS_CONGESTION_SETTINGS_INIT {sizeof(BtsCongestionSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_PATHFINDING_CONGESTION_MAXIMUM_OBSERVATIONS, BTS_CONFIG_PATHFINDING_CONGESTION_HALF_LIFE_SECONDS, BTS_CONFIG_PATHFINDING_CONGESTION_EXPIRY_SECONDS, BTS_CONFIG_PATHFINDING_CONGESTION_BLEND_FACTOR, BTS_CONFIG_PATHFINDING_CONGESTION_DEADBAND, BTS_CONFIG_PATHFINDING_CONGESTION_MAXIMUM_PENALTY, BTS_CONFIG_PATHFINDING_CONGESTION_SCOPE}
typedef struct BtsReservationSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_points;
    double delay_step_seconds;
    uint64_t maximum_delay_steps;
} BtsReservationSettings;
#define BTS_RESERVATION_SETTINGS_INIT {sizeof(BtsReservationSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_PATHFINDING_RESERVATIONS_MAXIMUM_AGENTS, BTS_CONFIG_PATHFINDING_RESERVATIONS_MAXIMUM_POINTS, BTS_CONFIG_PATHFINDING_RESERVATIONS_DELAY_STEP_SECONDS, BTS_CONFIG_PATHFINDING_RESERVATIONS_MAXIMUM_DELAY_STEPS}
typedef struct BtsTimedPoint {
    BtsVec3 position;
    uint32_t reserved;
    double seconds;
} BtsTimedPoint;
/** ABI 1.78. Borrowed schedule for atomic group publication; reserved must be zero. */
typedef struct BtsReservationRequest {
    uint64_t agent;
    float radius;
    uint32_t reserved;
    const BtsTimedPoint* points;
    uint64_t point_count;
} BtsReservationRequest;
/** ABI 1.78. Linear schedule sample; velocity is right-continuous, zero at the final knot. */
typedef struct BtsReservationSample {
    uint32_t struct_size, struct_version;
    uint32_t status, reserved;
    BtsVec3 position, velocity;
    double next_seconds;
    float radius;
    uint32_t reserved2;
} BtsReservationSample;
#define BTS_RESERVATION_SAMPLE_INIT {sizeof(BtsReservationSample), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, {0, 0, 0}, {0, 0, 0}, 0, 0, 0}
typedef struct BtsCongestionObservation {
    uint64_t id;
    BtsAabb bounds;
    float pressure;
    uint32_t reserved;
    double seconds;
} BtsCongestionObservation;
typedef struct BtsReservationConflict {
    uint32_t struct_size, struct_version;
    uint32_t status, reserved;
    uint64_t other_agent;
    double seconds;
} BtsReservationConflict;
#define BTS_RESERVATION_CONFLICT_INIT {sizeof(BtsReservationConflict), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
typedef struct BtsReservationInfo {
    uint32_t struct_size, struct_version;
    uint64_t revision;
    double seconds;
    uint64_t agents, points;
} BtsReservationInfo;
#define BTS_RESERVATION_INFO_INIT {sizeof(BtsReservationInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_create(const BtsCongestionSettings* settings, BtsCongestion** output);
/** ABI 1.75: retain an initialized world-scoped source for fresh per-request costs.
 * NULL detaches. The source handle may be destroyed after attachment. Hosts remain
 * responsible for observations and advancing simulation time/world generations.
 * Applies when a request begins planning; does not trigger replanning existing routes. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_set_congestion(BtsNavigationEngine* engine, const BtsCongestion* congestion);
/** ABI 1.78. Atomic complete observation frame; timestamps must equal seconds. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_collect(
    BtsCongestion*, uint64_t domain, uint64_t source, uint64_t revision, double seconds,
    const BtsCongestionObservation*, uint64_t count);
/** ABI 1.78. Collect last accepted Engine agent anchors and attach the world-scoped source. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_collect_congestion(
    BtsNavigationEngine*, BtsCongestion*, uint64_t domain, uint64_t source, uint64_t revision,
    double seconds, float padding, float pressure);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_congestion_destroy(BtsCongestion* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_advance(BtsCongestion* value, uint64_t domain, uint64_t source, uint64_t revision, double seconds);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_observe(BtsCongestion* value, uint64_t id, const BtsAabb* bounds, float pressure);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_capture(const BtsCongestion* value, const BtsNavigationQueryPolicy* base, BtsNavigationQueryPolicy** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_congestion_observations(const BtsCongestion* value, BtsCongestionObservation* output, uint64_t capacity, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_create(const BtsReservationSettings* settings, BtsReservations** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_reservations_destroy(BtsReservations* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_advance(BtsReservations* value, uint64_t revision, double seconds, uint32_t* status);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_release(BtsReservations* value, uint64_t revision, uint64_t agent, uint32_t* status);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_check(BtsReservations* value, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* points, uint64_t count, BtsReservationConflict* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_reserve_all(BtsReservations*, uint64_t revision, const BtsReservationRequest*, uint64_t count, BtsReservationConflict*);
/** ABI 1.78. Sample a published schedule, or check the entire proposed linear step against its
 * tube. check_step uses reserved radius minus actual radius as tracking tolerance. A conflict with
 * other_agent zero is a witnessed tracking violation, not an earliest inter-agent collision. */
/** ABI 1.79. Retains a reservation table as an execution gate for one engine agent.
 * The table clock must be advanced before the frame. radius/offset describe a conservative
 * world-space body sphere. Single-span locomotion only; no retiming or physical stopping.
 * A rejected command is invalid and the reservation stays published. NULL table detaches;
 * revision/identity/radius/offset are ignored in that case. Refusal preserves the old binding. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_set_reservation_execution(BtsNavigationEngine*, const BtsNavigationEngineHandle*, const BtsReservations*, uint64_t revision, uint64_t identity, float radius, const BtsVec3* center_offset);
/** Last gate result; fails before a check, for an unknown agent or absent binding.
 * Attachment and new requests clear the previous result. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_reservation_execution_status(const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsReservationConflict*);
/** ABI 1.80: fixed-step preview of the installed controller through braking to rest.
 * No agent or table mutation. Actions and observation-only routes are explicitly refused.
 * A successful result includes goal dwell. Publish before attaching the execution gate.
 * Use the same fixed step during execution; invalidate after world or state changes.
 * Insufficient output capacity returns BUDGET_EXCEEDED with the required point count. */
typedef struct BtsMotionScheduleSettings {
    uint32_t struct_size, struct_version;
    double start_seconds;
    float time_step;
    uint32_t reserved;
    uint64_t maximum_steps;
    double goal_hold_seconds;
    BtsVec3 center_offset;
    uint32_t reserved2;
    uint32_t braking, reserved3;
} BtsMotionScheduleSettings;
#define BTS_MOTION_SCHEDULE_SETTINGS_INIT \
    {sizeof(BtsMotionScheduleSettings), BTS_NATIVE_STRUCT_VERSION_1, 0.0, \
     BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_TIME_STEP, 0, \
     BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_MAXIMUM_STEPS, \
     BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_GOAL_HOLD_SECONDS, {0, 0, 0}, 0, BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_BRAKING, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_reservation_trajectory(const BtsNavigationEngine*,
                                             const BtsNavigationEngineHandle*,
                                             const BtsMovementState*,
                                             const BtsMotionScheduleSettings*,
                                             BtsTimedPoint*, uint64_t capacity,
                                             uint64_t* point_count, BtsMovementState* terminal,
                                             uint64_t* steps, uint32_t* path_status);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_sample(const BtsReservations*, uint64_t revision, uint64_t agent, double seconds, BtsReservationSample*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_check_step(const BtsReservations*, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* from, const BtsTimedPoint* to, BtsReservationConflict*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_reserve(BtsReservations* value, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* points, uint64_t count, BtsReservationConflict* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_info(const BtsReservations* value, BtsReservationInfo* output);

/** Atomically reserves a delayed route including its starting wait. Output capacity must be
 * count+1. A failed search preserves the old reservation and returns zero scheduled points. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_reservations_schedule(BtsReservations* value, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* points, uint64_t count, BtsTimedPoint* scheduled, uint64_t capacity, uint64_t* scheduled_count, double* delay_seconds, uint64_t* attempts, BtsReservationConflict* output);

/** ABI 1.81: atomically re-preview a group from observed physical states.
 * Every agent must already target this table. Failure preserves all published schedules.
 * Callers serialize world/table changes and movement. Output buffers must accommodate
 * agent_count schedules and settings.maximum_points points before this mutating call.
 * Only overall path_status SUCCESS publishes schedules; failure may return diagnostic previews.
 * failed_agent is UINT64_MAX for a group-level failure or success. */
enum {
    BTS_RESERVATION_ALGORITHM_PRIORITY = 0,
    BTS_RESERVATION_ALGORITHM_CBS = 1
};
/** Physical CBS search limits; memory_budget is borrowed for the synchronous call. */
typedef struct BtsCancellationToken BtsCancellationToken;
typedef struct BtsExecutionControl {
    uint32_t struct_size;
    uint32_t struct_version;
    const BtsRetainedBudget* memory_budget;
    const BtsCancellationToken* cancellation;
    double maximum_seconds; /* 0=no deadline; starts at call entry. */
} BtsExecutionControl;
#define BTS_EXECUTION_CONTROL_INIT {sizeof(BtsExecutionControl), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, 0.0}

typedef struct BtsReservationCbsSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_nodes, maximum_expansions, maximum_bytes;
    const BtsRetainedBudget* memory_budget;
    /** ABI 1.117: optional control shared by preparation, search and publication. */
    const BtsExecutionControl* execution;
} BtsReservationCbsSettings;
#define BTS_RESERVATION_CBS_SETTINGS_INIT                                                          \
    {sizeof(BtsReservationCbsSettings),                                                            \
     BTS_NATIVE_STRUCT_VERSION_1,                                                                  \
     BTS_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_NODES,                                             \
     BTS_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_EXPANSIONS,                                        \
     BTS_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_BYTES,                                             \
     NULL, NULL}
typedef struct BtsReservationRecoverySettings {
    uint32_t struct_size, struct_version;
    float time_step, tracking_margin;
    uint64_t maximum_steps;
    double goal_hold_seconds;
    uint64_t maximum_agents, maximum_points;
    uint32_t braking, reserved3;
    /** ABI 1.83: bounded departure delays for a group already at rest. */
    uint32_t delay_departure, reserved4;
    /** ABI 1.85: bounded lexicographic priority search, one preserves input order. */
    uint64_t maximum_priority_orders;
    /** ABI 1.115: optional physical CBS; old 48/56/64/72-byte prefixes retain priorities. */
    uint32_t algorithm, reserved5;
    const BtsReservationCbsSettings* cbs_settings;
} BtsReservationRecoverySettings;
#define BTS_RESERVATION_RECOVERY_SETTINGS_INIT \
    {sizeof(BtsReservationRecoverySettings), BTS_NATIVE_STRUCT_VERSION_1, \
     BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_TIME_STEP, BTS_CONFIG_RUNTIME_RESERVATION_RECOVERY_TRACKING_MARGIN, \
     BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_MAXIMUM_STEPS, BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_GOAL_HOLD_SECONDS, \
     BTS_CONFIG_RUNTIME_RESERVATION_RECOVERY_MAXIMUM_AGENTS, BTS_CONFIG_RUNTIME_RESERVATION_RECOVERY_MAXIMUM_POINTS, BTS_CONFIG_RUNTIME_MOTION_SCHEDULE_BRAKING, 0, BTS_CONFIG_RUNTIME_RESERVATION_RECOVERY_DELAY_DEPARTURE, 0, BTS_CONFIG_RUNTIME_RESERVATION_RECOVERY_MAXIMUM_PRIORITY_ORDERS,                              \
     BTS_CONFIG_RUNTIME_RESERVATION_RECOVERY_ALGORITHM,                                            \
     0,                                                                                            \
     NULL}
typedef struct BtsReservationRecoveryObservation {
    BtsNavigationEngineHandle agent;
    BtsMovementState observed;
} BtsReservationRecoveryObservation;
typedef struct BtsReservationRecoverySchedule {
    uint64_t point_offset, point_count, steps;
    BtsMovementState terminal;
} BtsReservationRecoverySchedule;
typedef struct BtsReservationRecoveryInfo {
    uint32_t struct_size, struct_version;
    uint32_t path_status, reservation_status;
    uint64_t failed_agent, other_agent;
    double conflict_seconds;
    uint64_t schedule_count, point_count;
} BtsReservationRecoveryInfo;
#define BTS_RESERVATION_RECOVERY_INFO_INIT \
    {sizeof(BtsReservationRecoveryInfo), BTS_NATIVE_STRUCT_VERSION_1, BTS_PATH_INVALID_REQUEST, \
     BTS_RESERVATION_INVALID_REQUEST, UINT64_MAX, 0, 0.0, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_recover_reservations(BtsNavigationEngine*, BtsReservations*,
    const BtsReservationRecoveryObservation*, uint64_t agent_count,
    const BtsReservationRecoverySettings*, BtsReservationRecoverySchedule*, uint64_t schedule_capacity,
    BtsTimedPoint*, uint64_t point_capacity, BtsReservationRecoveryInfo*);
/** ABI 1.84: requery retained destinations before atomic group admission. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_replan_reservations(BtsNavigationEngine*, BtsReservations*,
    const BtsReservationRecoveryObservation*, uint64_t agent_count,
    const BtsReservationRecoverySettings*, BtsReservationRecoverySchedule*, uint64_t schedule_capacity,
    BtsTimedPoint*, uint64_t point_capacity, BtsReservationRecoveryInfo*);

/** ABI 1.87: atomically replace group goals, paths and schedules. One destination per
 * observation, in input order. All agents must be bound to the table; idle agents are accepted.
 * Output capacity is admitted before mutation. Failure retains queues and request identities. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_reservations(BtsNavigationEngine*, BtsReservations*,
    const BtsReservationRecoveryObservation*, uint64_t agent_count, const BtsVec3* destinations,
    const BtsReservationRecoverySettings*, BtsReservationRecoverySchedule*, uint64_t schedule_capacity,
    BtsTimedPoint*, uint64_t point_capacity, BtsReservationRecoveryInfo*);

/** ABI 1.88: match formation targets using per-agent fine routes and physical duration,
 * then atomically admit goals and schedules. Both placement and admission must succeed.
 * Assignment agent IDs are one-based observation indices. Capacity is checked before mutation. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_formation(BtsNavigationEngine*, BtsReservations*,
    const BtsReservationRecoveryObservation*, uint64_t agent_count,
    const BtsPluginTransform*, const BtsFormationSettings*, const BtsFormationSlot*, uint64_t slot_count,
    const BtsReservationRecoverySettings*, BtsFormationInfo*, BtsFormationAssignment*, uint64_t assignment_capacity,
    BtsReservationRecoverySchedule*, uint64_t schedule_capacity, BtsTimedPoint*, uint64_t point_capacity,
    BtsReservationRecoveryInfo*);

/** ABI 1.82: request bounded braking, retaining the route until explicitly resumed.
 * Reserved execution requires admission of a matching braking schedule first. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_braking(BtsMovementController*, uint32_t braking);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_get_braking(const BtsMovementController*, uint32_t* braking);

typedef enum BtsTrafficDecision {
    BTS_TRAFFIC_DEFERRED = 0, BTS_TRAFFIC_RETAINED = 1, BTS_TRAFFIC_REPLACED = 2,
    BTS_TRAFFIC_UNSUPPORTED = 3, BTS_TRAFFIC_FAILED = 4
} BtsTrafficDecision;
typedef struct BtsTrafficSettings {
    uint32_t struct_size, struct_version;
    uint32_t enabled, reserved;
    double interval_seconds, cooldown_seconds, minimum_gain_seconds, minimum_gain_ratio;
    float forecast_time_step;
    uint32_t reserved2;
    uint64_t maximum_forecast_steps;
} BtsTrafficSettings;
#define BTS_TRAFFIC_SETTINGS_INIT {sizeof(BtsTrafficSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_RUNTIME_TRAFFIC_ENABLED, 0, BTS_CONFIG_RUNTIME_TRAFFIC_INTERVAL_SECONDS, BTS_CONFIG_RUNTIME_TRAFFIC_COOLDOWN_SECONDS, BTS_CONFIG_RUNTIME_TRAFFIC_MINIMUM_GAIN_SECONDS, BTS_CONFIG_RUNTIME_TRAFFIC_MINIMUM_GAIN_RATIO, BTS_CONFIG_RUNTIME_TRAFFIC_FORECAST_TIME_STEP, 0, BTS_CONFIG_RUNTIME_TRAFFIC_MAXIMUM_FORECAST_STEPS}
typedef struct BtsTrafficInfo {
    uint32_t struct_size, struct_version;
    uint32_t decision, status;
    double current_seconds, candidate_seconds;
    uint64_t forecast_steps;
} BtsTrafficInfo;
#define BTS_TRAFFIC_INFO_INIT {sizeof(BtsTrafficInfo), BTS_NATIVE_STRUCT_VERSION_1, BTS_TRAFFIC_DEFERRED, BTS_PATH_SUCCESS, 0, 0, 0}
/** Configure automatic bounded synchronous arbitration during Engine update. ABI 1.89. */
/** ABI 1.110: stop/resume an unreserved route, braking must be 0 or 1.
 * Full-body action predictors may certify a physical interruption after braking is requested.
 * Other engaged actions finish before braking on their following segment.
 * Reserved agents require atomic recovery with braking enabled. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_set_braking(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent, uint32_t braking);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_set_traffic(
    BtsNavigationEngine*, const BtsNavigationEngineHandle*, const BtsTrafficSettings*);
/** Last arbitration result. Ordinary movement state remains independent of candidate failure. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_get_traffic(
    const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsTrafficInfo*);

/** Borrowed bounded output storage. Every field must remain alive for the call. */
typedef struct BtsReservationRecoveryBuffer {
    uint32_t struct_size, struct_version;
    BtsReservationRecoverySchedule* schedules;
    uint64_t schedule_capacity;
    BtsTimedPoint* points;
    uint64_t point_capacity;
    BtsReservationRecoveryInfo* info;
} BtsReservationRecoveryBuffer;
#define BTS_RESERVATION_RECOVERY_BUFFER_INIT \
    {sizeof(BtsReservationRecoveryBuffer), BTS_NATIVE_STRUCT_VERSION_1, NULL, 0, NULL, 0, NULL}
/** ABI 1.91: collective traffic reconsideration. Both buffers must admit the complete bounded
 * output before any mutation. Only REPLACED means candidate schedules/routes were published.
 * Current and candidate are independently rescheduled physical previews, including waits.
 * Fixed steps must agree; interval/cooldown use the table clock. No automatic table advance. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_reconsider_reservations(
    BtsNavigationEngine*, BtsReservations*, const BtsReservationRecoveryObservation*, uint64_t agent_count,
    const BtsTrafficSettings*, const BtsReservationRecoverySettings*,
    BtsReservationRecoveryBuffer* current, BtsReservationRecoveryBuffer* candidate, BtsTrafficInfo*);

/** ABI 1.93: stateless physical execution and forecast, sharing the same controller and model.
 * Never moves a live body. The host certifies shape contacts and applies accepted proposals.
 * Parking is an explicit promise to hold a settled pose, including scheduled waits. */
typedef enum BtsDrivenStatus {
    BTS_DRIVEN_ADVANCED, BTS_DRIVEN_PARKED, BTS_DRIVEN_INVALID_REQUEST,
    BTS_DRIVEN_UNSUPPORTED_PLAN, BTS_DRIVEN_COMMAND_REJECTED, BTS_DRIVEN_SUPPORT_REJECTED
} BtsDrivenStatus;
typedef struct BtsDrivenState BtsDrivenState;
/** Pure borrowed full-body action callback. May run on formation workers; no live side effects.
 * Return SUCCESS with BTS_DRIVEN_ACTION_RUNNING/SUCCEEDED/INTERRUPTED, or refuse.
 * INTERRUPTED requires captured braking intent and a full resting body; old 0/1 remain valid. */
typedef BtsNavigationStatus(BTS_NATIVE_CALL* BtsDrivenActionPredictionCallback)(
    void*, const BtsNavigationAction*, const BtsDrivenState*, float, BtsDrivenState*, uint32_t*);
typedef struct BtsDrivenSettings {
    uint32_t struct_size, struct_version;
    BtsMotionDriverSettings driver;
    BtsMotionEnvironment environment;
    uint32_t parking_enabled;
    float parking_speed, parking_angular_speed;
    /** ABI 1.115 optional tail; the 104-byte prefix remains accepted. */
    BtsDrivenActionPredictionCallback action_prediction;
    void* action_context;
} BtsDrivenSettings;
typedef struct BtsDrivenState {
    uint32_t struct_size, struct_version;
    BtsMotionStep motion;
    BtsMotionControl control;
    BtsVec3 observed_acceleration;
    uint32_t support;
} BtsDrivenState;
typedef struct BtsDrivenInput {
    uint32_t struct_size, struct_version;
    BtsMovementController* controller;
    const BtsMotionModel* model;
    const BtsDrivenSettings* settings;
    const BtsDrivenState* observed;
} BtsDrivenInput;
typedef struct BtsDrivenMovement {
    uint32_t struct_size, struct_version;
    uint32_t status, reserved;
    BtsDrivenState next;
    BtsMovementCommand movement;
    uint64_t model_steps;
} BtsDrivenMovement;
typedef struct BtsDrivenScheduleInfo {
    uint32_t struct_size, struct_version;
    uint32_t path_status, reserved;
    uint64_t steps, model_steps, point_count;
    BtsDrivenState terminal;
} BtsDrivenScheduleInfo;
typedef struct BtsDrivenReservationBody {
    uint64_t revision, identity;
    float radius;
    BtsVec3 center_offset;
} BtsDrivenReservationBody;
typedef struct BtsReservedDrivenMovement {
    uint32_t struct_size, struct_version;
    BtsDrivenMovement driven;
    BtsReservationConflict reservation;
    uint32_t waiting, reserved;
} BtsReservedDrivenMovement;
typedef struct BtsDrivenReservationAgent {
    BtsDrivenInput input;
    BtsDrivenReservationBody body;
} BtsDrivenReservationAgent;
/** On API failure, output and controller remain unchanged. Domain refusal returns SUCCESS with
 * an explicit driven status and invalid movement. Caller initializes outer output headers. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_driven_step(const BtsDrivenInput*, float, BtsDrivenMovement*);
/** Pure preview. Insufficient capacity returns BUDGET_EXCEEDED, with required point_count in info.
 * Failed preview never copies partial points. Uses the same fixed step as execution. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_driven_schedule(const BtsDrivenInput*, const BtsMotionScheduleSettings*, BtsTimedPoint*, uint64_t capacity, BtsDrivenScheduleInfo*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_driven_reserved_step(const BtsDrivenInput*, const BtsReservations*, const BtsDrivenReservationBody*, float, BtsReservedDrivenMovement*);
/** Shared atomic group recovery. Null controller means a stationary hold. Models and full state
 * are required for each input. All output storage is checked before publishing; controller braking
 * mode changes only after successful admission. Other owners remain reserved. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_driven_recover(BtsReservations*, const BtsDrivenReservationAgent*, uint64_t count, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);
/** ABI 1.100: borrowed complete forecast. schedule->point_offset must be zero and its
 * point_count must equal point_count below. The terminal state must be at rest. */
typedef struct BtsPreparedReservation {
    BtsDrivenReservationBody body;
    const BtsMovementState* observed;
    const BtsReservationRecoverySchedule* schedule;
    const BtsTimedPoint* points;
    uint64_t point_count;
    uint32_t can_wait, reserved;
} BtsPreparedReservation;
/** Atomic admission of pure forecasts. No body or executor is advanced. All buffers are
 * validated before publication; rejection preserves the table. Shares recovery policy. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_reservations_publish_prepared(BtsReservations*,
                                  const BtsPreparedReservation*,
                                  uint64_t count,
                                  const BtsReservationRecoverySettings*,
                                  BtsReservationRecoveryBuffer*);
/** Read-only physical CBS preview. The configured CBS limits apply; no table publication. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_reservations_preview_cbs(const BtsReservations*, const BtsPreparedReservation*, uint64_t count,
    const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);
/** ABI 1.109: pure host-prepared comparison, no publication. Both forecasts have identical
 * owner/body/observation/destination. One stamp per original edge, including final hold.
 * Terrain and action physics remain the caller's responsibility. */
typedef struct BtsPreparedTrafficAgent {
    const BtsPreparedReservation* current;
    const BtsPreparedReservation* candidate;
    const BtsTrajectoryConstraintStamp* current_stamps;
    uint64_t current_stamp_count;
    const BtsTrajectoryConstraintStamp* candidate_stamps;
    uint64_t candidate_stamp_count;
    float maximum_speed;
    uint32_t reserved;
    BtsVec3 current_destination;
    BtsVec3 candidate_destination;
} BtsPreparedTrafficAgent;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_reservations_compare_prepared(
    const BtsReservations*, const BtsPreparedTrafficAgent*, uint64_t,
    const BtsNavigationQueryPolicy*, const BtsTrafficSettings*, const BtsReservationRecoverySettings*,
    BtsReservationRecoveryBuffer*, BtsReservationRecoveryBuffer*, BtsTrafficInfo*);
/** ABI 1.94: optional pure model forecast; null dynamics keeps the kinematic observation. */
typedef struct BtsReservationModelObservation {
    BtsReservationRecoveryObservation base;
    const BtsDrivenInput* dynamics;
} BtsReservationModelObservation;

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_recover_reservations(BtsNavigationEngine* engine,
                                           BtsReservations* table,
                                           const BtsReservationModelObservation* observations,
                                           uint64_t count,
                                           const BtsReservationRecoverySettings* settings,
                                           BtsReservationRecoverySchedule* schedules,
                                           uint64_t scheduleCapacity,
                                           BtsTimedPoint* points,
                                           uint64_t pointCapacity,
                                           BtsReservationRecoveryInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_replan_reservations(BtsNavigationEngine* engine,
                                          BtsReservations* table,
                                          const BtsReservationModelObservation* observations,
                                          uint64_t count,
                                          const BtsReservationRecoverySettings* settings,
                                          BtsReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          BtsTimedPoint* points,
                                          uint64_t pointCapacity,
                                          BtsReservationRecoveryInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_navigate_reservations(BtsNavigationEngine* engine,
                                            BtsReservations* table,
                                            const BtsReservationModelObservation* observations,
                                            uint64_t count,
                                            const BtsVec3* destinations,
                                            const BtsReservationRecoverySettings* settings,
                                            BtsReservationRecoverySchedule* schedules,
                                            uint64_t scheduleCapacity,
                                            BtsTimedPoint* points,
                                            uint64_t pointCapacity,
                                            BtsReservationRecoveryInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_navigate_formation(BtsNavigationEngine* engine,
                                         BtsReservations* table,
                                         const BtsReservationModelObservation* observations,
                                         uint64_t count,
                                         const BtsPluginTransform* frame,
                                         const BtsFormationSettings* formation,
                                         const BtsFormationSlot* slots,
                                         uint64_t slotCount,
                                         const BtsReservationRecoverySettings* recovery,
                                         BtsFormationInfo* placement,
                                         BtsFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         BtsReservationRecoverySchedule* schedules,
                                         uint64_t scheduleCapacity,
                                         BtsTimedPoint* points,
                                         uint64_t pointCapacity,
                                         BtsReservationRecoveryInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_model_reconsider_reservations(BtsNavigationEngine* engine,
                                              BtsReservations* table,
                                              const BtsReservationModelObservation* observations,
                                              uint64_t count,
                                              const BtsTrafficSettings* traffic,
                                              const BtsReservationRecoverySettings* recovery,
                                              BtsReservationRecoveryBuffer* current,
                                              BtsReservationRecoveryBuffer* candidate,
                                              BtsTrafficInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_driven_step(BtsNavigationEngine* engine,
 const BtsNavigationEngineHandle* agent, const BtsDrivenInput* input, float dt,
 BtsNavigationEngineFrame* frame, BtsDrivenMovement* movement);
/** ABI 1.96: pure thread-safe continuous action evaluator. No live body or action callbacks.
 * Paired retain/release hooks are required for non-null user_data; hooks must not throw.
 * Sampling returns a complete valid movement state. */
typedef struct BtsActionTrajectoryCallbacks {
    uint32_t struct_size;
    uint32_t struct_version;
    float duration;
    uint32_t reserved;
    void* user_data;
    BtsNavigationStatus(BTS_NATIVE_CALL* sample)(void* user_data, float seconds, BtsMovementState* output);
    void(BTS_NATIVE_CALL* retain)(void* user_data);
    void(BTS_NATIVE_CALL* release)(void* user_data);
} BtsActionTrajectoryCallbacks;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_custom(
    const BtsActionTrajectoryCallbacks* callbacks, BtsActionTrajectory** output);

/** ABI 1.95: immutable ballistic/guided curve; no live callback or collision certificate.
 * Duration and handle publish only on success. The input guide storage is copied, bounded first. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_create(
    const BtsMotionPlanActionInfo* action, const BtsVec3* guide, uint64_t maximum_guide_points,
    BtsActionTrajectory** output, float* duration);
/** ABI 1.99: isolated external-only agent playback; no live callbacks or replanning. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_capture_playback(const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsNavigationPlayback**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_playback_destroy(BtsNavigationPlayback*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_update(BtsNavigationPlayback*, const BtsMovementState*, float, BtsNavigationEngineFrame*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_status(const BtsNavigationPlayback*, BtsNavigationEngineFrame*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_capture_action(const BtsNavigationPlayback*, BtsNavigationAction**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_complete_action(BtsNavigationPlayback*, uint64_t, uint64_t, BtsNavigationActionOutcome);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_motion_plan(const BtsNavigationPlayback*, BtsMotionPlan**);

/** ABI 1.104: synchronous pure prediction. action is borrowed for this callback only:
 * do not destroy/retain the handle. Return success with proposed and complete=0/1, or refuse.
 * Contact/collision policy belongs to the predictor. Never mutate a live body here. */
typedef BtsNavigationStatus(BTS_NATIVE_CALL* BtsActionPredictionCallback)(
    void* user_data, const BtsNavigationAction* action, const BtsMovementState* observed,
    float delta_time, BtsMovementState* proposed, uint32_t* complete);
/** Borrowed complete route options for one unchanged physical agent. */
typedef struct BtsReservationCatalogDestination {
    BtsVec3 position;
    float tolerance;
} BtsReservationCatalogDestination;
typedef struct BtsPreparedReservationCatalog {
    const BtsPreparedReservation* routes;
    uint64_t route_count;
    const BtsReservationCatalogDestination* destination;
} BtsPreparedReservationCatalog;
typedef enum BtsReservationRouteAlgorithm {
    BTS_RESERVATION_ROUTE_SPATIAL_EXCLUSION = 0
} BtsReservationRouteAlgorithm;
typedef struct BtsReservationRouteCatalogSettings {
    uint32_t struct_size, struct_version;
    uint32_t algorithm;
    float exclusion_radius;
    uint64_t maximum_routes, maximum_bytes;
} BtsReservationRouteCatalogSettings;
#define BTS_RESERVATION_ROUTE_CATALOG_SETTINGS_INIT \
    {sizeof(BtsReservationRouteCatalogSettings), BTS_NATIVE_STRUCT_VERSION_1, \
     BTS_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_ALGORITHM, \
     BTS_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_EXCLUSION_RADIUS, \
     BTS_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_MAXIMUM_ROUTES, \
     BTS_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_MAXIMUM_BYTES}
/** Output buffers are admitted before any publication. selected_routes holds zero-based
 * per-agent input/generated route indices. Failed domain results return selected_count=0.
 * Metrics measure bounded native work; generation retained bytes exclude backend scratch
 * governed by the Engine ledger, conversion storage and reservation-table transaction storage. */
typedef struct BtsReservationCatalogBuffer {
    uint32_t struct_size, struct_version;
    BtsReservationRecoveryBuffer* recovery;
    uint64_t* selected_routes;
    uint64_t selected_capacity, selected_count;
    uint64_t high_level_admissions, expansions, conflict_witnesses, peak_admitted_bytes;
    double total_arrival_seconds;
    uint64_t fine_queries, prepared_routes, peak_retained_preparation_bytes;
} BtsReservationCatalogBuffer;
#define BTS_RESERVATION_CATALOG_BUFFER_INIT \
    {sizeof(BtsReservationCatalogBuffer), BTS_NATIVE_STRUCT_VERSION_1, NULL, NULL, \
     0, 0, 0, 0, 0, 0, 0.0, 0, 0, 0}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_reservations_preview_catalog(
    const BtsReservations*, const BtsPreparedReservationCatalog*, uint64_t,
    const BtsReservationRecoverySettings*, BtsReservationCatalogBuffer*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_reservations_publish_catalog(
    BtsReservations*, const BtsPreparedReservationCatalog*, uint64_t,
    const BtsReservationRecoverySettings*, BtsReservationCatalogBuffer*);
/** Model observations accept null dynamics for kinematic observations. Optional parallel
 * callback/context arrays supply pure action predictions. No Java-side routing algorithm. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_replan_catalog(
    BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t,
    const BtsReservationRouteCatalogSettings*, const BtsReservationRecoverySettings*,
    BtsReservationCatalogBuffer*, const BtsActionPredictionCallback*, void* const*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_navigate_catalog(
    BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t,
    const BtsVec3*, const BtsReservationRouteCatalogSettings*, const BtsReservationRecoverySettings*,
    BtsReservationCatalogBuffer*, const BtsActionPredictionCallback*, void* const*);

/** Complete isolated playback forecast; source cursor unchanged. Callback/data are borrowed
 * synchronously. Null callback refuses encountered actions. Capacity >= maximum_steps + 2 is
 * required before calling the host. No partial points are returned on refusal. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_playback_schedule(const BtsNavigationPlayback*, const BtsMovementState*, const BtsMotionScheduleSettings*, BtsActionPredictionCallback, void*, BtsTimedPoint*, uint64_t, uint64_t*, BtsMovementState*, uint64_t*, uint32_t*);

/** ABI 1.105: atomic recovery of a mixed group of continuous models and externally
 * predicted action routes. One optional predictor/context per observation. Arrays and callbacks
 * are synchronous borrows. Full-body predictors belong to each driven observation; do not also
 * supply a MovementState predictor for that agent. Failure preserves all
 * live cursors and reservations. The caller serializes terrain, table and observations. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_recover_playback(BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t, const BtsActionPredictionCallback*, void* const*, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);

/** ABI 1.106: atomically replan unengaged routes, including predicted external actions.
 * Optional destinations replace each goal; null retains goals. Actions already running are
 * refused. Driven observations may carry full-body action predictors. Same synchronous
 * borrowed callback contract as recover_playback; no Engine reentry or world/table mutation. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_replan_playback(BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t, const BtsActionPredictionCallback*, void* const*, const BtsVec3*, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);

/** ABI 1.107: assign reachable formation targets and atomically reserve composite routes.
 * Pure borrowed predictors may be called concurrently by formation workers. No Engine
 * reentry, live movement or world/table mutation. Engaged actions cannot be replaced. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_formation_playback(BtsNavigationEngine* engine, BtsReservations* table,
    const BtsReservationModelObservation* observations, uint64_t count,
    const BtsActionPredictionCallback* predictors, void* const* contexts,
    const BtsPluginTransform* frame, const BtsFormationSettings* formation,
    const BtsFormationSlot* slots, uint64_t slotCount,
    const BtsReservationRecoverySettings* recovery, BtsFormationInfo* placement,
    BtsFormationAssignment* assignments, uint64_t assignmentCapacity,
    BtsReservationRecoveryBuffer* output);

/** ABI 1.108: compare and atomically replace reserved routes with pure action prediction.
 * Same borrowed callback rules as recover_playback. Both candidates preserve their per-edge
 * provider provenance. Engaged actions cannot be replaced; unsupported mixed models refuse. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_traffic_playback(BtsNavigationEngine* engine, BtsReservations* table,
    const BtsReservationModelObservation* observations, uint64_t count,
    const BtsActionPredictionCallback* predictors, void* const* contexts,
    const BtsTrafficSettings* traffic, const BtsReservationRecoverySettings* recovery,
    BtsReservationRecoveryBuffer* current, BtsReservationRecoveryBuffer* candidate, BtsTrafficInfo* info);

/** ABI 1.98: reserved action tick. On reservation refusal only conflict is written;
 * state and next_elapsed remain untouched. Does not mutate playback or action lifecycle. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_reserved_step(
    const BtsActionTrajectory*, float elapsed, const BtsReservations*, uint64_t revision,
    uint64_t identity, float radius, const BtsVec3* offset, const BtsMovementState* observed,
    float dt, BtsMovementState* state, float* next_elapsed, BtsReservationConflict* conflict);

/** ABI 1.97: pure action playback and bounded fixed-tick preview.
 * Schedule capacity must be at least maximum_steps + 2 before any host sample is called.
 * Zero goal dwell composes a moving endpoint; positive dwell requires a resting endpoint.
 * Neither operation executes action handlers or certifies swept collision. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_advance(const BtsActionTrajectory*,
                              float elapsed_seconds,
                              float delta_time,
                              BtsMovementState* output,
                              float* next_elapsed_seconds);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_schedule(const BtsActionTrajectory*,
                               float elapsed_seconds,
                               const BtsMotionScheduleSettings*,
                               BtsTimedPoint*,
                               uint64_t capacity,
                               uint64_t* count,
                               BtsMovementState* terminal,
                               uint64_t* steps,
                               uint32_t* path_status);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_action_trajectory_destroy(BtsActionTrajectory* trajectory);
/** Endpoint velocity is pre-contact. Rejects non-finite/out-of-range time without writing output.
 */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_sample(
    const BtsActionTrajectory* trajectory, float seconds, BtsMovementState* output);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_driven_schedule(const BtsNavigationEngine* engine,
 const BtsNavigationEngineHandle* agent, const BtsDrivenInput* input,
 const BtsMotionScheduleSettings* settings, BtsTimedPoint* points, uint64_t capacity,
 BtsDrivenScheduleInfo* output);

typedef struct BtsMovingFormation BtsMovingFormation;
enum {
    BTS_MOVING_FORMATION_MODE_RIGID = 0,
    BTS_MOVING_FORMATION_MODE_ADAPTIVE = 1
};
enum {
    BTS_MOVING_FORMATION_FAILURE_NONE = 0,
    BTS_MOVING_FORMATION_FAILURE_INVALID_INPUT = 1,
    BTS_MOVING_FORMATION_FAILURE_UNSUPPORTED_CAPABILITY = 2,
    BTS_MOVING_FORMATION_FAILURE_TERRAIN = 3,
    BTS_MOVING_FORMATION_FAILURE_SEPARATION = 4,
    BTS_MOVING_FORMATION_FAILURE_DYNAMICS = 5,
    BTS_MOVING_FORMATION_FAILURE_RESERVATION = 6,
    BTS_MOVING_FORMATION_FAILURE_INTERRUPTED = 7
};
enum { BTS_MOVING_FORMATION_EXECUTION_REST_AT_KNOTS = 0, BTS_MOVING_FORMATION_EXECUTION_CONTINUOUS = 1 };

typedef struct BtsMovingFormationStepInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t status;
    uint32_t failure;
    uint64_t next_point;
    double seconds;
    uint32_t completed;
    uint32_t reserved;
    uint64_t output_count;
} BtsMovingFormationStepInfo;
#define BTS_MOVING_FORMATION_STEP_INFO_INIT {sizeof(BtsMovingFormationStepInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0.0, 0, 0, 0}

enum { BTS_AVOIDANCE_MOTION_ORCA = 0, BTS_AVOIDANCE_MOTION_RECIPROCAL_BRAKING = 1 };
enum { BTS_AVOIDANCE_STEP_SUCCESS = 0, BTS_AVOIDANCE_STEP_INVALID_INPUT = 1, BTS_AVOIDANCE_STEP_UNSUPPORTED_CAPABILITY = 2, BTS_AVOIDANCE_STEP_BUDGET_EXHAUSTED = 3, BTS_AVOIDANCE_STEP_TERRAIN_REJECTED = 4, BTS_AVOIDANCE_STEP_COLLISION_REJECTED = 5 };
/* Size48. callback constraint retained through BtsRetainedConstraint, not borrowed callbacks. */
typedef struct BtsAvoidanceMotionSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t algorithm;
    uint32_t reserved;
    uint64_t maximum_iterations;
    const BtsRetainedConstraint* terrain;
    float clearance_radius;
    BtsVec3 center_offset;
} BtsAvoidanceMotionSettings;
#define BTS_AVOIDANCE_MOTION_SETTINGS_INIT {sizeof(BtsAvoidanceMotionSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_AVOIDANCE_MOTION_ALGORITHM, 0u, BTS_CONFIG_AVOIDANCE_MOTION_MAXIMUM_ITERATIONS, NULL, 0.0f, {0.0f,0.0f,0.0f}}
/* Size32. iterations sums projection sweeps, diagnostic only. */
typedef struct BtsAvoidanceStepInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t status;
    uint32_t reserved;
    uint64_t agent;
    uint64_t iterations;
} BtsAvoidanceStepInfo;
#define BTS_AVOIDANCE_STEP_INFO_INIT {sizeof(BtsAvoidanceStepInfo), BTS_NATIVE_STRUCT_VERSION_1, BTS_AVOIDANCE_STEP_SUCCESS, 0u, 0u, 0u}

typedef struct BtsMovingFormationSettings {
    uint32_t struct_size, struct_version, mode, reserved;
    const BtsFormationSettings* formation;
    const BtsMotionScheduleSettings* schedule;
    float maximum_probe_distance, probe_resolution, look_ahead_distance;
    uint32_t reserved2;
    uint64_t maximum_frames, maximum_checks;
    /** ABI 1.116: continuous execution; the legacy 64-byte prefix keeps rest-at-knots. */
    uint32_t execution_mode, reserved3;
    const BtsNavigationTrajectorySettings* fitting;
    const BtsSmoothingSettings* smoothing;
    uint64_t maximum_retiming_passes;
    float retiming_scale;
    uint32_t reserved4;
    /** ABI 1.116: agent_count body-center offsets; NULL selects zero offsets. */
    const BtsVec3* reservation_offsets;
    const BtsExecutionControl* execution;
} BtsMovingFormationSettings;
#define BTS_MOVING_FORMATION_SETTINGS_INIT \
    {sizeof(BtsMovingFormationSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_MOTION_MOVING_FORMATION_MODE, 0, NULL, NULL, BTS_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_PROBE_DISTANCE, BTS_CONFIG_MOTION_MOVING_FORMATION_PROBE_RESOLUTION, BTS_CONFIG_MOTION_MOVING_FORMATION_LOOK_AHEAD_DISTANCE, 0, BTS_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_FRAMES, BTS_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_CHECKS, BTS_CONFIG_MOTION_MOVING_FORMATION_EXECUTION_MODE, 0, NULL, NULL, BTS_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_RETIMING_PASSES, BTS_CONFIG_MOTION_MOVING_FORMATION_RETIMING_SCALE, 0, NULL, NULL}
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_copy_offsets(const BtsMovingFormation*, uint64_t first, uint64_t count, BtsVec3*);

typedef struct BtsMovingFormationAgent {
    uint64_t id;
    const BtsNavigationAgentProfile* profile;
    const BtsMovementState* observed;
    const BtsRetainedConstraint* terrain;
    float clearance_radius, reservation_radius;
} BtsMovingFormationAgent;
typedef struct BtsMovingFormationInfo {
    uint32_t struct_size, struct_version, status, failure;
    uint64_t checks, steps, legs, failed_agent, failed_frame, frame_count, track_count;
    BtsReservationConflict admission;
    /** ABI 1.118: optional terminal restoration, independent of primary success.
     * Legacy 104-byte outputs remain accepted; partial 105..119-byte tails are refused. */
    uint32_t restoration_attempted, restoration_status, restoration_failure, reserved;
} BtsMovingFormationInfo;
#define BTS_MOVING_FORMATION_INFO_INIT \
    {sizeof(BtsMovingFormationInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, BTS_RESERVATION_CONFLICT_INIT, 0, 0, 0, 0}
typedef struct BtsMovingFormationFrame {
    BtsPluginTransform frame;
    float measured_width, selected_width;
    uint32_t shape, narrowed, reserved;
    uint64_t columns;
    double seconds;
} BtsMovingFormationFrame;
typedef struct BtsMovingFormationTrack {
    uint64_t agent, point_count;
    float radius;
    uint32_t reserved;
} BtsMovingFormationTrack;
/** Synchronous preparation from individually retained terrain constraints. A nonnull table
 * additionally admits all tracks atomically; callers serialize terrain edits/table-clock changes.
 * Profiles start at rest and must permit lateral motion. No driven/action executor is inferred.
 * The returned result is immutable and must be destroyed even when its path status is a refusal.
 * The handle is allocated before admission, so output allocation cannot fail after publication. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_build(const BtsMovingFormationSettings*,
                                      const BtsMovingFormationAgent*,
                                      uint64_t,
                                      const BtsPluginTransform*,
                                      uint64_t,
                                      BtsReservations*,
                                      uint64_t,
                                      BtsMovingFormation**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_moving_formation_destroy(BtsMovingFormation*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_info(const BtsMovingFormation*, BtsMovingFormationInfo*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_copy_frames(
    const BtsMovingFormation*, uint64_t first, uint64_t count, BtsMovingFormationFrame*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_copy_tracks(
    const BtsMovingFormation*, uint64_t first, uint64_t count, BtsMovingFormationTrack*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_copy_points(
    const BtsMovingFormation*, uint64_t track, uint64_t first, uint64_t count, BtsTimedPoint*);


BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_cancellation_create(BtsCancellationToken** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_cancellation_cancel(BtsCancellationToken* value);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_cancellation_destroy(BtsCancellationToken* value);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_step(const BtsMovingFormation* value, uint64_t point, const BtsMovementState* const* observations, uint64_t count, BtsReservations* table, uint64_t revision, const BtsExecutionControl* execution, BtsMovingFormationStepInfo* info, BtsMovementState* const* next_states, BtsMovementCommand* const* next_commands);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_trajectory_sample_span(const BtsNavigationTrajectory* trajectory, uint64_t span, float parameter, BtsNavigationTrajectorySample* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_prepare_moving_formation(BtsNavigationEngine* engine, BtsReservations* table, const BtsReservationRecoveryObservation* observations, uint64_t count, const BtsPluginTransform* frames, uint64_t frameCount, const BtsMovingFormationSettings* settings, BtsMovingFormation** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_update_moving_formation(BtsNavigationEngine* engine, BtsMovingFormation* program, const BtsReservationRecoveryObservation* observations, uint64_t count, const BtsExecutionControl* execution, BtsMovingFormationStepInfo* info, BtsMovementState* const* next_states, BtsMovementCommand* const* next_commands);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_observe_motion(BtsAvoidanceSystem* value, uint64_t agent, const BtsNavigationAgentProfile* profile, const BtsMovementState* state, const BtsAvoidanceMotionSettings* settings);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_update_motion(BtsAvoidanceSystem* value, uint64_t agent, const BtsMovementState* state);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_clear_motion(BtsAvoidanceSystem* value, uint64_t agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_last_step(const BtsAvoidanceSystem* value, BtsAvoidanceStepInfo* output);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_motion_state(const BtsAvoidanceSystem* value, uint64_t agent, BtsMovementState* output);

/// Caller-owned, physically certified forecast and its captured constraint generations.
/// A successful forecast has one stamp per chord and a final stationary hold.
typedef struct BtsTrafficForecast {
    uint32_t struct_size, struct_version;
    uint32_t path_status, reserved;
    const BtsReservationRecoverySchedule* schedule;
    const BtsTimedPoint* points;
    uint64_t point_count;
    const BtsTrajectoryConstraintStamp* stamps;
    uint64_t stamp_count;
    float maximum_speed;
    BtsVec3 destination;
} BtsTrafficForecast;
#define BTS_TRAFFIC_FORECAST_INIT {sizeof(BtsTrafficForecast), BTS_NATIVE_STRUCT_VERSION_1, BTS_PATH_SUCCESS, 0u, NULL, NULL, 0u, NULL, 0u, 0.0f, {0.0f,0.0f,0.0f}}
/// Compare complete forecasts through the retained traffic policy without publishing reservations.
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_traffic_compare_forecasts(const BtsTrafficForecast* current, const BtsTrafficForecast* candidate, const BtsNavigationQueryPolicy* traffic, const BtsTrafficSettings* settings, const BtsExecutionControl* execution, BtsTrafficInfo* output);

typedef struct BtsAvoidanceMotionIntent {
    uint32_t struct_size, struct_version;
    uint64_t agent;
    const BtsMovementController* controller;
    uint64_t revision;
} BtsAvoidanceMotionIntent;
typedef enum BtsAvoidanceForecastAlgorithm {
    BTS_AVOIDANCE_FORECAST_DESTINATION = 0,
    BTS_AVOIDANCE_FORECAST_STOPPING = 1
} BtsAvoidanceForecastAlgorithm;
typedef struct BtsAvoidanceIntentSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_forecast_steps, maximum_pair_checks, maximum_bytes;
    uint64_t retry_steps;
    const BtsExecutionControl* execution;
    /* ABI 1.121; omitted by an older 56-byte caller: destination. */
    uint32_t forecast_algorithm;
} BtsAvoidanceIntentSettings;
#define BTS_AVOIDANCE_MOTION_INTENT_INIT {sizeof(BtsAvoidanceMotionIntent), BTS_NATIVE_STRUCT_VERSION_1, 0, NULL, 0}
#define BTS_AVOIDANCE_INTENT_SETTINGS_INIT {sizeof(BtsAvoidanceIntentSettings), BTS_NATIVE_STRUCT_VERSION_1, BTS_CONFIG_AVOIDANCE_INTENT_MAXIMUM_AGENTS, BTS_CONFIG_AVOIDANCE_INTENT_MAXIMUM_FORECAST_STEPS, BTS_CONFIG_AVOIDANCE_INTENT_MAXIMUM_PAIR_CHECKS, BTS_CONFIG_AVOIDANCE_INTENT_MAXIMUM_BYTES, BTS_CONFIG_AVOIDANCE_INTENT_RETRY_STEPS, NULL, BTS_AVOIDANCE_FORECAST_DESTINATION}
typedef enum BtsAvoidanceIntentStatus {
    BTS_AVOIDANCE_INTENT_NOT_REQUESTED = 0,
    BTS_AVOIDANCE_INTENT_SUCCESS = 1,
    BTS_AVOIDANCE_INTENT_INVALID_INPUT = 2,
    BTS_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY = 3,
    BTS_AVOIDANCE_INTENT_STALE = 4,
    BTS_AVOIDANCE_INTENT_FORECAST_REJECTED = 5,
    BTS_AVOIDANCE_INTENT_CONFLICT = 6,
    BTS_AVOIDANCE_INTENT_BUDGET_EXHAUSTED = 7,
    BTS_AVOIDANCE_INTENT_INTERRUPTED = 8,
    BTS_AVOIDANCE_INTENT_PHYSICAL_REJECTED = 9
} BtsAvoidanceIntentStatus;
typedef enum BtsAvoidanceAdmission {
    BTS_AVOIDANCE_ADMISSION_NONE = 0,
    BTS_AVOIDANCE_ADMISSION_REACTIVE = 1,
    BTS_AVOIDANCE_ADMISSION_FORECAST = 2,
    BTS_AVOIDANCE_ADMISSION_RETAINED_FORECAST = 3
} BtsAvoidanceAdmission;
typedef struct BtsAvoidanceIntentInfo {
    uint32_t struct_size, struct_version;
    uint32_t admission, status, forecast_status, reactive_status;
    uint64_t agent, other_agent, reactive_agent;
    uint64_t forecast_steps, pair_checks, retained_bytes;
    double conflict_seconds;
    uint64_t reactive_iterations;
    uint32_t reused_refusal, reserved;
} BtsAvoidanceIntentInfo;
#define BTS_AVOIDANCE_INTENT_INFO_INIT {sizeof(BtsAvoidanceIntentInfo), BTS_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0, 0, 0, 0}
// Inputs/controllers are borrowed synchronously. A null controller explicitly denotes
// stationary occupation, requiring zero observed velocity/acceleration and preference.
// Every solver participant appears exactly once. The returned typed diagnostic describes
// admission/refusal; a valid request returns SUCCESS even when no state was published.
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_step_intents(BtsAvoidanceSystem* system, const BtsAvoidanceMotionIntent* intents,
                          uint64_t count, const BtsAvoidanceIntentSettings* settings,
                          BtsAvoidanceIntentInfo* output);


/** ABI 1.119: owner-thread preparation with optional borrowed worker execution.
 * Capture owns immutable inputs. Execute creates no thread and may run once.
 * The owner must withdraw/join queued execution before destroying the handle.
 * Destroy refuses another thread or active execution and leaves the handle valid.
 * Retain publishes only a candidate; its preparation control ends on success.
 * Admission checks both preparation and live control through physical publication. */
typedef struct BtsPreparedAvoidanceIntents BtsPreparedAvoidanceIntents;
typedef enum BtsAvoidanceIntentCaptureStart {
    BTS_AVOIDANCE_INTENT_CAPTURE_PREPARED_COMMAND = 0,
    BTS_AVOIDANCE_INTENT_CAPTURE_CONTROLLER_OBSERVATION = 1
} BtsAvoidanceIntentCaptureStart;
typedef enum BtsAvoidanceIntentExecutionThread {
    BTS_AVOIDANCE_INTENT_EXECUTION_OWNER = 0,
    BTS_AVOIDANCE_INTENT_EXECUTION_WORKER = 1
} BtsAvoidanceIntentExecutionThread;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_capture_intents(BtsAvoidanceSystem* system, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, uint32_t capture_start, uint32_t execution_thread, BtsPreparedAvoidanceIntents** work, BtsAvoidanceIntentInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_prepared_avoidance_intents_execute(BtsPreparedAvoidanceIntents* work);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_prepared_avoidance_intents_info(const BtsPreparedAvoidanceIntents* work, uint32_t* ready, BtsAvoidanceIntentInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_prepared_avoidance_intents_destroy(BtsPreparedAvoidanceIntents* work);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_retain_prepared_intents(BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, uint32_t* retained);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_admit_prepared_intents(BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, uint64_t elapsed, BtsAvoidanceIntentInfo* info);
/* ABI 1.120: fast steps apply immediately; cold forecasts return owned pending work.
 * Execute then finish once on the same owner. Mutation/new steps invalidate pending work.
 * Both preparation and live controls apply; source revisions must track intent changes. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_begin_intent_step(BtsAvoidanceSystem* system, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, uint32_t execution_thread, BtsPreparedAvoidanceIntents** work, BtsAvoidanceIntentInfo* info);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_finish_intent_step(BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, BtsAvoidanceIntentInfo* info);


typedef struct BtsNativeApi {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t abi_patch;
    BtsNativeCapabilityFlags capabilities;
    // NOLINTNEXTLINE(modernize-redundant-void-arg): the function table is consumed directly from C.
    uint32_t(BTS_NATIVE_CALL* api_version)(void);
    BtsNavigationStatus(BTS_NATIVE_CALL* get_version)(BtsNativeVersionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* get_last_error)(BtsErrorInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_create)(const BtsNavigationVolumeCreateInfo*,
                                                        BtsNavigationVolume**);
    void(BTS_NATIVE_CALL* volume_destroy)(BtsNavigationVolume*);
    uint64_t(BTS_NATIVE_CALL* volume_id)(const BtsNavigationVolume*);
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_set_occupied)(
        BtsNavigationVolume*, int32_t, int32_t, int32_t, int);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_find)(const BtsNavigationVolume*,
                                                    const BtsNavigationPathQuery*,
                                                    BtsNavigationPath**);
    void(BTS_NATIVE_CALL* path_destroy)(BtsNavigationPath*);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_get_count)(const BtsNavigationPath*, uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_get_point)(const BtsNavigationPath*,
                                                         uint64_t,
                                                         BtsNavigationPathPointInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_get_info)(const BtsNavigationPath*,
                                                        BtsNavigationPathInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_create)(const BtsNavigationWorldCreateInfo*,
                                                       BtsNavigationWorld**);
    void(BTS_NATIVE_CALL* world_destroy)(BtsNavigationWorld*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_add_volume)(BtsNavigationWorld*,
                                                           const BtsNavigationVolume*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_remove_volume)(BtsNavigationWorld*, uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_capture_snapshot)(const BtsNavigationWorld*,
                                                                 BtsNavigationSnapshot**);
    void(BTS_NATIVE_CALL* snapshot_destroy)(BtsNavigationSnapshot*);
    BtsNavigationStatus(BTS_NATIVE_CALL* snapshot_get_info)(const BtsNavigationSnapshot*,
                                                            BtsNavigationSnapshotInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* snapshot_find_path)(const BtsNavigationSnapshot*,
                                                             const BtsNavigationPathQuery*,
                                                             BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* scheduler_create)(const BtsNavigationSchedulerCreateInfo*,
                                                           BtsNavigationScheduler**);
    void(BTS_NATIVE_CALL* scheduler_destroy)(BtsNavigationScheduler*);
    BtsNavigationStatus(BTS_NATIVE_CALL* scheduler_submit)(BtsNavigationScheduler*,
                                                           const BtsNavigationSnapshot*,
                                                           const BtsNavigationAsyncQuery*,
                                                           BtsNavigationQuery**);
    BtsNavigationStatus(BTS_NATIVE_CALL* scheduler_get_stats)(const BtsNavigationScheduler*,
                                                              BtsNavigationSchedulerStats*);
    void(BTS_NATIVE_CALL* query_destroy)(BtsNavigationQuery*);
    uint64_t(BTS_NATIVE_CALL* query_id)(const BtsNavigationQuery*);
    BtsNavigationQueryState(BTS_NATIVE_CALL* query_state)(const BtsNavigationQuery*);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_cancel)(BtsNavigationQuery*);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_wait)(BtsNavigationQuery*, uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_get_result)(const BtsNavigationQuery*,
                                                           BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* trajectory_create)(const BtsNavigationPath*,
                                                            const BtsNavigationVolume*,
                                                            const BtsNavigationTrajectorySettings*,
                                                            BtsNavigationTrajectory**);
    void(BTS_NATIVE_CALL* trajectory_destroy)(BtsNavigationTrajectory*);
    BtsNavigationStatus(BTS_NATIVE_CALL* trajectory_get_info)(const BtsNavigationTrajectory*,
                                                              BtsNavigationTrajectoryInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* trajectory_sample)(const BtsNavigationTrajectory*,
                                                            float,
                                                            BtsNavigationTrajectorySample*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_create)(const BtsNavigationAgentProfile*,
                                                          const BtsMovementControllerSettings*,
                                                          BtsMovementController**);
    void(BTS_NATIVE_CALL* movement_destroy)(BtsMovementController*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_set_path)(BtsMovementController*,
                                                            const BtsNavigationPath*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_set_trajectory)(
        BtsMovementController*,
        const BtsNavigationPath*,
        const BtsNavigationVolume*,
        const BtsNavigationTrajectorySettings*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_update)(BtsMovementController*,
                                                          const BtsMovementState*,
                                                          float,
                                                          BtsMovementCommand*);
    void(BTS_NATIVE_CALL* movement_clear)(BtsMovementController*);
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_replace_occupied)(
        BtsNavigationVolume*, const BtsAabb*, const BtsInt3*, uint64_t, uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_create)(const BtsTriangle*,
                                                        uint64_t,
                                                        const BtsAabb*,
                                                        const BtsGroundNavigationSettings*,
                                                        BtsGroundNavigation**);
    void(BTS_NATIVE_CALL* ground_destroy)(BtsGroundNavigation*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_get_info)(const BtsGroundNavigation*,
                                                          BtsGroundNavigationInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_find_path)(const BtsGroundNavigation*,
                                                           const BtsNavigationPathQuery*,
                                                           BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_capture_debug)(const BtsGroundNavigation*,
                                                               BtsGroundDebugSnapshot**);
    void(BTS_NATIVE_CALL* ground_debug_destroy)(BtsGroundDebugSnapshot*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_debug_get_info)(const BtsGroundDebugSnapshot*,
                                                                BtsGroundDebugSnapshotInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_debug_get_tile)(const BtsGroundDebugSnapshot*,
                                                                uint64_t,
                                                                BtsGroundDebugTile*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_debug_get_polygon)(const BtsGroundDebugSnapshot*,
                                                                   uint64_t,
                                                                   BtsGroundDebugPolygon*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_debug_get_link)(const BtsGroundDebugSnapshot*,
                                                                uint64_t,
                                                                BtsGroundDebugLink*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_create)(const BtsNavigationEngineCreateInfo*,
                                                        BtsNavigationEngine**);
    void(BTS_NATIVE_CALL* engine_destroy)(BtsNavigationEngine*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_add_volume)(BtsNavigationEngine*,
                                                            const BtsNavigationVolume*,
                                                            BtsNavigationEngineRegionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_build_surface)(BtsNavigationEngine*,
                                                               const BtsTriangle*,
                                                               uint64_t,
                                                               const BtsSurfaceNavigationSettings*,
                                                               BtsNavigationEngineRegionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_build_ground)(BtsNavigationEngine*,
                                                              const BtsTriangle*,
                                                              uint64_t,
                                                              const BtsAabb*,
                                                              const BtsGroundNavigationSettings*,
                                                              BtsNavigationEngineRegionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_remove_region)(BtsNavigationEngine*,
                                                               const BtsNavigationEngineHandle*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_agent_create)(BtsNavigationEngine*,
                                                              const BtsNavigationAgentProfile*,
                                                              const BtsMovementControllerSettings*,
                                                              BtsNavigationEngineHandle*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_agent_destroy)(BtsNavigationEngine*,
                                                               const BtsNavigationEngineHandle*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate)(BtsNavigationEngine*,
                                                          const BtsNavigationEngineHandle*,
                                                          const BtsVec3*,
                                                          const BtsVec3*,
                                                          BtsNavigationEngineStartInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_cancel)(BtsNavigationEngine*,
                                                        const BtsNavigationEngineHandle*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_update)(BtsNavigationEngine*,
                                                        const BtsNavigationEngineHandle*,
                                                        const BtsMovementState*,
                                                        float,
                                                        BtsNavigationEngineFrame*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_status)(const BtsNavigationEngine*,
                                                            const BtsNavigationEngineHandle*,
                                                            BtsNavigationEngineFrame*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_route)(const BtsNavigationEngine*,
                                                           const BtsNavigationEngineHandle*,
                                                           BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_capture_ground_debug)(
        BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsGroundDebugSnapshot**);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_ground_info)(const BtsNavigationEngine*,
                                                                 const BtsNavigationEngineHandle*,
                                                                 BtsGroundNavigationInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate_query)(BtsNavigationEngine*,
                                                                const BtsNavigationEngineHandle*,
                                                                const BtsNavigationPathQuery*,
                                                                BtsNavigationEngineStartInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_build_volume)(BtsNavigationEngine*,
                                                              const BtsTriangle*,
                                                              uint64_t,
                                                              const BtsNavigationVolumeCreateInfo*,
                                                              BtsNavigationEngineRegionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_connect_regions)(BtsNavigationEngine*,
                                                                 const BtsNavigationConnection*,
                                                                 uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_build_ground_stream)(
        BtsNavigationEngine*,
        const BtsTriangle*,
        uint64_t,
        const BtsAabb*,
        const BtsGroundNavigationSettings*,
        const BtsGroundStreamingSettings*,
        BtsNavigationEngineRegionInfo*,
        BtsGroundStreamingUpdate*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_synchronize_ground_stream)(
        BtsNavigationEngine*,
        const BtsNavigationEngineHandle*,
        const BtsTriangle*,
        uint64_t,
        const BtsAabb*,
        const BtsGroundNavigationSettings*,
        const BtsGroundStreamingSettings*,
        BtsGroundStreamingUpdate*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_get_progress)(const BtsMovementController*,
                                                                BtsMovementProgress*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate_async)(BtsNavigationEngine*,
                                                                const BtsNavigationEngineHandle*,
                                                                const BtsVec3*,
                                                                const BtsVec3*,
                                                                BtsNavigationEngineRequest**);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate_through)(BtsNavigationEngine*,
                                                                  const BtsNavigationEngineHandle*,
                                                                  const BtsVec3*,
                                                                  const BtsVec3*,
                                                                  uint64_t,
                                                                  BtsNavigationEngineStartInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_append_destination)(
        BtsNavigationEngine*, const BtsNavigationEngineHandle*, const BtsVec3*);
    void(BTS_NATIVE_CALL* engine_request_destroy)(BtsNavigationEngineRequest*);
    uint64_t(BTS_NATIVE_CALL* engine_request_id)(const BtsNavigationEngineRequest*);
    BtsNavigationEngineRequestState(BTS_NATIVE_CALL* engine_request_state)(
        const BtsNavigationEngineRequest*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_request_cancel)(BtsNavigationEngineRequest*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_request_wait)(const BtsNavigationEngineRequest*,
                                                              uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_request_get_result)(
        const BtsNavigationEngineRequest*, BtsNavigationEngineStartInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_notify_changed)(BtsNavigationEngine*,
                                                                const BtsAabb*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_runtime_stats)(
        const BtsNavigationEngine*, BtsNavigationEngineRuntimeStats*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_observe_temporary_obstacle)(
        BtsNavigationEngine*,
        const BtsNavigationTemporaryObstacleObservation*,
        BtsNavigationTemporaryObstacleState*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_remove_temporary_obstacle)(BtsNavigationEngine*,
                                                                           uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_motion_plan)(const BtsNavigationEngine*,
                                                                 const BtsNavigationEngineHandle*,
                                                                 BtsMotionPlan**);
    void(BTS_NATIVE_CALL* motion_plan_destroy)(BtsMotionPlan*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_info)(const BtsMotionPlan*,
                                                               uint32_t*,
                                                               BtsNavigationTrajectoryInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_sample)(const BtsMotionPlan*,
                                                             float,
                                                             BtsNavigationTrajectorySample*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_path)(const BtsMotionPlan*,
                                                               BtsNavigationPath**);
    /** ABI 1.19 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_diagnostics)(const BtsMotionPlan*,
                                                                      BtsMotionPlanDiagnostics*);
    /** ABI 1.20 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_segment_count)(const BtsMotionPlan*,
                                                                        uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_segment)(const BtsMotionPlan*,
                                                                  uint64_t,
                                                                  BtsMotionPlanSegmentInfo*,
                                                                  BtsMotionPlan**);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_departure)(const BtsMotionPlan*,
                                                                    uint64_t,
                                                                    BtsMotionPlanActionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_plan_get_departure_guide_point)(
        const BtsMotionPlan*, uint64_t, uint64_t, BtsVec3*);
    /** ABI 1.21 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* path_get_corridor_count)(const BtsNavigationPath*,
                                                                  uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_capture_corridor)(const BtsNavigationPath*,
                                                                uint64_t,
                                                                BtsNavigationCorridor**);
    void(BTS_NATIVE_CALL* corridor_destroy)(BtsNavigationCorridor*);
    BtsNavigationStatus(BTS_NATIVE_CALL* corridor_get_info)(const BtsNavigationCorridor*,
                                                            BtsNavigationCorridorInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* corridor_copy_vertices)(const BtsNavigationCorridor*,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 BtsVec3*);
    BtsNavigationStatus(BTS_NATIVE_CALL* corridor_copy_triangles)(const BtsNavigationCorridor*,
                                                                  uint64_t,
                                                                  uint64_t,
                                                                  BtsNavigationCorridorTriangle*);
    BtsNavigationStatus(BTS_NATIVE_CALL* corridor_copy_cells)(const BtsNavigationCorridor*,
                                                              uint64_t,
                                                              uint64_t,
                                                              BtsNavigationCorridorCell*);
    /** ABI 1.23 tail: external action protocol. */
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_register_external_action)(
        BtsNavigationEngine*,
        BtsNavigationActionTarget,
        uint64_t,
        const BtsNavigationActionPolicy*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_unregister_external_action)(
        BtsNavigationEngine*, BtsNavigationActionTarget, uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_capture_pending_action)(
        const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsNavigationAction**);
    void(BTS_NATIVE_CALL* action_destroy)(BtsNavigationAction*);
    BtsNavigationStatus(BTS_NATIVE_CALL* action_get_info)(const BtsNavigationAction*,
                                                          BtsNavigationActionInfo*,
                                                          BtsMotionPlanActionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* action_copy_guide_points)(const BtsNavigationAction*,
                                                                   uint64_t,
                                                                   uint64_t,
                                                                   BtsVec3*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_complete_action)(BtsNavigationEngine*,
                                                                 const BtsNavigationEngineHandle*,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 BtsNavigationActionOutcome);
    /** ABI 1.26 tail: background Ground stream diagnostics. */
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_ground_stream_state)(
        const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsGroundStreamingState*);
    /** ABI 1.27 tail: synchronous host collision validation for authored guided rails. */
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_connect_guided_regions)(
        BtsNavigationEngine*,
        const BtsNavigationConnection*,
        const BtsTrajectoryConstraint*,
        float,
        uint64_t*);
    /** ABI 1.29 tail: atomic Ground LOD publication and per-level diagnostics. */
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_build_ground_lod)(
        BtsNavigationEngine*,
        const BtsTriangle*,
        uint64_t,
        const BtsAabb*,
        const BtsGroundLodLevelRequest* const*,
        uint64_t,
        BtsGroundLodResultInfo*);
    /** ABI 1.30 tail: configured standalone smoothing. */
    BtsNavigationStatus(BTS_NATIVE_CALL* trajectory_create_configured)(
        const BtsNavigationPath*,
        const BtsNavigationVolume*,
        const BtsNavigationTrajectorySettings*,
        const BtsSmoothingSettings*,
        BtsNavigationTrajectory**);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_set_trajectory_configured)(
        BtsMovementController*,
        const BtsNavigationPath*,
        const BtsNavigationVolume*,
        const BtsNavigationTrajectorySettings*,
        const BtsSmoothingSettings*);
    /** ABI 1.31 tail. Output is cleared on invalid input. No collision/physics claim. */
    BtsNavigationStatus(BTS_NATIVE_CALL* steering_evaluate)(const BtsSteeringObservation*,
                                                            const BtsSteeringIntent*,
                                                            BtsVec3*);
    BtsNavigationStatus(BTS_NATIVE_CALL* orca_create)(const BtsOrcaSettings* settings,
                                                      BtsAvoidanceSystem** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* context_steering_create)(
        const BtsContextSteeringSettings* settings, BtsAvoidanceSystem** output);
    void(BTS_NATIVE_CALL* avoidance_destroy)(BtsAvoidanceSystem* system);
    BtsNavigationStatus(BTS_NATIVE_CALL* orca_add_agent)(BtsAvoidanceSystem* system,
                                                         const BtsVec3* position,
                                                         const BtsOrcaAgentSettings* settings,
                                                         uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* context_steering_add_agent)(
        BtsAvoidanceSystem* system,
        const BtsVec3* position,
        const BtsContextAgentSettings* settings,
        uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* context_steering_add_obstacle)(
        BtsAvoidanceSystem* system,
        const BtsVec3* position,
        const BtsAvoidanceShape* shape,
        const BtsVec3* velocity,
        uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_remove_agent)(BtsAvoidanceSystem* system,
                                                                 uint64_t agent);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_get_agent_count)(BtsAvoidanceSystem* system,
                                                                    uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_set_position)(BtsAvoidanceSystem* system,
                                                                 uint64_t agent,
                                                                 const BtsVec3* position);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_set_preferred_velocity)(
        BtsAvoidanceSystem* system, uint64_t agent, const BtsVec3* velocity);
    BtsNavigationStatus(BTS_NATIVE_CALL* context_steering_set_velocity)(BtsAvoidanceSystem* system,
                                                                        uint64_t agent,
                                                                        const BtsVec3* velocity);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_set_shape)(BtsAvoidanceSystem* system,
                                                              uint64_t agent,
                                                              const BtsAvoidanceShape* shape);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_get_agent_state)(BtsAvoidanceSystem* system,
                                                                    uint64_t agent,
                                                                    BtsAvoidanceAgentState* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_step)(BtsAvoidanceSystem* system,
                                                         const BtsNavigationVolume* volume,
                                                         float boundary_padding);
    BtsNavigationStatus(BTS_NATIVE_CALL* context_steering_set_pair)(
        BtsAvoidanceSystem* system,
        uint64_t observer,
        uint64_t neighbour,
        const BtsContextPairParameters* parameters);
    BtsNavigationStatus(BTS_NATIVE_CALL* context_steering_clear_pair)(BtsAvoidanceSystem* system,
                                                                      uint64_t observer,
                                                                      uint64_t neighbour);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_set_intent)(BtsAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               const BtsSteeringIntent* intent,
                                                               const BtsVec3* forward);
    /** ABI 1.33 tail: shared inspection for all region domains. */
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_inspect)(const BtsNavigationVolume*,
                                                         const BtsInspectionSettings*,
                                                         BtsNavigationInspection**);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_inspect)(const BtsGroundNavigation*,
                                                         const BtsInspectionSettings*,
                                                         BtsNavigationInspection**);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_inspect)(const BtsNavigationEngine*,
                                                         const BtsNavigationEngineHandle*,
                                                         const BtsInspectionSettings*,
                                                         BtsNavigationInspection**);
    void(BTS_NATIVE_CALL* inspection_destroy)(BtsNavigationInspection*);
    BtsNavigationStatus(BTS_NATIVE_CALL* inspection_get_info)(const BtsNavigationInspection*,
                                                              BtsInspectionInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* inspection_get_primitive)(const BtsNavigationInspection*,
                                                                   uint64_t,
                                                                   BtsInspectionPrimitive*);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_capabilities)(uint64_t, BtsQueryCapabilities*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_query_capabilities)(const BtsNavigationEngine*,
                                                                 const BtsNavigationEngineHandle*,
                                                                 BtsQueryCapabilities*);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_policy_create)(const BtsQueryPolicySettings*, BtsNavigationQueryPolicy**);
    void(BTS_NATIVE_CALL* query_policy_destroy)(BtsNavigationQueryPolicy*);
    /** ABI 1.38 tail: retained smoothing proposals. */
    BtsNavigationStatus(BTS_NATIVE_CALL* smoothing_strategy_create)(const BtsSmoothingStrategySettings*, BtsSmoothingStrategy**);
    void(BTS_NATIVE_CALL* smoothing_strategy_destroy)(BtsSmoothingStrategy*);
    BtsNavigationStatus(BTS_NATIVE_CALL* trajectory_create_custom)(const BtsNavigationPath*, const BtsNavigationVolume*, const BtsNavigationTrajectorySettings*, const BtsSmoothingSettings*, const BtsSmoothingStrategy*, BtsNavigationTrajectory**);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_set_trajectory_custom)(BtsMovementController*, const BtsNavigationPath*, const BtsNavigationVolume*, const BtsNavigationTrajectorySettings*, const BtsSmoothingSettings*, const BtsSmoothingStrategy*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_ground_vehicle)(const BtsGroundVehicleMotionSettings*, BtsMotionModel**);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_six_dof)(const BtsSixDofMotionSettings*, BtsMotionModel**);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_custom)(const BtsMotionModelSettings*, BtsMotionModel**);
    void(BTS_NATIVE_CALL* motion_model_destroy)(BtsMotionModel*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_step)(const BtsMotionModel*, const BtsMotionState*, const BtsMotionControl*, const BtsMotionEnvironment*, float, BtsMotionStep*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_registry_create)(BtsMotionModelRegistry**);
    void(BTS_NATIVE_CALL* motion_model_registry_destroy)(BtsMotionModelRegistry*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_registry_register)(BtsMotionModelRegistry*, uint64_t, const BtsMotionModel*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_registry_unregister)(BtsMotionModelRegistry*, uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_registry_resolve)(const BtsMotionModelRegistry*, uint64_t, BtsMotionModel**);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_registry_copy_ids)(const BtsMotionModelRegistry*, uint64_t*, size_t, size_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_registry_clear)(BtsMotionModelRegistry*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_copy_name)(const BtsMotionModel*, char*, size_t, size_t*);
    /** ABI 1.40: retained host providers. */
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_create)(const BtsNavigationProviderSettings*,
                                                          BtsNavigationProvider**);
    void(BTS_NATIVE_CALL* provider_destroy)(BtsNavigationProvider*);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_find_path)(const BtsNavigationProvider*,
                                                             const BtsNavigationPathQuery*,
                                                             BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_add_provider)(BtsNavigationEngine*,
                                                              const BtsNavigationProvider*,
                                                              BtsNavigationEngineRegionInfo*);
    /** ABI 1.41 tail: retained planners and generational registries. */
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_builtin)(BtsNavigationSearchAlgorithm algorithm,
                                                          BtsNavigationPlanner** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_create)(
        const BtsNavigationPlannerSettings* settings, BtsNavigationPlanner** output);
    void(BTS_NATIVE_CALL* planner_destroy)(BtsNavigationPlanner* planner);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_find_path)(const BtsNavigationPlanner* planner,
                                                            const BtsNavigationVolume* volume,
                                                            const BtsNavigationPathQuery* query,
                                                            BtsNavigationPath** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_get_algorithm)(
        const BtsNavigationPlanner* planner, BtsNavigationSearchAlgorithm* algorithm);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_copy_name)(const BtsNavigationPlanner* planner,
                                                            char* output,
                                                            size_t capacity,
                                                            size_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_create)(
        BtsNavigationPlannerRegistry** output);
    void(BTS_NATIVE_CALL* planner_registry_destroy)(BtsNavigationPlannerRegistry* registry);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_register)(
        BtsNavigationPlannerRegistry* registry,
        const BtsNavigationPlanner* planner,
        uint64_t* handle);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_unregister)(
        BtsNavigationPlannerRegistry* registry, uint64_t handle);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_resolve)(
        const BtsNavigationPlannerRegistry* registry,
        uint64_t handle,
        BtsNavigationPlanner** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_contains)(
        const BtsNavigationPlannerRegistry* registry, uint64_t handle, uint32_t* found);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_get_count)(
        const BtsNavigationPlannerRegistry* registry, uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_clear)(
        BtsNavigationPlannerRegistry* registry);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_write_result)(const BtsNavigationPath*,
                                                            const struct BtsPluginPathRequest*);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_observer_create)(const BtsQueryObserverSettings*,
                                                                BtsNavigationQueryObserver**);
    void(BTS_NATIVE_CALL* query_observer_destroy)(BtsNavigationQueryObserver*);
    BtsNavigationStatus(BTS_NATIVE_CALL* pipeline_create)(const BtsNavigationPlanner*,
                                                          const BtsNavigationPathQuery*,
                                                          BtsNavigationQueryPipeline**);
    void(BTS_NATIVE_CALL* pipeline_destroy)(BtsNavigationQueryPipeline*);
    BtsNavigationStatus(BTS_NATIVE_CALL* pipeline_find_path)(const BtsNavigationQueryPipeline*,
                                                             const BtsNavigationVolume*,
                                                             const BtsVec3*,
                                                             const BtsVec3*,
                                                             BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* events_create)(uint64_t, BtsNavigationEventStream**);
    void(BTS_NATIVE_CALL* events_destroy)(BtsNavigationEventStream*);
    BtsNavigationStatus(BTS_NATIVE_CALL* events_drain)(BtsNavigationEventStream*,
                                                       BtsNavigationEvent*,
                                                       uint64_t,
                                                       uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* events_get_stats)(const BtsNavigationEventStream*,
                                                           BtsNavigationEventStats*);
    BtsNavigationStatus(BTS_NATIVE_CALL* planner_registry_create_with_events)(
        const BtsNavigationEventStream*, BtsNavigationPlannerRegistry**);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_create_data)(const BtsNavigationPathData*,
                                                           BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_capture_data)(const BtsNavigationPath*,
                                                            BtsNavigationPathData*,
                                                            BtsNavigationPathDataOwner**);
    void(BTS_NATIVE_CALL* path_data_destroy)(BtsNavigationPathDataOwner*);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_create)(const BtsNavigationVolume* const*,
                                                       uint64_t count,
                                                       BtsNavigationChunk**);
    void(BTS_NATIVE_CALL* chunk_destroy)(BtsNavigationChunk*);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_load_complete)(BtsNavigationChunkLoadRequest*,
                                                              const BtsNavigationChunk*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_create)(const BtsNavigationStreamingSettings*,
                                                           BtsNavigationStreaming**);
    void(BTS_NATIVE_CALL* streaming_destroy)(BtsNavigationStreaming*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_register_chunk)(
        BtsNavigationStreaming*, const BtsNavigationChunkLoaderSettings*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_unregister_chunk)(BtsNavigationStreaming*,
                                                                     uint64_t id);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_add_invoker)(
        BtsNavigationStreaming*, const BtsNavigationStreamingInvoker*, uint64_t* output_id);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_update_invoker)(
        BtsNavigationStreaming*, const BtsNavigationStreamingInvoker*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_remove_invoker)(BtsNavigationStreaming*,
                                                                   uint64_t id);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_update)(BtsNavigationStreaming*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_clear)(BtsNavigationStreaming*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_get_stats)(const BtsNavigationStreaming*,
                                                              BtsNavigationStreamingStats*);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_loaded_chunks)(const BtsNavigationStreaming*,
                                                                  uint64_t* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_capture_snapshot)(const BtsNavigationStreaming*,
                                                                     BtsNavigationSnapshot**);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_read)(const BtsNavigationReadStream*,
                                                     const BtsNavigationChunkLimits*,
                                                     BtsNavigationChunk**);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_write)(const BtsNavigationChunk*,
                                                      const BtsNavigationWriteStream*);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_get_info)(const BtsNavigationChunk*,
                                                         BtsNavigationChunkInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_get_volume)(const BtsNavigationChunk*,
                                                           uint64_t index,
                                                           BtsNavigationVolume**);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_add_volume)(BtsNavigationChunk*,
                                                           const BtsNavigationVolume*);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_clear_volumes)(BtsNavigationChunk*);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_set_boundaries)(
        BtsNavigationChunk*, const BtsNavigationChunkBoundaryVoxel*, uint64_t count);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_get_boundary)(
        const BtsNavigationChunk*,
        uint64_t index,
        BtsNavigationChunkBoundaryVoxel*,
        BtsNavigationChunkAdjacentVoxel* adjacency,
        uint64_t capacity);
    BtsNavigationStatus(BTS_NATIVE_CALL* chunk_replace_occupied)(BtsNavigationChunk*,
                                                                 const BtsAabb*,
                                                                 const BtsInt3*,
                                                                 uint64_t count,
                                                                 BtsNavigationChunkUpdateStats*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_create)(BtsNavigationWorldArchive**);
    void(BTS_NATIVE_CALL* world_archive_destroy)(BtsNavigationWorldArchive*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_read)(const BtsNavigationReadStream*,
                                                             const BtsNavigationWorldArchiveLimits*,
                                                             BtsNavigationWorldArchive**);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_write)(const BtsNavigationWorldArchive*,
                                                              const BtsNavigationWriteStream*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_add_chunk)(
        BtsNavigationWorldArchive*, const BtsNavigationWorldChunkRecord*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_prepare)(
        BtsNavigationWorldArchive*,
        const BtsNavigationWorldChunkRecord*,
        uint64_t count,
        const BtsNavigationChunkBuildSettings*,
        uint32_t rebuild,
        BtsNavigationChunkBuildStats*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_add_delta)(BtsNavigationWorldArchive*,
                                                                  const BtsNavigationWorldDelta*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_apply_deltas)(BtsNavigationWorldArchive*,
                                                                     BtsNavigationWorldDeltaStats*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_install)(const BtsNavigationWorldArchive*,
                                                                BtsNavigationStreaming*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_clear)(BtsNavigationWorldArchive*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_get_info)(const BtsNavigationWorldArchive*,
                                                                 BtsNavigationWorldArchiveInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_get_chunk)(const BtsNavigationWorldArchive*,
                                                                  uint64_t index,
                                                                  BtsNavigationWorldChunkRecord*);
    BtsNavigationStatus(BTS_NATIVE_CALL* world_archive_get_delta)(const BtsNavigationWorldArchive*,
                                                                  uint64_t index,
                                                                  BtsNavigationWorldDelta*,
                                                                  BtsInt3* coordinates,
                                                                  uint64_t capacity);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_route)(const BtsNavigationStreaming*,
                                                          const BtsVec3*,
                                                          const BtsVec3*,
                                                          BtsNavigationCoarseRoute**);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_create)(BtsNavigationConnectivityGraph**);
    void(BTS_NATIVE_CALL* connectivity_destroy)(BtsNavigationConnectivityGraph*);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_rebuild)(
        BtsNavigationConnectivityGraph*, const BtsNavigationConnectivityInput*);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_clear)(BtsNavigationConnectivityGraph*);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_get_info)(
        const BtsNavigationConnectivityGraph*, BtsNavigationTopologyInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_copy_nodes)(
        const BtsNavigationConnectivityGraph*,
        uint64_t first,
        uint64_t count,
        BtsNavigationTopologyNode*);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_copy_portals)(
        const BtsNavigationConnectivityGraph*,
        uint64_t first,
        uint64_t count,
        BtsNavigationTopologyPortal*);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_route_nodes)(
        const BtsNavigationConnectivityGraph*,
        uint64_t start,
        uint64_t goal,
        BtsNavigationCoarseRoute**);
    BtsNavigationStatus(BTS_NATIVE_CALL* connectivity_route_points)(
        const BtsNavigationConnectivityGraph*,
        const BtsVec3*,
        const BtsVec3*,
        BtsNavigationCoarseRoute**);
    void(BTS_NATIVE_CALL* coarse_route_destroy)(BtsNavigationCoarseRoute*);
    BtsNavigationStatus(BTS_NATIVE_CALL* coarse_route_get_info)(const BtsNavigationCoarseRoute*,
                                                                BtsNavigationCoarseRouteInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* coarse_route_copy_nodes)(const BtsNavigationCoarseRoute*,
                                                                  uint64_t first,
                                                                  uint64_t count,
                                                                  uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* coarse_route_copy_portals)(const BtsNavigationCoarseRoute*,
                                                                    uint64_t first,
                                                                    uint64_t count,
                                                                    BtsNavigationTopologyPortal*);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_create)(
        const BtsSurfaceStreamingSettings* settings, BtsSurfaceStreaming** output);
    void(BTS_NATIVE_CALL* surface_streaming_destroy)(BtsSurfaceStreaming* stream);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_register)(
        BtsSurfaceStreaming* stream, const BtsSurfaceTileSettings* settings);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_unregister)(BtsSurfaceStreaming* stream,
                                                                       uint64_t id);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_add_invoker)(
        BtsSurfaceStreaming* stream,
        const BtsNavigationStreamingInvoker* invoker,
        uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_update_invoker)(
        BtsSurfaceStreaming* stream, const BtsNavigationStreamingInvoker* invoker);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_remove_invoker)(
        BtsSurfaceStreaming* stream, uint64_t id);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_update)(BtsSurfaceStreaming* stream);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_clear)(BtsSurfaceStreaming* stream);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_rebuild)(BtsSurfaceStreaming* stream,
                                                                    uint64_t id,
                                                                    const BtsTriangle* triangles,
                                                                    uint64_t count);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_find_path)(
        const BtsSurfaceStreaming* stream,
        const BtsNavigationPathQuery* query,
        BtsNavigationPath** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_project)(
        const BtsSurfaceStreaming* stream, const BtsVec3* point, BtsSurfaceProjection* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_tile)(const BtsSurfaceStreaming* stream,
                                                                 uint64_t id,
                                                                 BtsNavigationProvider** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_stats)(const BtsSurfaceStreaming* stream,
                                                                  BtsSurfaceStreamingStats* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_load_complete)(BtsSurfaceLoadRequest* request,
                                                                const BtsTriangle* triangles,
                                                                uint64_t count);
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_capture_provider)(const BtsNavigationVolume* volume,
                                                                  BtsNavigationProvider** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_volume_view)(
        const BtsNavigationProvider* provider, BtsPluginVolumeView* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_create)(BtsNavigationResolution** output);
    void(BTS_NATIVE_CALL* resolution_destroy)(BtsNavigationResolution* resolution);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_build)(BtsNavigationResolution* resolution,
                                                           const BtsTriangle* triangles,
                                                           uint64_t triangle_count,
                                                           const BtsResolutionRegion* regions,
                                                           uint64_t region_count,
                                                           const BtsResolutionSettings* settings,
                                                           BtsResolutionBuildResult* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_find_path)(
        const BtsNavigationResolution* resolution,
        const BtsNavigationPathQuery* query,
        BtsNavigationPath** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_clear)(BtsNavigationResolution* resolution);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_info)(const BtsNavigationResolution* resolution,
                                                          BtsResolutionInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_region)(
        const BtsNavigationResolution* resolution,
        uint64_t index,
        BtsResolutionRegion* output,
        char* name,
        uint64_t capacity);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_provider)(
        const BtsNavigationResolution* resolution, uint64_t index, BtsNavigationProvider** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* resolution_provider_at)(
        const BtsNavigationResolution* resolution,
        const BtsVec3* point,
        BtsNavigationProvider** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_create)(uint64_t maximum_history,
                                                           BtsNavigationModifiers** output);
    void(BTS_NATIVE_CALL* modifiers_destroy)(BtsNavigationModifiers* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_add)(BtsNavigationModifiers* value,
                                                        const BtsModifierVolume* modifier,
                                                        uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_update)(BtsNavigationModifiers* value,
                                                           const BtsModifierVolume* modifier);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_remove)(BtsNavigationModifiers* value,
                                                           uint64_t id);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_clear)(BtsNavigationModifiers* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_revision)(const BtsNavigationModifiers* value,
                                                             uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_path_affected)(
        const BtsNavigationModifiers* value,
        const BtsNavigationPath* path,
        uint64_t since_revision,
        uint32_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifiers_snapshot)(const BtsNavigationModifiers* value,
                                                             BtsModifierSnapshot** output);
    void(BTS_NATIVE_CALL* modifier_snapshot_destroy)(BtsModifierSnapshot* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifier_snapshot_info)(const BtsModifierSnapshot* value,
                                                                 BtsModifierSnapshotInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifier_snapshot_volume)(const BtsModifierSnapshot* value,
                                                                   uint64_t index,
                                                                   BtsModifierVolume* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifier_snapshot_sample)(const BtsModifierSnapshot* value,
                                                                   const BtsVec3* point,
                                                                   uint32_t* usage,
                                                                   float* cost);
    BtsNavigationStatus(BTS_NATIVE_CALL* modifier_snapshot_policy)(
        const BtsModifierSnapshot* value,
        const BtsUsagePolicy* policy,
        BtsNavigationQueryPolicy** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_policy_retain)(const BtsNavigationQueryPolicy* value,
                                                              BtsNavigationQueryPolicy** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* query_policy_evaluate)(
        const BtsNavigationQueryPolicy* value, const BtsQueryPolicyContext* context, float* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* retained_budget_create)(uint64_t maximum_bytes,
                                                                 BtsRetainedBudget** output);
    void(BTS_NATIVE_CALL* retained_budget_destroy)(BtsRetainedBudget* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* retained_budget_info)(const BtsRetainedBudget* value,
                                                               BtsRetainedBudgetInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* occlusion_create)(const BtsNavigationVolume* volume,
                                                           const BtsRetainedBudget* budget,
                                                           BtsNavigationOcclusion** output);
    void(BTS_NATIVE_CALL* occlusion_destroy)(BtsNavigationOcclusion* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* occlusion_update)(BtsNavigationOcclusion* value,
                                                           const BtsInt3* voxels,
                                                           uint64_t count);
    BtsNavigationStatus(BTS_NATIVE_CALL* occlusion_update_shape)(
        BtsNavigationOcclusion* value,
        const BtsNavigationShape* shape,
        const BtsMotionTransform* transform,
        uint64_t maximum_voxel_tests);
    BtsNavigationStatus(BTS_NATIVE_CALL* occlusion_clear)(BtsNavigationOcclusion* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* occlusion_info)(const BtsNavigationOcclusion* value,
                                                         BtsOcclusionInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* occlusion_copy_voxels)(const BtsNavigationOcclusion* value,
                                                                BtsInt3* output,
                                                                uint64_t capacity,
                                                                uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_info)(const BtsNavigationProvider* value,
                                                        BtsProviderInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_query_capabilities)(
        const BtsNavigationProvider* value, BtsQueryCapabilities* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_inspect)(const BtsNavigationProvider* value,
                                                           const BtsInspectionSettings* settings,
                                                           BtsNavigationInspection** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_capture_constraint)(
        const BtsNavigationProvider* value,
        const BtsNavigationPath* path,
        BtsRetainedConstraint** output);
    void(BTS_NATIVE_CALL* constraint_destroy)(BtsRetainedConstraint* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_stamp)(const BtsRetainedConstraint* value,
                                                           BtsTrajectoryConstraintStamp* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_contains)(const BtsRetainedConstraint* value,
                                                              const BtsVec3* point,
                                                              uint32_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_permits_segment)(
        const BtsRetainedConstraint* value,
        const BtsVec3* start,
        const BtsVec3* end,
        float radius,
        uint32_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_preferred_room)(
        const BtsRetainedConstraint* value,
        const BtsVec3* point,
        float radius,
        float horizon,
        float* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_estimate)(const BtsNavigationProvider* value,
                                                            const BtsNavigationPathQuery* query,
                                                            BtsNavigationEstimate** output);
    void(BTS_NATIVE_CALL* estimate_destroy)(BtsNavigationEstimate* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* estimate_info)(const BtsNavigationEstimate* value,
                                                        BtsEstimateInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* estimate_path)(const BtsNavigationEstimate* value,
                                                        BtsNavigationPath** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* estimate_message)(const BtsNavigationEstimate* value,
                                                           char* output,
                                                           uint64_t capacity,
                                                           uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_callbacks)(const BtsRetainedConstraint*,
                                                               BtsTrajectoryConstraint*);
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_repair)(const BtsNavigationVolume* volume,
                                                        const BtsNavigationPath* path,
                                                        const BtsNavigationPathQuery* query,
                                                        const BtsReplanSettings* settings,
                                                        BtsNavigationReplan** output);
    void(BTS_NATIVE_CALL* replan_destroy)(BtsNavigationReplan* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* replan_info)(const BtsNavigationReplan* value,
                                                      BtsReplanInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* replan_path)(const BtsNavigationReplan* value,
                                                      BtsNavigationPath** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* replan_message)(const BtsNavigationReplan* value,
                                                         char* output,
                                                         uint64_t capacity,
                                                         uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_create)(BtsSemanticLayer** output);
    void(BTS_NATIVE_CALL* semantic_destroy)(BtsSemanticLayer* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_put)(BtsSemanticLayer* value,
                                                       const BtsSemanticArea* area,
                                                       uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_remove)(BtsSemanticLayer* value, uint64_t id);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_clear)(BtsSemanticLayer* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_revision)(const BtsSemanticLayer* value,
                                                            uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot)(const BtsSemanticLayer* value,
                                                            BtsSemanticSnapshot** output);
    void(BTS_NATIVE_CALL* semantic_snapshot_destroy)(BtsSemanticSnapshot* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot_info)(const BtsSemanticSnapshot* value,
                                                                 uint64_t* revision,
                                                                 uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot_area)(const BtsSemanticSnapshot* value,
                                                                 uint64_t index,
                                                                 BtsSemanticArea* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot_find)(const BtsSemanticSnapshot* value,
                                                                 uint64_t id,
                                                                 BtsSemanticArea* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot_resolve)(
        const BtsSemanticSnapshot* value, const BtsVec3* point, BtsSemanticArea* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot_annotate)(
        const BtsSemanticSnapshot* value,
        const BtsNavigationPath* path,
        BtsSemanticAnnotation* output,
        uint64_t capacity,
        uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* semantic_snapshot_policy)(
        const BtsSemanticSnapshot* value,
        const BtsSemanticPolicySettings* settings,
        BtsNavigationQueryPolicy** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* volume_spatial_queries)(const BtsNavigationVolume* volume,
                                                                 BtsSpatialQueries** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_spatial_queries)(
        const BtsNavigationProvider* provider, BtsSpatialQueries** output);
    void(BTS_NATIVE_CALL* spatial_destroy)(BtsSpatialQueries* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_navigable)(const BtsSpatialQueries* value,
                                                            const BtsVec3* point,
                                                            float radius,
                                                            uint32_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_navigable_batch)(const BtsSpatialQueries* value,
                                                                  const BtsVec3* points,
                                                                  uint64_t count,
                                                                  float radius,
                                                                  uint32_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_project)(const BtsSpatialQueries* value,
                                                          const BtsVec3* point,
                                                          const BtsSpatialQuerySettings* settings,
                                                          BtsSpatialProjection* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_project_batch)(
        const BtsSpatialQueries* value,
        const BtsVec3* points,
        uint64_t count,
        const BtsSpatialQuerySettings* settings,
        BtsSpatialProjection* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_random)(const BtsSpatialQueries* value,
                                                         const BtsAabb* region,
                                                         uint64_t requested_count,
                                                         const BtsSpatialQuerySettings* settings,
                                                         BtsVec3* output,
                                                         uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_trace)(const BtsSpatialQueries* source,
                                                        const BtsRaycastQuery* query,
                                                        BtsRaycastResult** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_trace_many)(
        const BtsSpatialQueries* const* sources,
        uint64_t count,
        const BtsRaycastQuery* query,
        BtsRaycastResult** output);
    void(BTS_NATIVE_CALL* raycast_destroy)(BtsRaycastResult* result);
    BtsNavigationStatus(BTS_NATIVE_CALL* raycast_info)(const BtsRaycastResult* result,
                                                       BtsRaycastInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* raycast_traversal)(const BtsRaycastResult* result,
                                                            uint32_t hit_only,
                                                            uint64_t first,
                                                            uint64_t count,
                                                            BtsVolumeVoxel* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_cone)(const BtsSpatialQueries* source,
                                                       const BtsConeCastQuery* query,
                                                       BtsConeCastResult** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_cone_many)(const BtsSpatialQueries* const* sources,
                                                            uint64_t count,
                                                            const BtsConeCastQuery* query,
                                                            BtsConeCastResult** output);
    void(BTS_NATIVE_CALL* cone_destroy)(BtsConeCastResult* result);
    BtsNavigationStatus(BTS_NATIVE_CALL* cone_info)(const BtsConeCastResult* result,
                                                    BtsConeCastInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* cone_voxels)(const BtsConeCastResult* result,
                                                      uint64_t first,
                                                      uint64_t count,
                                                      BtsVolumeVoxel* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_path_length)(const BtsSpatialQueries* source,
                                                              const BtsNavigationPathQuery* query,
                                                              BtsReachabilityDistance* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_path_lengths)(const BtsSpatialQueries* source,
                                                               const BtsNavigationPathQuery* query,
                                                               const BtsVec3* goals,
                                                               uint64_t count,
                                                               BtsReachabilityDistance* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_random_reachable)(
        const BtsSpatialQueries* source,
        const BtsNavigationPathQuery* query,
        const BtsAabb* region,
        uint64_t requested_count,
        const BtsSpatialQuerySettings* settings,
        BtsReachablePoint* output,
        uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_sample)(const BtsNavigationPath* path,
                                                      float spacing,
                                                      uint64_t maximum_samples,
                                                      BtsPathSamples** output);
    void(BTS_NATIVE_CALL* path_samples_destroy)(BtsPathSamples* samples);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_samples_count)(const BtsPathSamples* samples,
                                                             uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* path_samples_copy)(const BtsPathSamples* samples,
                                                            uint64_t first,
                                                            uint64_t count,
                                                            BtsVec3* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* tactical_create)(const BtsSpatialQueries* source,
                                                          const BtsTacticalSettings* settings,
                                                          BtsTacticalResult** output);
    void(BTS_NATIVE_CALL* tactical_destroy)(BtsTacticalResult* result);
    BtsNavigationStatus(BTS_NATIVE_CALL* tactical_info)(const BtsTacticalResult* result,
                                                        BtsTacticalInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* tactical_message)(const BtsTacticalResult* result,
                                                           char* output,
                                                           uint64_t capacity,
                                                           uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* tactical_region)(const BtsTacticalResult* result,
                                                          uint64_t index,
                                                          BtsTacticalRegion* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* tactical_region_indices)(const BtsTacticalResult* result,
                                                                  uint64_t index,
                                                                  uint32_t visible,
                                                                  uint64_t first,
                                                                  uint64_t count,
                                                                  uint32_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* tactical_find_best)(const BtsTacticalResult* result,
                                                             const BtsTacticalQuery* query,
                                                             BtsTacticalCandidate* output,
                                                             uint64_t capacity,
                                                             uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* tracker_create)(
        const BtsSpatialQueries* source,
        const BtsTrajectoryTrackingSettings* settings,
        BtsTrajectoryTracker** output);
    void(BTS_NATIVE_CALL* tracker_destroy)(BtsTrajectoryTracker* tracker);
    BtsNavigationStatus(BTS_NATIVE_CALL* tracker_update)(BtsTrajectoryTracker* tracker,
                                                         BtsNavigationTrajectory* trajectory,
                                                         const BtsVec3* agent,
                                                         const BtsVec3* target,
                                                         BtsTrajectoryTrackingInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* tracker_info)(const BtsTrajectoryTracker* tracker,
                                                       BtsTrajectoryTrackingInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* tracker_reset)(BtsTrajectoryTracker* tracker);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_create)(
        const BtsNavigationWorld* world,
        const BtsNavigationScheduler* scheduler,
        const BtsNavigationModifiers* modifiers,
        const BtsNavigationAgentProfile* agent,
        const BtsMovementControllerSettings* controller,
        BtsNavigator** output);
    void(BTS_NATIVE_CALL* navigator_destroy)(BtsNavigator* navigator);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_request)(
        BtsNavigator* navigator,
        uint32_t kind,
        const BtsVec3* position,
        const BtsVec3* destinations,
        uint64_t count,
        const BtsNavigationMoveSettings* settings,
        uint64_t* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_update_target)(BtsNavigator* navigator,
                                                                  const BtsVec3* target,
                                                                  uint32_t* accepted);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_append_destination)(BtsNavigator* navigator,
                                                                       const BtsVec3* destination,
                                                                       uint32_t* accepted);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_look_target)(BtsNavigator* navigator,
                                                                const BtsVec3* target,
                                                                uint32_t* accepted);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_stop)(BtsNavigator* navigator,
                                                         uint32_t* accepted);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_cancel)(BtsNavigator* navigator,
                                                           uint32_t* accepted);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_reset)(BtsNavigator* navigator);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_update)(BtsNavigator* navigator,
                                                           const BtsMovementState* state,
                                                           float delta_time,
                                                           BtsNavigatorOutput* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_info)(const BtsNavigator* navigator,
                                                         BtsNavigatorInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_drain_events)(BtsNavigator* navigator,
                                                                 BtsNavigatorEvents** output);
    void(BTS_NATIVE_CALL* navigator_events_destroy)(BtsNavigatorEvents* events);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_events_count)(const BtsNavigatorEvents* events,
                                                                 uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_event)(const BtsNavigatorEvents* events,
                                                          uint64_t index,
                                                          BtsNavigationMoveEvent* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* navigator_event_message)(const BtsNavigatorEvents* events,
                                                                  uint64_t index,
                                                                  char* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* inspection_create)(
        const BtsInspectionInfo* info,
        const BtsInspectionPrimitive* primitives,
        uint64_t count,
        BtsNavigationInspection** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_create)(
        const BtsRetainedConstraintSettings* settings, BtsRetainedConstraint** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* constraint_retain)(const BtsRetainedConstraint* source,
                                                            BtsRetainedConstraint** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_evaluate_segment)(
        const BtsSpatialQueries* source,
        const BtsNavigationPathQuery* query,
        BtsSegmentEvaluation* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_validate_path)(const BtsSpatialQueries* source,
                                                                const BtsNavigationPath* path,
                                                                const BtsNavigationPathQuery* query,
                                                                BtsPathValidation* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* spatial_process_path)(const BtsSpatialQueries* source,
                                                               const BtsNavigationPath* path,
                                                               const BtsNavigationPathQuery* query,
                                                               BtsNavigationPath** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* batch_create)(const BtsNavigationProvider*,
                                                       const BtsPathBatchSettings*,
                                                       BtsPathBatch**);
    BtsNavigationStatus(BTS_NATIVE_CALL* batch_add)(BtsPathBatch*, const BtsNavigationPathQuery*);
    BtsNavigationStatus(BTS_NATIVE_CALL* batch_execute)(BtsPathBatch*);
    void(BTS_NATIVE_CALL* batch_cancel)(BtsPathBatch*);
    BtsNavigationStatus(BTS_NATIVE_CALL* batch_count)(const BtsPathBatch*, uint64_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* batch_result)(const BtsPathBatch*,
                                                       uint64_t,
                                                       uint32_t*,
                                                       BtsNavigationPath**);
    void(BTS_NATIVE_CALL* batch_destroy)(BtsPathBatch*);
    BtsNavigationStatus(BTS_NATIVE_CALL* ground_capture_provider)(const BtsGroundNavigation*,
                                                                  BtsNavigationProvider**);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_residency)(BtsNavigationStreaming* stream, const BtsNavigationResidencySettings* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_residency_hint)(BtsNavigationStreaming* stream, uint64_t id, const BtsNavigationResidencyHint* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* streaming_invoker_velocity)(BtsNavigationStreaming* stream, uint64_t id, const BtsVec3* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_residency)(BtsSurfaceStreaming* stream, const BtsNavigationResidencySettings* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_residency_hint)(BtsSurfaceStreaming* stream, uint64_t id, const BtsNavigationResidencyHint* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* surface_streaming_invoker_velocity)(BtsSurfaceStreaming* stream, uint64_t id, const BtsVec3* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* congestion_create)(const BtsCongestionSettings* settings, BtsCongestion** output);
    void(BTS_NATIVE_CALL* congestion_destroy)(BtsCongestion* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* congestion_advance)(BtsCongestion* value, uint64_t domain, uint64_t source, uint64_t revision, double seconds);
    BtsNavigationStatus(BTS_NATIVE_CALL* congestion_observe)(BtsCongestion* value, uint64_t id, const BtsAabb* bounds, float pressure);
    BtsNavigationStatus(BTS_NATIVE_CALL* congestion_capture)(const BtsCongestion* value, const BtsNavigationQueryPolicy* base, BtsNavigationQueryPolicy** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* congestion_observations)(const BtsCongestion* value, BtsCongestionObservation* output, uint64_t capacity, uint64_t* count);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_create)(const BtsReservationSettings* settings, BtsReservations** output);
    void(BTS_NATIVE_CALL* reservations_destroy)(BtsReservations* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_advance)(BtsReservations* value, uint64_t revision, double seconds, uint32_t* status);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_release)(BtsReservations* value, uint64_t revision, uint64_t agent, uint32_t* status);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_check)(BtsReservations* value, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* points, uint64_t count, BtsReservationConflict* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_reserve)(BtsReservations* value, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* points, uint64_t count, BtsReservationConflict* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_info)(const BtsReservations* value, BtsReservationInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_schedule)(BtsReservations* value, uint64_t revision, uint64_t agent, float radius, const BtsTimedPoint* points, uint64_t count, BtsTimedPoint* scheduled, uint64_t capacity, uint64_t* scheduled_count, double* delay_seconds, uint64_t* attempts, BtsReservationConflict* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* incremental_create)(const BtsNavigationConnectivityGraph* graph, const BtsIncrementalSettings* settings, BtsNavigationIncremental** output);
    void(BTS_NATIVE_CALL* incremental_destroy)(BtsNavigationIncremental* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* incremental_refresh)(BtsNavigationIncremental* value, uint64_t goal, BtsIncrementalInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* incremental_find)(BtsNavigationIncremental* value, uint64_t start, BtsNavigationCoarseRoute** route, BtsIncrementalInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* incremental_flow)(BtsNavigationIncremental* value, BtsNavigationFlowField** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* incremental_info)(const BtsNavigationIncremental* value, BtsIncrementalInfo* info);
    void(BTS_NATIVE_CALL* flow_destroy)(BtsNavigationFlowField* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* flow_info)(const BtsNavigationFlowField* value, BtsIncrementalInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* flow_copy_entries)(const BtsNavigationFlowField* value, uint64_t first, uint64_t count, BtsFlowEntry* output);

    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_create)(const BtsNavigationConnectivityGraph* graph, const BtsMapfSettings* settings, BtsNavigationMapf** output);
    void(BTS_NATIVE_CALL* mapf_destroy)(BtsNavigationMapf* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_add)(BtsNavigationMapf* value, const BtsMapfAgent* agent);
    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_execute)(BtsNavigationMapf* value, double timeout_seconds);
    void(BTS_NATIVE_CALL* mapf_cancel)(BtsNavigationMapf* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_info)(const BtsNavigationMapf* value, BtsMapfInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_route_info)(const BtsNavigationMapf* value, uint64_t route, BtsMapfRouteInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_copy_points)(const BtsNavigationMapf* value, uint64_t route, uint64_t first, uint64_t count, BtsTimedPoint* output);

    BtsNavigationStatus(BTS_NATIVE_CALL* mapf_copy_steps)(const BtsNavigationMapf* value, uint64_t route, uint64_t first, uint64_t count, BtsMapfStep* output);

    BtsNavigationStatus(BTS_NATIVE_CALL* formation_create)(const BtsFormationSettings* settings, BtsNavigationFormation** output);
    void(BTS_NATIVE_CALL* formation_destroy)(BtsNavigationFormation* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_frame)(BtsNavigationFormation* value, const BtsPluginTransform* frame);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_add)(BtsNavigationFormation* value, const BtsFormationAgent* agent);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_slots)(BtsNavigationFormation* value, const BtsFormationSlot* slots, uint64_t count);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_costs)(BtsNavigationFormation* value, const double* costs, uint64_t count);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_execute)(BtsNavigationFormation* value, double timeout_seconds);
    void(BTS_NATIVE_CALL* formation_cancel)(BtsNavigationFormation* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_info)(const BtsNavigationFormation* value, BtsFormationInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_copy_assignments)(const BtsNavigationFormation* value, uint64_t first, uint64_t count, BtsFormationAssignment* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_set_congestion)(BtsNavigationEngine* engine, const BtsCongestion* congestion);
    /** ABI 1.76: configured observation agents. */
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_agent_create_configured)(
        BtsNavigationEngine*,
        const BtsNavigationAgentProfile*,
        const BtsMovementControllerSettings*,
        const BtsNavigationObservationSettings*,
        BtsNavigationEngineHandle*);
    BtsNavigationStatus(BTS_NATIVE_CALL* congestion_collect)(BtsCongestion*, uint64_t, uint64_t, uint64_t, double, const BtsCongestionObservation*, uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_collect_congestion)(BtsNavigationEngine*, BtsCongestion*, uint64_t, uint64_t, uint64_t, double, float, float);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_reserve_all)(BtsReservations*, uint64_t, const BtsReservationRequest*, uint64_t, BtsReservationConflict*);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_sample)(const BtsReservations*, uint64_t, uint64_t, double, BtsReservationSample*);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_check_step)(const BtsReservations*, uint64_t, uint64_t, float, const BtsTimedPoint*, const BtsTimedPoint*, BtsReservationConflict*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_set_reservation_execution)(BtsNavigationEngine*, const BtsNavigationEngineHandle*, const BtsReservations*, uint64_t, uint64_t, float, const BtsVec3*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_reservation_execution_status)(const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsReservationConflict*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_reservation_trajectory)(
        const BtsNavigationEngine*,
        const BtsNavigationEngineHandle*,
        const BtsMovementState*,
        const BtsMotionScheduleSettings*,
        BtsTimedPoint*,
        uint64_t,
        uint64_t*,
        BtsMovementState*,
        uint64_t*,
        uint32_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_recover_reservations)(BtsNavigationEngine*, BtsReservations*,
        const BtsReservationRecoveryObservation*, uint64_t, const BtsReservationRecoverySettings*,
        BtsReservationRecoverySchedule*, uint64_t, BtsTimedPoint*, uint64_t, BtsReservationRecoveryInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_set_braking)(BtsMovementController*, uint32_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_get_braking)(const BtsMovementController*, uint32_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_replan_reservations)(BtsNavigationEngine*, BtsReservations*,
        const BtsReservationRecoveryObservation*, uint64_t, const BtsReservationRecoverySettings*,
        BtsReservationRecoverySchedule*, uint64_t, BtsTimedPoint*, uint64_t, BtsReservationRecoveryInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate_reservations)(BtsNavigationEngine*, BtsReservations*,
        const BtsReservationRecoveryObservation*, uint64_t, const BtsVec3*, const BtsReservationRecoverySettings*,
        BtsReservationRecoverySchedule*, uint64_t, BtsTimedPoint*, uint64_t, BtsReservationRecoveryInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate_formation)(BtsNavigationEngine*, BtsReservations*,
    const BtsReservationRecoveryObservation*, uint64_t agent_count,
    const BtsPluginTransform*, const BtsFormationSettings*, const BtsFormationSlot*, uint64_t slot_count,
    const BtsReservationRecoverySettings*, BtsFormationInfo*, BtsFormationAssignment*, uint64_t assignment_capacity,
    BtsReservationRecoverySchedule*, uint64_t schedule_capacity, BtsTimedPoint*, uint64_t point_capacity,
    BtsReservationRecoveryInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_set_traffic)(BtsNavigationEngine*, const BtsNavigationEngineHandle*, const BtsTrafficSettings*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_get_traffic)(const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsTrafficInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_layout)(const BtsFormationSettings*,
        const BtsPluginTransform*, uint64_t, float, BtsFormationLayoutInfo*, BtsFormationSlot*, uint64_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_reconsider_reservations)(BtsNavigationEngine*, BtsReservations*,
        const BtsReservationRecoveryObservation*, uint64_t, const BtsTrafficSettings*,
        const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*,
        BtsReservationRecoveryBuffer*, BtsTrafficInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_snapshot)(const BtsMovementController*, BtsMovementController**);
    BtsNavigationStatus(BTS_NATIVE_CALL* movement_set_motion_plan)(BtsMovementController*, const BtsMotionPlan*);
    BtsNavigationStatus(BTS_NATIVE_CALL* motion_model_drive)(const BtsMotionModel*, const BtsMotionDriverSettings*,
        const BtsMotionEnvironment*, const BtsMotionState*, const BtsMotionControl*, const BtsVec3*, float, BtsMotionDriverResult*);
    BtsNavigationStatus(BTS_NATIVE_CALL* driven_step)(const BtsDrivenInput*, float, BtsDrivenMovement*);
    BtsNavigationStatus(BTS_NATIVE_CALL* driven_schedule)(const BtsDrivenInput*, const BtsMotionScheduleSettings*, BtsTimedPoint*, uint64_t, BtsDrivenScheduleInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* driven_reserved_step)(const BtsDrivenInput*, const BtsReservations*, const BtsDrivenReservationBody*, float, BtsReservedDrivenMovement*);
    BtsNavigationStatus(BTS_NATIVE_CALL* driven_recover)(BtsReservations*, const BtsDrivenReservationAgent*, uint64_t, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);
    /* ABI 1.94: model-driven Engine and mixed reservation groups. */
BtsNavigationStatus(BTS_NATIVE_CALL* engine_model_recover_reservations)(BtsNavigationEngine* engine,
                                           BtsReservations* table,
                                           const BtsReservationModelObservation* observations,
                                           uint64_t count,
                                           const BtsReservationRecoverySettings* settings,
                                           BtsReservationRecoverySchedule* schedules,
                                           uint64_t scheduleCapacity,
                                           BtsTimedPoint* points,
                                           uint64_t pointCapacity,
                                           BtsReservationRecoveryInfo* info);
BtsNavigationStatus(BTS_NATIVE_CALL* engine_model_replan_reservations)(BtsNavigationEngine* engine,
                                          BtsReservations* table,
                                          const BtsReservationModelObservation* observations,
                                          uint64_t count,
                                          const BtsReservationRecoverySettings* settings,
                                          BtsReservationRecoverySchedule* schedules,
                                          uint64_t scheduleCapacity,
                                          BtsTimedPoint* points,
                                          uint64_t pointCapacity,
                                          BtsReservationRecoveryInfo* info);
BtsNavigationStatus(BTS_NATIVE_CALL* engine_model_navigate_reservations)(BtsNavigationEngine* engine,
                                            BtsReservations* table,
                                            const BtsReservationModelObservation* observations,
                                            uint64_t count,
                                            const BtsVec3* destinations,
                                            const BtsReservationRecoverySettings* settings,
                                            BtsReservationRecoverySchedule* schedules,
                                            uint64_t scheduleCapacity,
                                            BtsTimedPoint* points,
                                            uint64_t pointCapacity,
                                            BtsReservationRecoveryInfo* info);
BtsNavigationStatus(BTS_NATIVE_CALL* engine_model_navigate_formation)(BtsNavigationEngine* engine,
                                         BtsReservations* table,
                                         const BtsReservationModelObservation* observations,
                                         uint64_t count,
                                         const BtsPluginTransform* frame,
                                         const BtsFormationSettings* formation,
                                         const BtsFormationSlot* slots,
                                         uint64_t slotCount,
                                         const BtsReservationRecoverySettings* recovery,
                                         BtsFormationInfo* placement,
                                         BtsFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         BtsReservationRecoverySchedule* schedules,
                                         uint64_t scheduleCapacity,
                                         BtsTimedPoint* points,
                                         uint64_t pointCapacity,
                                         BtsReservationRecoveryInfo* info);
BtsNavigationStatus(BTS_NATIVE_CALL* engine_model_reconsider_reservations)(BtsNavigationEngine* engine,
                                              BtsReservations* table,
                                              const BtsReservationModelObservation* observations,
                                              uint64_t count,
                                              const BtsTrafficSettings* traffic,
                                              const BtsReservationRecoverySettings* recovery,
                                              BtsReservationRecoveryBuffer* current,
                                              BtsReservationRecoveryBuffer* candidate,
                                              BtsTrafficInfo* info);
BtsNavigationStatus(BTS_NATIVE_CALL* engine_driven_step)(BtsNavigationEngine* engine,
 const BtsNavigationEngineHandle* agent, const BtsDrivenInput* input, float dt,
 BtsNavigationEngineFrame* frame, BtsDrivenMovement* movement);
BtsNavigationStatus(BTS_NATIVE_CALL* engine_driven_schedule)(const BtsNavigationEngine* engine,
 const BtsNavigationEngineHandle* agent, const BtsDrivenInput* input,
 const BtsMotionScheduleSettings* settings, BtsTimedPoint* points, uint64_t capacity,
 BtsDrivenScheduleInfo* output);
    /* ABI 1.95 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* action_trajectory_create)(const BtsMotionPlanActionInfo*, const BtsVec3*, uint64_t, BtsActionTrajectory**, float*);
    void(BTS_NATIVE_CALL* action_trajectory_destroy)(BtsActionTrajectory*);
    BtsNavigationStatus(BTS_NATIVE_CALL* action_trajectory_sample)(const BtsActionTrajectory*, float, BtsMovementState*);
    /* ABI 1.96 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* action_trajectory_custom)(const BtsActionTrajectoryCallbacks*, BtsActionTrajectory**);
    /* ABI 1.97 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* action_trajectory_advance)(
        const BtsActionTrajectory*, float, float, BtsMovementState*, float*);
    BtsNavigationStatus(BTS_NATIVE_CALL* action_trajectory_schedule)(
        const BtsActionTrajectory*,
        float,
        const BtsMotionScheduleSettings*,
        BtsTimedPoint*,
        uint64_t,
        uint64_t*,
        BtsMovementState*,
        uint64_t*,
        uint32_t*);
    /* ABI 1.98 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* action_trajectory_reserved_step)(
        const BtsActionTrajectory*, float, const BtsReservations*, uint64_t, uint64_t,
        float, const BtsVec3*, const BtsMovementState*, float,
        BtsMovementState*, float*, BtsReservationConflict*);
    /* ABI 1.99 tail. */
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_capture_playback)(const BtsNavigationEngine*, const BtsNavigationEngineHandle*, BtsNavigationPlayback**);
    void(BTS_NATIVE_CALL* playback_destroy)(BtsNavigationPlayback*);
    BtsNavigationStatus(BTS_NATIVE_CALL* playback_update)(BtsNavigationPlayback*, const BtsMovementState*, float, BtsNavigationEngineFrame*);
    BtsNavigationStatus(BTS_NATIVE_CALL* playback_status)(const BtsNavigationPlayback*, BtsNavigationEngineFrame*);
    BtsNavigationStatus(BTS_NATIVE_CALL* playback_capture_action)(const BtsNavigationPlayback*, BtsNavigationAction**);
    BtsNavigationStatus(BTS_NATIVE_CALL* playback_complete_action)(BtsNavigationPlayback*, uint64_t, uint64_t, BtsNavigationActionOutcome);
    BtsNavigationStatus(BTS_NATIVE_CALL* playback_motion_plan)(const BtsNavigationPlayback*, BtsMotionPlan**);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_publish_prepared)(BtsReservations*, const BtsPreparedReservation*, uint64_t, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_update_action)(BtsNavigationEngine*,
                                                               const BtsNavigationEngineHandle*,
                                                               uint64_t,
                                                               uint64_t,
                                                               const BtsMovementState*,
                                                               const BtsMovementState*,
                                                               float,
                                                               BtsNavigationEngineFrame*);
    BtsNavigationStatus(BTS_NATIVE_CALL* domain_routes_create)(const BtsIncrementalSettings* settings, uint32_t flow, BtsDomainRoutes** output);
    void(BTS_NATIVE_CALL* domain_routes_destroy)(BtsDomainRoutes* routes);
    BtsNavigationStatus(BTS_NATIVE_CALL* domain_routes_clear)(BtsDomainRoutes* routes);
    BtsNavigationStatus(BTS_NATIVE_CALL* domain_routes_info)(const BtsDomainRoutes* routes, BtsIncrementalInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_set_domain_routes)(BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent, const BtsDomainRoutes* routes);
    BtsNavigationStatus(BTS_NATIVE_CALL* playback_schedule)(const BtsNavigationPlayback*, const BtsMovementState*, const BtsMotionScheduleSettings*, BtsActionPredictionCallback, void*, BtsTimedPoint*, uint64_t, uint64_t*, BtsMovementState*, uint64_t*, uint32_t*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_recover_playback)(BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t, const BtsActionPredictionCallback*, void* const*, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_replan_playback)(BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t, const BtsActionPredictionCallback*, void* const*, const BtsVec3*, const BtsReservationRecoverySettings*, BtsReservationRecoveryBuffer*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_formation_playback)(BtsNavigationEngine* engine, BtsReservations* table,
    const BtsReservationModelObservation* observations, uint64_t count,
    const BtsActionPredictionCallback* predictors, void* const* contexts,
    const BtsPluginTransform* frame, const BtsFormationSettings* formation,
    const BtsFormationSlot* slots, uint64_t slotCount,
    const BtsReservationRecoverySettings* recovery, BtsFormationInfo* placement,
    BtsFormationAssignment* assignments, uint64_t assignmentCapacity,
    BtsReservationRecoveryBuffer* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_traffic_playback)(BtsNavigationEngine* engine, BtsReservations* table,
    const BtsReservationModelObservation* observations, uint64_t count,
    const BtsActionPredictionCallback* predictors, void* const* contexts,
    const BtsTrafficSettings* traffic, const BtsReservationRecoverySettings* recovery,
    BtsReservationRecoveryBuffer* current, BtsReservationRecoveryBuffer* candidate, BtsTrafficInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_compare_prepared)(const BtsReservations*, const BtsPreparedTrafficAgent*, uint64_t,
    const BtsNavigationQueryPolicy*, const BtsTrafficSettings*, const BtsReservationRecoverySettings*,
    BtsReservationRecoveryBuffer*, BtsReservationRecoveryBuffer*, BtsTrafficInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_set_braking)(BtsNavigationEngine*, const BtsNavigationEngineHandle*, uint32_t);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_create)(const BtsNavigationProvider*, const BtsIncrementalSettings*, uint32_t, BtsProviderRoutes**);
    void(BTS_NATIVE_CALL* provider_routes_destroy)(BtsProviderRoutes*);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_find)(BtsProviderRoutes*, const BtsNavigationPathQuery*, BtsNavigationPath**);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_field)(BtsProviderRoutes*, const BtsNavigationPathQuery*, BtsNavigationFlowField**);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_info)(const BtsProviderRoutes*, BtsIncrementalInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_clear)(BtsProviderRoutes*);
    BtsNavigationStatus(BTS_NATIVE_CALL* domain_routes_provider_info)(const BtsDomainRoutes*, uint64_t, BtsIncrementalInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_source)(BtsProviderRoutes*, const BtsNavigationProvider*);
    BtsNavigationStatus(BTS_NATIVE_CALL* provider_routes_copy)(const BtsProviderRoutes*, BtsProviderRoutes**);
    BtsNavigationStatus(BTS_NATIVE_CALL* flow_copy_positions)(const BtsNavigationFlowField*, uint64_t, uint64_t, BtsVec3*);
    BtsNavigationStatus(BTS_NATIVE_CALL* formation_next)(BtsNavigationFormation*);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_build)(const BtsMovingFormationSettings*,
                                                                 const BtsMovingFormationAgent*,
                                                                 uint64_t,
                                                                 const BtsPluginTransform*,
                                                                 uint64_t,
                                                                 BtsReservations*,
                                                                 uint64_t,
                                                                 BtsMovingFormation**);
    void(BTS_NATIVE_CALL* moving_formation_destroy)(BtsMovingFormation*);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_info)(const BtsMovingFormation*,
                                                                BtsMovingFormationInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_copy_frames)(const BtsMovingFormation*,
                                                                       uint64_t first,
                                                                       uint64_t count,
                                                                       BtsMovingFormationFrame*);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_copy_tracks)(const BtsMovingFormation*,
                                                                       uint64_t first,
                                                                       uint64_t count,
                                                                       BtsMovingFormationTrack*);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_copy_points)(
        const BtsMovingFormation*, uint64_t track, uint64_t first, uint64_t count, BtsTimedPoint*);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_preview_cbs)(
        const BtsReservations*,
        const BtsPreparedReservation*,
        uint64_t,
        const BtsReservationRecoverySettings*,
        BtsReservationRecoveryBuffer*);
    BtsNavigationStatus(BTS_NATIVE_CALL* compute_capabilities)(uint32_t, uint32_t, BtsComputeCapabilities*);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_copy_offsets)(const BtsMovingFormation*, uint64_t, uint64_t, BtsVec3*);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_preview_catalog)(const BtsReservations*, const BtsPreparedReservationCatalog*, uint64_t,
    const BtsReservationRecoverySettings*, BtsReservationCatalogBuffer*);
    BtsNavigationStatus(BTS_NATIVE_CALL* reservations_publish_catalog)(BtsReservations*, const BtsPreparedReservationCatalog*, uint64_t,
    const BtsReservationRecoverySettings*, BtsReservationCatalogBuffer*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_replan_catalog)(BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t,
    const BtsReservationRouteCatalogSettings*, const BtsReservationRecoverySettings*,
    BtsReservationCatalogBuffer*, const BtsActionPredictionCallback*, void* const*);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_navigate_catalog)(BtsNavigationEngine*, BtsReservations*, const BtsReservationModelObservation*, uint64_t,
    const BtsVec3*, const BtsReservationRouteCatalogSettings*, const BtsReservationRecoverySettings*,
    BtsReservationCatalogBuffer*, const BtsActionPredictionCallback*, void* const*);
    BtsNavigationStatus(BTS_NATIVE_CALL* cancellation_create)(BtsCancellationToken** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* cancellation_cancel)(BtsCancellationToken* value);
    void(BTS_NATIVE_CALL* cancellation_destroy)(BtsCancellationToken* value);
    BtsNavigationStatus(BTS_NATIVE_CALL* moving_formation_step)(const BtsMovingFormation* value, uint64_t point, const BtsMovementState* const* observations, uint64_t count, BtsReservations* table, uint64_t revision, const BtsExecutionControl* execution, BtsMovingFormationStepInfo* info, BtsMovementState* const* next_states, BtsMovementCommand* const* next_commands);
    BtsNavigationStatus(BTS_NATIVE_CALL* trajectory_sample_span)(const BtsNavigationTrajectory* trajectory, uint64_t span, float parameter, BtsNavigationTrajectorySample* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_prepare_moving_formation)(BtsNavigationEngine* engine, BtsReservations* table, const BtsReservationRecoveryObservation* observations, uint64_t count, const BtsPluginTransform* frames, uint64_t frameCount, const BtsMovingFormationSettings* settings, BtsMovingFormation** output);
    BtsNavigationStatus(BTS_NATIVE_CALL* engine_update_moving_formation)(BtsNavigationEngine* engine, BtsMovingFormation* program, const BtsReservationRecoveryObservation* observations, uint64_t count, const BtsExecutionControl* execution, BtsMovingFormationStepInfo* info, BtsMovementState* const* next_states, BtsMovementCommand* const* next_commands);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_observe_motion)(BtsAvoidanceSystem* value, uint64_t agent, const BtsNavigationAgentProfile* profile, const BtsMovementState* state, const BtsAvoidanceMotionSettings* settings);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_update_motion)(BtsAvoidanceSystem* value, uint64_t agent, const BtsMovementState* state);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_clear_motion)(BtsAvoidanceSystem* value, uint64_t agent);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_last_step)(const BtsAvoidanceSystem* value, BtsAvoidanceStepInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_motion_state)(const BtsAvoidanceSystem* value, uint64_t agent, BtsMovementState* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* traffic_compare_forecasts)(const BtsTrafficForecast* current, const BtsTrafficForecast* candidate, const BtsNavigationQueryPolicy* traffic, const BtsTrafficSettings* settings, const BtsExecutionControl* execution, BtsTrafficInfo* output);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_step_intents)(BtsAvoidanceSystem*, const BtsAvoidanceMotionIntent*, uint64_t, const BtsAvoidanceIntentSettings*, BtsAvoidanceIntentInfo*);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_capture_intents)(BtsAvoidanceSystem* system, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, uint32_t capture_start, uint32_t execution_thread, BtsPreparedAvoidanceIntents** work, BtsAvoidanceIntentInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* prepared_avoidance_intents_execute)(BtsPreparedAvoidanceIntents* work);
    BtsNavigationStatus(BTS_NATIVE_CALL* prepared_avoidance_intents_info)(const BtsPreparedAvoidanceIntents* work, uint32_t* ready, BtsAvoidanceIntentInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* prepared_avoidance_intents_destroy)(BtsPreparedAvoidanceIntents* work);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_retain_prepared_intents)(BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, uint32_t* retained);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_admit_prepared_intents)(BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, uint64_t elapsed, BtsAvoidanceIntentInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_begin_intent_step)(BtsAvoidanceSystem* system, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, uint32_t execution_thread, BtsPreparedAvoidanceIntents** work, BtsAvoidanceIntentInfo* info);
    BtsNavigationStatus(BTS_NATIVE_CALL* avoidance_finish_intent_step)(BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, const BtsAvoidanceMotionIntent* sources, uint64_t count, const BtsAvoidanceIntentSettings* settings, BtsAvoidanceIntentInfo* info);
} BtsNativeApi;

/** Bounded event stream. kind: 1 query, 2 chunk, 3 registry.
 * identity: query/chunk/registration ID. phase: corresponding native enum, zero-based.
 * detail: query PathStatus+1 (0 absent), chunk volume count, or registry kind (zero-based).
 * timestamp_nanoseconds is monotonic process time, never a wall clock.
 * PathStatus: success, partial, noPath, invalidRequest, budgetExceeded, staleVolume,
 * cancelled, timedOut. Registry kind: planner, cost, constraint, heuristic, provider. */
typedef uint32_t BtsNavigationEventKind;
enum {
    BTS_EVENT_QUERY = 1,
    BTS_EVENT_CHUNK = 2,
    BTS_EVENT_REGISTRY = 3
};
enum {
    BTS_QUERY_EVENT_SUBMITTED = 0,
    BTS_QUERY_EVENT_STARTED = 1,
    BTS_QUERY_EVENT_FINISHED = 2,
    BTS_QUERY_EVENT_REJECTED = 3
};
enum {
    BTS_CHUNK_EVENT_REGISTERED = 0,
    BTS_CHUNK_EVENT_UNREGISTERED = 1,
    BTS_CHUNK_EVENT_LOADED = 2,
    BTS_CHUNK_EVENT_UNLOADED = 3,
    BTS_CHUNK_EVENT_LOAD_FAILED = 4
};
enum {
    BTS_REGISTRY_EVENT_REGISTERED = 0,
    BTS_REGISTRY_EVENT_UNREGISTERED = 1,
    BTS_REGISTRY_EVENT_CLEARED = 2
};
enum {
    BTS_EVENT_REGISTRY_PLANNER = 0,
    BTS_EVENT_REGISTRY_COST = 1,
    BTS_EVENT_REGISTRY_CONSTRAINT = 2,
    BTS_EVENT_REGISTRY_HEURISTIC = 3,
    BTS_EVENT_REGISTRY_PROVIDER = 4
};
enum {
    BTS_EVENT_OUTCOME_ABSENT = 0,
    BTS_EVENT_OUTCOME_SUCCESS = 1,
    BTS_EVENT_OUTCOME_PARTIAL = 2,
    BTS_EVENT_OUTCOME_NO_PATH = 3,
    BTS_EVENT_OUTCOME_INVALID_REQUEST = 4,
    BTS_EVENT_OUTCOME_BUDGET_EXCEEDED = 5,
    BTS_EVENT_OUTCOME_STALE_VOLUME = 6,
    BTS_EVENT_OUTCOME_CANCELLED = 7,
    BTS_EVENT_OUTCOME_TIMED_OUT = 8
};
typedef struct BtsNavigationEvent {
    uint64_t sequence, timestamp_nanoseconds, identity;
    uint32_t kind, phase;
    uint64_t detail;
} BtsNavigationEvent;
typedef struct BtsNavigationEventStats {
    uint32_t struct_size, struct_version;
    uint64_t buffered, published, dropped;
} BtsNavigationEventStats;
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_events_create(uint64_t capacity, BtsNavigationEventStream**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_events_destroy(BtsNavigationEventStream*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_events_drain(
    BtsNavigationEventStream*, BtsNavigationEvent*, uint64_t capacity, uint64_t* count);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_events_get_stats(const BtsNavigationEventStream*, BtsNavigationEventStats*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_planner_registry_create_with_events(const BtsNavigationEventStream*,
                                                   BtsNavigationPlannerRegistry**);

/** ABI 1.45: compile once and retain the planner, policy and observer owners.
 * start/goal in settings are ignored after validation; execution supplies new endpoints.
 * Compilation does not snapshot a world. Each execution queries its supplied Volume. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_pipeline_create(
    const BtsNavigationPlanner*, const BtsNavigationPathQuery*, BtsNavigationQueryPipeline**);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_navigation_pipeline_destroy(BtsNavigationQueryPipeline*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_pipeline_find_path(const BtsNavigationQueryPipeline*,
                                  const BtsNavigationVolume*,
                                  const BtsVec3* start,
                                  const BtsVec3* goal,
                                  BtsNavigationPath**);

/** Returns a zeroed, correctly sized function table request. */
static inline BtsNativeApi
bts_native_api_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    BtsNativeApi api{};
    api.struct_size = static_cast<uint32_t>(sizeof(BtsNativeApi));
#else
    BtsNativeApi api = {0};
    api.struct_size = (uint32_t)sizeof(BtsNativeApi);
#endif
    api.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
    return api;
}

#define BTS_NATIVE_API_INIT bts_native_api_init()

/** Resolves the function table for @p requested_abi_major into initialized @p output_api. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_trajectory_create_custom(const BtsNavigationPath*, const BtsNavigationVolume*, const BtsNavigationTrajectorySettings*, const BtsSmoothingSettings*, const BtsSmoothingStrategy*, BtsNavigationTrajectory**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_movement_controller_set_trajectory_custom(BtsMovementController*, const BtsNavigationPath*, const BtsNavigationVolume*, const BtsNavigationTrajectorySettings*, const BtsSmoothingSettings*, const BtsSmoothingStrategy*);

/** ABI 1.30: standalone fitting with the same smoothing policy as Engine agents. */
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_trajectory_create_configured(const BtsNavigationPath*,
                                            const BtsNavigationVolume*,
                                            const BtsNavigationTrajectorySettings*,
                                            const BtsSmoothingSettings*,
                                            BtsNavigationTrajectory**);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_movement_controller_set_trajectory_configured(BtsMovementController*,
                                                  const BtsNavigationPath*,
                                                  const BtsNavigationVolume*,
                                                  const BtsNavigationTrajectorySettings*,
                                                  const BtsSmoothingSettings*);

BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_api(uint32_t requested_abi_major,
                                                                      BtsNativeApi* output_api);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_steering_evaluate(const BtsSteeringObservation*, const BtsSteeringIntent*, BtsVec3*);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_orca_create(const BtsOrcaSettings* settings,
                                                                   BtsAvoidanceSystem** output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_context_steering_create(
    const BtsContextSteeringSettings* settings, BtsAvoidanceSystem** output);
BTS_NATIVE_API void BTS_NATIVE_CALL bts_avoidance_destroy(BtsAvoidanceSystem* system);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_orca_add_agent(BtsAvoidanceSystem* system,
                   const BtsVec3* position,
                   const BtsOrcaAgentSettings* settings,
                   uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_add_agent(BtsAvoidanceSystem* system,
                               const BtsVec3* position,
                               const BtsContextAgentSettings* settings,
                               uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_add_obstacle(BtsAvoidanceSystem* system,
                                  const BtsVec3* position,
                                  const BtsAvoidanceShape* shape,
                                  const BtsVec3* velocity,
                                  uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_remove_agent(BtsAvoidanceSystem* system, uint64_t agent);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_get_agent_count(BtsAvoidanceSystem* system, uint64_t* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_set_position(BtsAvoidanceSystem* system, uint64_t agent, const BtsVec3* position);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_preferred_velocity(
    BtsAvoidanceSystem* system, uint64_t agent, const BtsVec3* velocity);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_context_steering_set_velocity(
    BtsAvoidanceSystem* system, uint64_t agent, const BtsVec3* velocity);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_set_shape(BtsAvoidanceSystem* system, uint64_t agent, const BtsAvoidanceShape* shape);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_get_agent_state(
    BtsAvoidanceSystem* system, uint64_t agent, BtsAvoidanceAgentState* output);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_step(
    BtsAvoidanceSystem* system, const BtsNavigationVolume* volume, float boundary_padding);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_set_pair(BtsAvoidanceSystem* system,
                              uint64_t observer,
                              uint64_t neighbour,
                              const BtsContextPairParameters* parameters);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_clear_pair(BtsAvoidanceSystem* system, uint64_t observer, uint64_t neighbour);
BTS_NATIVE_API BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_set_intent(BtsAvoidanceSystem* system,
                         uint64_t agent,
                         const BtsSteeringIntent* intent,
                         const BtsVec3* forward);

/** @} */

#ifdef __cplusplus
}
#endif
