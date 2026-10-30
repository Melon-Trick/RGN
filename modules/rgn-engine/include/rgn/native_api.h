#pragma once

/**
 * @file
 * @brief Stable C ABI for native consumers and foreign-function interfaces.
 *
 * Callers initialize every extensible structure with its `RGN_*_INIT` macro before each call.
 * Opaque handles are owned by the caller and must be released with the matching destroy function
 * from the same loaded library instance. Output handles remain null on failure. No C++ exception
 * crosses this boundary and detailed thread-local failures are available through
 * rgn_native_get_last_error(). See `docs/api_stability.md` for versioning and threading rules.
 *
 * @defgroup native_c_api Native C API
 * @brief Versioned ABI used by Java FFM, JavaScript FFI and other language bindings.
 * @{
 */

#include <rgn/configuration_defaults.h>
#include <rgn/navigation/foundation/navigation_identity_values.h> // IWYU pragma: export

#include <float.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(_WIN32)
    #define RGN_NATIVE_CALL __cdecl
    #if defined(RGN_NATIVE_SHARED)
        #if defined(RGN_NATIVE_BUILDING_LIBRARY)
            #define RGN_NATIVE_API __declspec(dllexport)
        #else
            #define RGN_NATIVE_API __declspec(dllimport)
        #endif
    #else
        #define RGN_NATIVE_API
    #endif
    #define RGN_NATIVE_DEPRECATED(message) __declspec(deprecated(message))
#else
    #define RGN_NATIVE_CALL
    #if defined(RGN_NATIVE_SHARED)
        #define RGN_NATIVE_API __attribute__((visibility("default")))
    #else
        #define RGN_NATIVE_API
    #endif
    #define RGN_NATIVE_DEPRECATED(message) __attribute__((deprecated(message)))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RgnNavigationVolume RgnNavigationVolume;
typedef struct RgnNavigationPath RgnNavigationPath;
typedef struct RgnNavigationCorridor RgnNavigationCorridor;
typedef struct RgnNavigationWorld RgnNavigationWorld;
typedef struct RgnNavigationSnapshot RgnNavigationSnapshot;
typedef struct RgnNavigationScheduler RgnNavigationScheduler;
typedef struct RgnNavigationQuery RgnNavigationQuery;
typedef struct RgnNavigationTrajectory RgnNavigationTrajectory;
typedef struct RgnMovementController RgnMovementController;
typedef struct RgnPreparedMovement RgnPreparedMovement;
typedef struct RgnMovementContinuation RgnMovementContinuation;
struct RgnExecutionControl;
typedef struct RgnGroundNavigation RgnGroundNavigation;
typedef struct RgnGroundDebugSnapshot RgnGroundDebugSnapshot;
typedef struct RgnNavigationEngine RgnNavigationEngine;
typedef struct RgnNavigationEngineRequest RgnNavigationEngineRequest;
typedef struct RgnMotionPlan RgnMotionPlan;

typedef int32_t RgnNavigationStatus;
enum {
    RGN_NAVIGATION_SUCCESS = 0,
    RGN_NAVIGATION_INVALID_ARGUMENT = 1,
    RGN_NAVIGATION_BUILD_FAILED = 2,
    RGN_NAVIGATION_NO_PATH = 3,
    RGN_NAVIGATION_OUT_OF_MEMORY = 4,
    RGN_NAVIGATION_INTERNAL_ERROR = 5,
    RGN_NAVIGATION_NOT_READY = 6,
    RGN_NAVIGATION_CANCELLED = 7,
    RGN_NAVIGATION_TIMED_OUT = 8,
    RGN_NAVIGATION_BUDGET_EXCEEDED = 9,
    RGN_NAVIGATION_INCOMPATIBLE_ABI = 10,
    RGN_NAVIGATION_NOT_SUPPORTED = 11
};

enum {
    RGN_PRODUCT_VERSION_MAJOR = 0,
    RGN_PRODUCT_VERSION_MINOR = 2,
    RGN_PRODUCT_VERSION_PATCH = 0,
    RGN_NATIVE_ABI_VERSION_MAJOR = 1,
    RGN_NATIVE_ABI_VERSION_MINOR = 141,
    RGN_NATIVE_ABI_VERSION_PATCH = 0,
    RGN_NATIVE_API_VERSION_MAJOR = RGN_NATIVE_ABI_VERSION_MAJOR,
    RGN_NATIVE_API_VERSION_MINOR = RGN_NATIVE_ABI_VERSION_MINOR,
    RGN_NATIVE_API_VERSION_PATCH = RGN_NATIVE_ABI_VERSION_PATCH,
    RGN_NATIVE_STRUCT_VERSION_1 = 1,
    RGN_NATIVE_STRUCT_VERSION_2 = 2,
    RGN_NATIVE_STRUCT_VERSION_3 = 3
};

typedef uint64_t RgnNativeCapabilityFlags;
enum {
    RGN_NATIVE_CAPABILITY_VOLUME_QUERY = UINT64_C(1) << 0U,
    RGN_NATIVE_CAPABILITY_CLEARANCE = UINT64_C(1) << 1U,
    RGN_NATIVE_CAPABILITY_KINEMATIC_QUERY = UINT64_C(1) << 2U,
    RGN_NATIVE_CAPABILITY_SNAPSHOTS = UINT64_C(1) << 3U,
    RGN_NATIVE_CAPABILITY_ASYNC_QUERIES = UINT64_C(1) << 4U,
    RGN_NATIVE_CAPABILITY_TRAJECTORIES = UINT64_C(1) << 5U,
    RGN_NATIVE_CAPABILITY_MOVEMENT = UINT64_C(1) << 6U,
    RGN_NATIVE_CAPABILITY_DIAGNOSTICS = UINT64_C(1) << 7U,
    RGN_NATIVE_CAPABILITY_VERSIONED_DISPATCH = UINT64_C(1) << 8U,
    RGN_NATIVE_CAPABILITY_GROUND_NAVIGATION = UINT64_C(1) << 9U,
    RGN_NATIVE_CAPABILITY_GROUND_DEBUG = UINT64_C(1) << 10U,
    RGN_NATIVE_CAPABILITY_ENGINE = UINT64_C(1) << 11U,
    RGN_NATIVE_CAPABILITY_GROUND_STREAMING = UINT64_C(1) << 12U,
    RGN_NATIVE_CAPABILITY_AVOIDANCE = UINT64_C(1) << 13U
};

typedef struct RgnStructureHeader {
    uint32_t struct_size;
    uint32_t struct_version;
} RgnStructureHeader;

typedef struct RgnVec3 {
    float x;
    float y;
    float z;
} RgnVec3;

/** Shared application/plugin motion values. Existing plugin layouts remain unchanged. */
typedef struct RgnPluginTransform {
    RgnVec3 translation;
    RgnVec3 forward;
    RgnVec3 up;
} RgnPluginTransform;

typedef struct RgnPluginMotionState {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginTransform transform;
    RgnVec3 linear_velocity;
    RgnVec3 angular_velocity;
    float engine_speed_radians;
    int32_t gear;
} RgnPluginMotionState;

typedef struct RgnPluginMotionControl {
    uint32_t struct_size;
    uint32_t struct_version;
    float throttle;
    float brake;
    float steering;
    float pitch;
    float yaw;
    float roll;
    float lift;
} RgnPluginMotionControl;

typedef struct RgnPluginMotionEnvironment {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 gravity;
    RgnVec3 surface_normal;
    float surface_friction;
    float fluid_density;
    uint32_t grounded;
} RgnPluginMotionEnvironment;

typedef struct RgnPluginMotionStep {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPluginMotionState state;
    RgnVec3 linear_acceleration;
    RgnVec3 angular_acceleration;
    float traction_usage;
    float rollover_risk;
    uint32_t stalled;
} RgnPluginMotionStep;

typedef RgnPluginTransform RgnMotionTransform;
typedef RgnPluginMotionState RgnMotionState;
typedef RgnPluginMotionControl RgnMotionControl;
typedef RgnPluginMotionEnvironment RgnMotionEnvironment;
typedef RgnPluginMotionStep RgnMotionStep;
typedef struct RgnMotionModel RgnMotionModel;
typedef struct RgnMotionModelRegistry RgnMotionModelRegistry;
typedef int32_t(RGN_NATIVE_CALL* RgnMotionStepFunction)(void*,
                                                        const RgnMotionState*,
                                                        const RgnMotionControl*,
                                                        const RgnMotionEnvironment*,
                                                        float,
                                                        RgnMotionStep*);
/** Thread-safe callback and paired lifetime hooks. Name and descriptor are copied on creation.
 * Inputs/output are borrowed for this invocation; SUCCESS requires a finite valid output.
 * Return a nonzero status on failure; never throw through C. Hooks are required for user_data. */
typedef struct RgnMotionModelSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    const char* name;
    size_t name_size;
    void* user_data;
    RgnMotionStepFunction step;
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnMotionModelSettings;
typedef struct RgnGroundVehicleMotionSettings {
    uint32_t struct_size;
    uint32_t struct_version;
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
    const float* gear_ratios;
    size_t gear_count;
} RgnGroundVehicleMotionSettings;
typedef struct RgnSixDofMotionSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float mass;
    RgnVec3 inertia;
    float maximum_thrust;
    float maximum_lift;
    float wing_area;
    float lift_coefficient;
    float drag_coefficient;
    RgnVec3 maximum_control_torque;
    float stall_speed;
    float gravity_scale;
} RgnSixDofMotionSettings;
/** Null built-in settings select native defaults. Custom models are stateless retained objects.
 * Registry removal leaves resolved handles usable. No integration is performed by registration.
 * Step validates inputs and publishes output only on SUCCESS; caller initializes its header. */
/** ABI 1.92: bounded stateless actuator fitting. No contact or reservation certificate. */
typedef struct RgnMotionDriverSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float horizon;
    int32_t prediction_steps;
    int32_t sweeps;
    double orientation_weight;
    double angular_velocity_weight;
} RgnMotionDriverSettings;
#define RGN_MOTION_DRIVER_SETTINGS_INIT                                                            \
    {sizeof(RgnMotionDriverSettings),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_MOTION_DRIVER_HORIZON,                                                             \
     RGN_CONFIG_MOTION_DRIVER_PREDICTION_STEPS,                                                    \
     RGN_CONFIG_MOTION_DRIVER_SWEEPS,                                                              \
     RGN_CONFIG_MOTION_DRIVER_ORIENTATION_WEIGHT,                                                  \
     RGN_CONFIG_MOTION_DRIVER_ANGULAR_VELOCITY_WEIGHT}
typedef struct RgnMotionDriverResult {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnMotionStep motion;
    RgnMotionControl control;
    uint64_t model_steps;
} RgnMotionDriverResult;
static inline RgnMotionDriverResult
rgn_motion_driver_result_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnMotionDriverResult result{};
#else
    RgnMotionDriverResult result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    return result;
}
#define RGN_MOTION_DRIVER_RESULT_INIT rgn_motion_driver_result_init()
/** Settings may be null for defaults. Output is unchanged on failure. Models must be stateless. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_drive(const RgnMotionModel*,
                       const RgnMotionDriverSettings*,
                       const RgnMotionEnvironment*,
                       const RgnMotionState*,
                       const RgnMotionControl*,
                       const RgnVec3*,
                       float,
                       RgnMotionDriverResult*);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_ground_vehicle(const RgnGroundVehicleMotionSettings*, RgnMotionModel**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_six_dof(const RgnSixDofMotionSettings*, RgnMotionModel**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_custom(const RgnMotionModelSettings*, RgnMotionModel**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_motion_model_destroy(RgnMotionModel*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_step(const RgnMotionModel*,
                      const RgnMotionState*,
                      const RgnMotionControl*,
                      const RgnMotionEnvironment*,
                      float,
                      RgnMotionStep*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_create(RgnMotionModelRegistry**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_motion_model_registry_destroy(RgnMotionModelRegistry*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_register(RgnMotionModelRegistry*, uint64_t, const RgnMotionModel*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_unregister(RgnMotionModelRegistry*, uint64_t);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_resolve(const RgnMotionModelRegistry*, uint64_t, RgnMotionModel**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_copy_ids(const RgnMotionModelRegistry*, uint64_t*, size_t, size_t*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_model_registry_clear(RgnMotionModelRegistry*);

/** Copies UTF-8 name bytes (no terminator); null/zero queries required length. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_model_copy_name(const RgnMotionModel*,
                                                                              char*,
                                                                              size_t,
                                                                              size_t*);

/** ABI 1.31: collision-independent local intent, composed with a host's avoidance solver. */
enum {
    RGN_STEERING_STOP = 0,
    RGN_STEERING_SEEK = 1,
    RGN_STEERING_ARRIVE = 2,
    RGN_STEERING_FLEE = 3,
    RGN_STEERING_PURSUE = 4,
    RGN_STEERING_EVADE = 5,
    RGN_STEERING_ORBIT = 6,
    RGN_STEERING_MATCH_VELOCITY = 7
};
/** ABI 1.32: native avoidance. Calls on a system must be serialized by its owner.
 * ORCA accepts a null volume for free-space stepping. ContextSteering requires a volume;
 * its wall padding belongs to its settings, so per-step boundary_padding must be zero.
 * Context-only calls reject ORCA handles with NOT_SUPPORTED. Disabled modules retain
 * all entry points and return NOT_SUPPORTED. Agent identifiers are local to their system.
 * Shape types: sphere=0, capsule=1, oriented box=2. Capsule half_height excludes endcaps.
 * Null creation/add-agent settings select the corresponding native defaults.
 */
typedef struct RgnAvoidanceSystem RgnAvoidanceSystem;
enum {
    RGN_AVOIDANCE_SPHERE = 0,
    RGN_AVOIDANCE_CAPSULE = 1,
    RGN_AVOIDANCE_ORIENTED_BOX = 2
};
typedef struct RgnAvoidanceShape {
    uint32_t struct_size, struct_version;
    uint32_t type;
    float radius;
    float half_height;
    RgnVec3 half_extents;
    RgnVec3 forward;
    RgnVec3 up;
} RgnAvoidanceShape;
#define RGN_AVOIDANCE_SHAPE_INIT                                                                   \
    {sizeof(RgnAvoidanceShape),                                                                    \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_AVOIDANCE_SPHERE,                                                                         \
     RGN_CONFIG_AVOIDANCE_ORCA_AGENT_RADIUS,                                                       \
     0.0F,                                                                                         \
     {0.0F, 0.0F, 0.0F},                                                                           \
     {1.0F, 0.0F, 0.0F},                                                                           \
     {0.0F, 0.0F, 1.0F}}
typedef struct RgnOrcaSettings {
    uint32_t struct_size, struct_version;
    float time_step;
    float neighbour_distance;
    uint64_t maximum_neighbours;
    float time_horizon;
    float default_radius;
    float default_maximum_speed;
} RgnOrcaSettings;
#define RGN_ORCA_SETTINGS_INIT                                                                     \
    {sizeof(RgnOrcaSettings),                                                                      \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_AVOIDANCE_ORCA_TIME_STEP,                                                          \
     RGN_CONFIG_AVOIDANCE_ORCA_NEIGHBOUR_DISTANCE,                                                 \
     RGN_CONFIG_AVOIDANCE_ORCA_MAXIMUM_NEIGHBOURS,                                                 \
     RGN_CONFIG_AVOIDANCE_ORCA_TIME_HORIZON,                                                       \
     RGN_CONFIG_AVOIDANCE_ORCA_DEFAULT_RADIUS,                                                     \
     RGN_CONFIG_AVOIDANCE_ORCA_DEFAULT_MAXIMUM_SPEED}
typedef struct RgnOrcaAgentSettings {
    uint32_t struct_size, struct_version;
    RgnAvoidanceShape shape;
    float neighbour_distance;
    float time_horizon;
    float maximum_speed;
    RgnVec3 velocity;
    uint64_t maximum_neighbours;
    /** Zero allows 3D avoidance. Otherwise retain the preferred velocity along this normal. */
    RgnVec3 velocity_plane_normal;
} RgnOrcaAgentSettings;
#define RGN_ORCA_AGENT_SETTINGS_INIT                                                               \
    {sizeof(RgnOrcaAgentSettings),                                                                 \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_AVOIDANCE_SHAPE_INIT,                                                                     \
     RGN_CONFIG_AVOIDANCE_ORCA_AGENT_NEIGHBOUR_DISTANCE,                                           \
     RGN_CONFIG_AVOIDANCE_ORCA_AGENT_TIME_HORIZON,                                                 \
     RGN_CONFIG_AVOIDANCE_ORCA_AGENT_MAXIMUM_SPEED,                                                \
     {0.0F, 0.0F, 0.0F},                                                                           \
     RGN_CONFIG_AVOIDANCE_ORCA_AGENT_MAXIMUM_NEIGHBOURS,                                           \
     {0.0F, 0.0F, 0.0F}}
typedef struct RgnContextPairParameters {
    uint32_t struct_size, struct_version;
    float avoidance_weight;
    float repulsion_weight;
    float cohesion_weight;
    float repulsion_distance;
    float cohesion_distance;
    uint32_t ignore;
} RgnContextPairParameters;
#define RGN_CONTEXT_PAIR_PARAMETERS_INIT                                                           \
    {sizeof(RgnContextPairParameters),                                                             \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_AVOIDANCE_PAIR_AVOIDANCE_WEIGHT,                                                   \
     RGN_CONFIG_AVOIDANCE_PAIR_REPULSION_WEIGHT,                                                   \
     RGN_CONFIG_AVOIDANCE_PAIR_COHESION_WEIGHT,                                                    \
     RGN_CONFIG_AVOIDANCE_PAIR_REPULSION_DISTANCE,                                                 \
     RGN_CONFIG_AVOIDANCE_PAIR_COHESION_DISTANCE,                                                  \
     0}
typedef struct RgnContextSteeringSettings {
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
    RgnContextPairParameters default_pair;
} RgnContextSteeringSettings;
#define RGN_CONTEXT_STEERING_SETTINGS_INIT                                                         \
    {sizeof(RgnContextSteeringSettings),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_AVOIDANCE_CONTEXT_TIME_STEP,                                                       \
     RGN_CONFIG_AVOIDANCE_CONTEXT_PREDICTION_TIME,                                                 \
     RGN_CONFIG_AVOIDANCE_CONTEXT_WALL_PADDING,                                                    \
     RGN_CONFIG_AVOIDANCE_CONTEXT_PATH_WEIGHT,                                                     \
     RGN_CONFIG_AVOIDANCE_CONTEXT_VELOCITY_CONTINUITY_WEIGHT,                                      \
     RGN_CONFIG_AVOIDANCE_CONTEXT_STUCK_SPEED_THRESHOLD,                                           \
     RGN_CONFIG_AVOIDANCE_CONTEXT_STUCK_DURATION,                                                  \
     RGN_CONFIG_AVOIDANCE_CONTEXT_RECOVERY_DURATION,                                               \
     RGN_CONFIG_AVOIDANCE_CONTEXT_MAXIMUM_NEIGHBOURS,                                              \
     RGN_CONTEXT_PAIR_PARAMETERS_INIT}
typedef struct RgnContextAgentSettings {
    uint32_t struct_size, struct_version;
    RgnAvoidanceShape shape;
    float maximum_speed;
    float maximum_acceleration;
    float priority;
    uint32_t externally_controlled;
    uint64_t group;
} RgnContextAgentSettings;
#define RGN_CONTEXT_AGENT_SETTINGS_INIT                                                            \
    {sizeof(RgnContextAgentSettings),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_AVOIDANCE_SHAPE_INIT,                                                                     \
     RGN_CONFIG_AVOIDANCE_CONTEXT_AGENT_MAXIMUM_SPEED,                                             \
     RGN_CONFIG_AVOIDANCE_CONTEXT_AGENT_MAXIMUM_ACCELERATION,                                      \
     RGN_CONFIG_AVOIDANCE_CONTEXT_AGENT_PRIORITY,                                                  \
     0,                                                                                            \
     0}
typedef struct RgnAvoidanceAgentState {
    uint32_t struct_size, struct_version;
    RgnVec3 position;
    RgnVec3 velocity;
    RgnVec3 preferred_velocity;
    float stuck_time;
    uint32_t recovering;
} RgnAvoidanceAgentState;
#define RGN_AVOIDANCE_AGENT_STATE_INIT                                                             \
    {sizeof(RgnAvoidanceAgentState),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0.0F, 0.0F, 0.0F},                                                                           \
     {0.0F, 0.0F, 0.0F},                                                                           \
     {0.0F, 0.0F, 0.0F},                                                                           \
     0.0F,                                                                                         \
     0}

typedef struct RgnSteeringIntent {
    uint32_t struct_size, struct_version, mode;
    RgnVec3 target, target_velocity, up;
    float maximum_speed, stopping_distance, slowing_distance, safe_distance;
    float prediction_seconds, orbit_radius, response_seconds;
    uint32_t clockwise;
} RgnSteeringIntent;
typedef struct RgnSteeringObservation {
    uint32_t struct_size, struct_version;
    RgnVec3 position, velocity, forward;
} RgnSteeringObservation;
#define RGN_STEERING_INTENT_INIT                                                                   \
    {sizeof(RgnSteeringIntent),                                                                    \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_STEERING_ARRIVE,                                                                          \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 1},                                                                                    \
     RGN_CONFIG_STEERING_INTENT_MAXIMUM_SPEED,                                                     \
     RGN_CONFIG_STEERING_INTENT_STOPPING_DISTANCE,                                                 \
     RGN_CONFIG_STEERING_INTENT_SLOWING_DISTANCE,                                                  \
     RGN_CONFIG_STEERING_INTENT_SAFE_DISTANCE,                                                     \
     RGN_CONFIG_STEERING_INTENT_PREDICTION_SECONDS,                                                \
     RGN_CONFIG_STEERING_INTENT_ORBIT_RADIUS,                                                      \
     RGN_CONFIG_STEERING_INTENT_RESPONSE_SECONDS,                                                  \
     0}
#define RGN_STEERING_OBSERVATION_INIT                                                              \
    {sizeof(RgnSteeringObservation), RGN_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, {1, 0, 0}}

typedef struct RgnInt3 {
    int32_t x;
    int32_t y;
    int32_t z;
} RgnInt3;

typedef struct RgnAabb {
    RgnVec3 min;
    RgnVec3 max;
} RgnAabb;

typedef struct RgnTriangle {
    RgnVec3 a;
    RgnVec3 b;
    RgnVec3 c;
} RgnTriangle;

typedef struct RgnPathPoint {
    RgnVec3 position;
    RgnVec3 direction;
    RgnVec3 facing_direction;
    float clearance;
    float recommended_speed;
} RgnPathPoint;

typedef struct RgnNativeVersionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t api_patch;
    RgnNativeCapabilityFlags capabilities;
    uint32_t product_major;
    uint32_t product_minor;
    uint32_t product_patch;
} RgnNativeVersionInfo;

typedef struct RgnErrorInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationStatus status;
    char message[256];
} RgnErrorInfo;

typedef struct RgnNavigationVolumeCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnAabb bounds;
    float voxel_size;
    uint64_t maximum_voxels;
    uint64_t maximum_distance_field_voxels;
    float maximum_propagated_distance;
    /** Former tail padding; checked only when the appended field is present. */
    uint32_t reserved;
    /** ABI 1.54, beyond the complete 64-byte legacy layout. */
    float obstacle_padding;
} RgnNavigationVolumeCreateInfo;

typedef uint32_t RgnNavigationSearchAlgorithm;
enum {
    RGN_NAVIGATION_SEARCH_A_STAR = 1,
    RGN_NAVIGATION_SEARCH_THETA_STAR = 2,
    RGN_NAVIGATION_SEARCH_LAZY_THETA_STAR = 3,
    RGN_NAVIGATION_SEARCH_KINEMATIC_A_STAR = 4,
    RGN_NAVIGATION_SEARCH_DIJKSTRA = 5
};

typedef uint32_t RgnNavigationHeuristic;
enum {
    RGN_NAVIGATION_HEURISTIC_EUCLIDEAN = 1,
    RGN_NAVIGATION_HEURISTIC_MANHATTAN = 2
};

typedef struct RgnNavigationAgentProfile {
    uint32_t struct_size;
    uint32_t struct_version;
    /** Per-agent permissions: include RGN_NAVIGATION_DOMAIN_VOLUME for flight.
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
} RgnNavigationAgentProfile;

typedef struct RgnNavigationQueryPolicy RgnNavigationQueryPolicy;
typedef struct RgnQueryPolicyContext {
    uint32_t struct_size, struct_version;
    uint64_t domain, source, revision, reference_frame, frame_revision;
    RgnVec3 from, to;
    uint64_t from_reference, to_reference;
    uint32_t operation;
    float default_value;
} RgnQueryPolicyContext;
enum {
    RGN_QUERY_POLICY_FILTER = 0,
    RGN_QUERY_POLICY_TRAVERSAL_COST = 1,
    RGN_QUERY_POLICY_HEURISTIC = 2
};
/** Immutable callbacks. No exceptions may cross this boundary. Positions are in the caller's
 * spatial frame. Filter returns 0/1; cost and heuristic return finite nonnegative values.
 * Do not mutate or reenter the queried provider. A failed callback invalidates the whole query.
 * Retain/release are paired; required for nonnull user_data. Native queued queries retain the
 * callback owner independently of the public handle. The context argument is borrowed per call.
 */
typedef struct RgnQueryPolicySettings {
    uint32_t struct_size, struct_version, operations, reserved;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* evaluate)(void*, const RgnQueryPolicyContext*, float*);
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnQueryPolicySettings;
#define RGN_QUERY_POLICY_SETTINGS_INIT                                                             \
    {sizeof(RgnQueryPolicySettings), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, NULL, NULL, NULL, NULL}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_policy_create(
    const RgnQueryPolicySettings* settings, RgnNavigationQueryPolicy** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_query_policy_destroy(RgnNavigationQueryPolicy* policy);

/** Retained, thread-safe observation. Callbacks must not throw or mutate the queried world.
 * Telemetry does not affect path validity; callback failures are the host's responsibility. */
typedef struct RgnNavigationQueryObserver RgnNavigationQueryObserver;
typedef struct RgnNavigationEventStream RgnNavigationEventStream;
typedef struct RgnNavigationEvent RgnNavigationEvent;
typedef struct RgnNavigationEventStats RgnNavigationEventStats;
typedef struct RgnNavigationQueryPipeline RgnNavigationQueryPipeline;
typedef struct RgnQueryObserverSettings {
    uint32_t struct_size, struct_version;
    void* user_data;
    void(RGN_NATIVE_CALL* expanded)(void*, uint64_t volume, RgnInt3 coordinate, float cost);
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnQueryObserverSettings;
#define RGN_QUERY_OBSERVER_SETTINGS_INIT                                                           \
    {sizeof(RgnQueryObserverSettings), RGN_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_observer_create(const RgnQueryObserverSettings*, RgnNavigationQueryObserver**);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_query_observer_destroy(RgnNavigationQueryObserver*);

typedef struct RgnNavigationPathQuery {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 start;
    RgnVec3 goal;
    float agent_radius;
    RgnNavigationSearchAlgorithm algorithm;
    uint64_t maximum_expanded_nodes;
    float preferred_clearance;
    float clearance_weight;
    float maximum_inter_volume_gap;
    uint32_t allow_partial;
    uint32_t smoothing_subdivisions;
    RgnVec3 initial_direction;
    float minimum_turning_radius;
    float maximum_turn_radians_per_step;
    float maximum_pitch_radians;
    uint32_t allow_reverse;
    RgnNavigationHeuristic heuristic;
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
    RgnVec3 goal_direction;
    float goal_direction_tolerance_radians;
    /** Zero keeps legacy capture behavior; positive values request bounded selected-cell topology.
     */
    uint64_t maximum_corridor_cells;
    const RgnNavigationQueryPolicy* custom_policy;
} RgnNavigationPathQuery;

/** ABI 1.47 optional traversal costs, shared by direct and queued requests. */
typedef struct RgnNavigationTraversalCosts {
    float slope_weight, action_weight;
} RgnNavigationTraversalCosts;

/** ABI 1.44: optional standalone query extension. Set path.struct_size to sizeof this
 * structure and pass &path. Embedded queries keep their fixed prefix; asynchronous
 * requests use their own observer tail. The observer is retained on query admission. */
typedef struct RgnNavigationObservedPathQuery {
    RgnNavigationPathQuery path;
    const RgnNavigationQueryObserver* observer;
    /** ABI 1.47 optional tail. */
    RgnNavigationTraversalCosts costs;
} RgnNavigationObservedPathQuery;

typedef struct RgnNavigationPathPointInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnPathPoint point;
} RgnNavigationPathPointInfo;

typedef struct RgnNavigationPathInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t point_count;
    float cost;
    float length;
    float minimum_clearance;
    uint64_t expanded_nodes;
    uint64_t line_of_sight_checks;
} RgnNavigationPathInfo;

typedef struct RgnNavigationWorldCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
} RgnNavigationWorldCreateInfo;

typedef struct RgnNavigationSnapshotInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t generation;
    uint64_t volume_count;
} RgnNavigationSnapshotInfo;

typedef struct RgnNavigationSchedulerCreateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t worker_count;
    uint64_t maximum_queued_queries;
    /** ABI 1.46 optional retained event stream. */
    const RgnNavigationEventStream* events;
} RgnNavigationSchedulerCreateInfo;

typedef struct RgnNavigationSchedulerStats {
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
} RgnNavigationSchedulerStats;

typedef struct RgnNavigationAsyncQuery {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationPathQuery path;
    int32_t priority;
    uint64_t maximum_queue_wait_milliseconds;
    uint64_t maximum_runtime_milliseconds;
    /** ABI 1.44 optional tail, independently retained by queued queries. */
    const RgnNavigationQueryObserver* observer;
    /** ABI 1.47 optional tail. */
    RgnNavigationTraversalCosts costs;
} RgnNavigationAsyncQuery;
/** ABI 1.34 uses struct version 2 for the enlarged embedded path. Version 1 callers
 * retain the
 * ABI 1.33 (184-byte path, 216-byte async query) layout, including extensions. */

typedef uint32_t RgnNavigationQueryState;
enum {
    RGN_NAVIGATION_QUERY_REJECTED = 0,
    RGN_NAVIGATION_QUERY_QUEUED = 1,
    RGN_NAVIGATION_QUERY_RUNNING = 2,
    RGN_NAVIGATION_QUERY_SUCCEEDED = 3,
    RGN_NAVIGATION_QUERY_FAILED = 4,
    RGN_NAVIGATION_QUERY_CANCELLED = 5,
    RGN_NAVIGATION_QUERY_TIMED_OUT = 6
};

typedef struct RgnNavigationTrajectorySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float agent_radius;
    float tangent_scale;
    float maximum_chord_length;
    float maximum_curve_deviation;
    uint64_t maximum_samples;
    uint64_t maximum_repair_iterations;
} RgnNavigationTrajectorySettings;

typedef struct RgnNavigationTrajectoryInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    float length;
    uint64_t segment_count;
    uint64_t sample_count;
    uint64_t volume_revision;
} RgnNavigationTrajectoryInfo;

typedef struct RgnNavigationTrajectorySample {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 position;
    RgnVec3 tangent;
    RgnVec3 facing;
    float distance;
    float normalized_distance;
    float curvature;
    uint64_t segment;
} RgnNavigationTrajectorySample;

/** Policy for an Engine's active Ground motion plan. Fitting radius is additional baked clearance.
 */
enum RgnSmoothingMode {
    RGN_SMOOTHING_LINEAR = 0,
    RGN_SMOOTHING_CUBIC_HERMITE = 1,
    RGN_SMOOTHING_COORDINATE_SEARCH_HERMITE = 2,
    RGN_SMOOTHING_CENTRIPETAL_CATMULL_ROM = 3,
    RGN_SMOOTHING_GRADIENT_DESCENT_HERMITE = 4,
    RGN_SMOOTHING_GRADIENT_DESCENT_CATMULL_ROM = 5,
    RGN_SMOOTHING_COORDINATE_SEARCH_CATMULL_ROM = 6,
    RGN_SMOOTHING_COORDINATE_SEARCH_POLYLINE = 7,
    RGN_SMOOTHING_GRADIENT_DESCENT_POLYLINE = 8,
    RGN_SMOOTHING_NATURAL_CUBIC_SPLINE = 9,
    RGN_SMOOTHING_COORDINATE_SEARCH_NATURAL_SPLINE = 10,
    RGN_SMOOTHING_GRADIENT_DESCENT_NATURAL_SPLINE = 11,
    RGN_SMOOTHING_ROUNDED = RGN_SMOOTHING_CUBIC_HERMITE,
    RGN_SMOOTHING_COMFORT = RGN_SMOOTHING_COORDINATE_SEARCH_HERMITE
};

/** Soft preferences for collision-certified motion, independent of the provider domain. */
typedef struct RgnSmoothingSettings {
    uint32_t mode;
    float maximum_knot_offset;
    float preferred_clearance;
    float curvature_weight;
    float clearance_weight;
    uint32_t iterations;
} RgnSmoothingSettings;

/** Retained host proposal; same knot count and exact endpoints, certified by the common fitter. */
typedef struct RgnSmoothingStrategy RgnSmoothingStrategy;
typedef struct RgnSmoothingContext {
    uint32_t struct_size, struct_version;
    uint64_t domain, source, revision;
    float agent_radius;
    RgnSmoothingSettings settings;
    const RgnVec3* source_knots;
    uint64_t knot_count;
} RgnSmoothingContext;
typedef RgnNavigationStatus(RGN_NATIVE_CALL* RgnSmoothingPropose)(void*,
                                                                  const RgnSmoothingContext*,
                                                                  RgnVec3*);
typedef struct RgnSmoothingStrategySettings {
    uint32_t struct_size, struct_version;
    void* user_data;
    RgnSmoothingPropose propose;
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnSmoothingStrategySettings;
#define RGN_SMOOTHING_STRATEGY_SETTINGS_INIT                                                       \
    {sizeof(RgnSmoothingStrategySettings), RGN_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_smoothing_strategy_create(const RgnSmoothingStrategySettings*, RgnSmoothingStrategy**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_smoothing_strategy_destroy(RgnSmoothingStrategy*);

typedef struct RgnRoutePreferences {
    float extra_clearance;
    float clearance_weight;
    float slope_weight;
    float action_weight;
} RgnRoutePreferences;

typedef struct RgnMotionPlanSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationTrajectorySettings fitting;
    uint64_t maximum_steering_refinements;
    /** Additional vertical allowance beyond the corridor's recorded raster resolution. */
    float maximum_surface_deviation;
    /** Selected triangle cap; cross-snapshot pair checks are bounded to three times this value. */
    uint64_t maximum_corridor_triangles;
    /** ABI 1.30 tail; old policies keep rounded fitting. */
    RgnSmoothingSettings smoothing;
    RgnRoutePreferences routing;
} RgnMotionPlanSettings;

/** Ordinary controller prefix identities; full-state driven models support TRACKING only. */
typedef int32_t RgnMovementPredictionMode;
enum {
    RGN_MOVEMENT_PREDICTION_TRACKING = 0,
    RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX = 1
};

/** Structural ABI representations, never behavioral settings or budget defaults. */
enum {
    /** Receivers ignore reserved bytes even if an older caller leaves them nonzero. */
    RGN_NATIVE_RESERVED_ZERO = 0,
    /** No optional result payload is present; its unused value is ignored. */
    RGN_NATIVE_OPTION_ABSENT = 0,
    /** Empty caller-filled descriptor or output count; not a valid policy allowance. */
    RGN_NATIVE_NO_ELEMENTS = 0,
    /** Additive zero of a caller-filled descriptor's identity, geometry or clock.
     * This is empty storage, not a radius/time policy. Required member identities,
     * geometry and observations must be supplied before execution. */
    RGN_NATIVE_DESCRIPTOR_ZERO = 0
};

typedef struct RgnMovementControllerSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float waypoint_tolerance;
    float look_ahead_distance;
    float slowdown_distance;
    float minimum_progress_distance;
    float stall_timeout_seconds;
    float maximum_progress_sample_seconds;
    /** ABI 1.18 tail; omitted older prefixes receive the canonical native policy. */
    RgnMotionPlanSettings motion_plan;
    /** ABI 1.38 optional tail; retained by the created controller/agent. */
    const RgnSmoothingStrategy* custom_smoothing;
    /** ABI 1.86: bounded physical forecast; zero disables, omitted tail uses native default. */
    uint64_t maximum_prediction_steps;
    /** ABI 1.116: final arrival radius; zero preserves waypoint_tolerance. */
    float arrival_tolerance;
    /** Occupies legacy tail padding only; never read or interpreted as a setting. */
    uint32_t reserved_prediction_alignment;
    /** ABI 1.132: omitted complete legacy prefix selects the canonical tracking policy. */
    RgnMovementPredictionMode prediction_mode;
} RgnMovementControllerSettings;

typedef int32_t RgnNavigationProgressStatus;
enum {
    RGN_NAVIGATION_PROGRESSING = 0,
    RGN_NAVIGATION_STALLED = 1
};

typedef struct RgnMovementProgress {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t path_point_index;
    float seconds_without_progress;
    float reference_remaining_distance;
    RgnNavigationProgressStatus status;
} RgnMovementProgress;

/** Physical support reported by the host, never inferred from geometric proximity. */
typedef uint32_t RgnNavigationSupportState;
enum {
    RGN_NAVIGATION_SUPPORT_UNKNOWN = 0,
    RGN_NAVIGATION_SUPPORT_UNSUPPORTED = 1,
    RGN_NAVIGATION_SUPPORT_SUPPORTED = 2
};

typedef struct RgnActionTrajectory RgnActionTrajectory;
typedef struct RgnNavigationPlayback RgnNavigationPlayback;

typedef struct RgnMovementState {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 position;
    RgnVec3 velocity;
    RgnVec3 acceleration;
    RgnVec3 forward;
    RgnVec3 up;
    /** ABI 1.28 tail. Missing data means unknown, not supported. */
    RgnNavigationSupportState support;
} RgnMovementState;

typedef struct RgnMovementCommand {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 desired_direction;
    RgnVec3 desired_velocity;
    RgnVec3 desired_acceleration;
    RgnVec3 desired_jerk;
    RgnVec3 desired_forward;
    RgnVec3 desired_up;
    RgnVec3 target;
    float desired_speed;
    float remaining_distance;
    uint64_t path_point_index;
    uint32_t reached_path_end;
    uint32_t valid;
} RgnMovementCommand;

typedef int32_t RgnGroundRegionPartitioning;
enum {
    RGN_GROUND_REGION_PARTITIONING_WATERSHED = 0,
    RGN_GROUND_REGION_PARTITIONING_MONOTONE = 1,
    RGN_GROUND_REGION_PARTITIONING_LAYERS = 2
};

typedef struct RgnGroundNavigationSettings {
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
    RgnGroundRegionPartitioning region_partitioning;
    uint64_t maximum_inspection_cells;
} RgnGroundNavigationSettings;

/** Native-owned Ground partitioning and progressive publication policy. */
typedef struct RgnGroundStreamingSettings {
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
} RgnGroundStreamingSettings;

/** Observable result of synchronizing one authoritative geometry snapshot. */
typedef struct RgnGroundStreamingUpdate {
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
} RgnGroundStreamingUpdate;

/** Current published Ground resolution and last background outcome. Counts are a native snapshot;
 * a successful read does not imply successful refinement. Nonzero pending means an unfinished
 * batch. Coarse tiles remain usable on failure; no geometry capture or job wait occurs here. */
typedef struct RgnGroundStreamingState {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t revision;
    uint64_t active_tile_count;
    uint64_t coarse_tile_count;
    uint64_t pending_refinement_count;
    RgnNavigationStatus refinement_status;
} RgnGroundStreamingState;

typedef struct RgnGroundNavigationInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnAabb bounds;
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
} RgnGroundNavigationInfo;

typedef int32_t RgnGroundDebugQueryState;
enum {
    RGN_GROUND_DEBUG_QUERY_NONE = 0,
    RGN_GROUND_DEBUG_QUERY_START_PROJECTION_FAILED = 1,
    RGN_GROUND_DEBUG_QUERY_GOAL_PROJECTION_FAILED = 2,
    RGN_GROUND_DEBUG_QUERY_CORRIDOR_FAILED = 3,
    RGN_GROUND_DEBUG_QUERY_CORRIDOR_PARTIAL = 4,
    RGN_GROUND_DEBUG_QUERY_BUDGET_EXCEEDED = 5,
    RGN_GROUND_DEBUG_QUERY_PATH_EXTRACTION_FAILED = 6,
    RGN_GROUND_DEBUG_QUERY_SUCCESS = 7
};

typedef int32_t RgnGroundPathExtractionFailure;
enum {
    RGN_GROUND_EXTRACTION_NONE = 0,
    RGN_GROUND_EXTRACTION_STRAIGHT_PATH_QUERY = 1,
    RGN_GROUND_EXTRACTION_STRAIGHT_PATH_PARTIAL = 2,
    RGN_GROUND_EXTRACTION_STRAIGHT_PATH_POINT_BUDGET = 3,
    RGN_GROUND_EXTRACTION_EMPTY_STRAIGHT_PATH = 4,
    RGN_GROUND_EXTRACTION_UNRESOLVED_OFF_MESH_CONNECTION = 5,
    RGN_GROUND_EXTRACTION_OFF_MESH_ENDPOINT = 6,
    RGN_GROUND_EXTRACTION_TRAVERSAL_ENVELOPE = 7,
    RGN_GROUND_EXTRACTION_SURFACE_PROJECTION = 8,
    RGN_GROUND_EXTRACTION_VERTICAL_DISCONTINUITY = 9,
    RGN_GROUND_EXTRACTION_OUTPUT_POINT_BUDGET = 10
};

typedef uint32_t RgnGroundDebugPolygonFlags;
enum {
    RGN_GROUND_DEBUG_POLYGON_EXPLORED = UINT32_C(1) << 0U,
    RGN_GROUND_DEBUG_POLYGON_CORRIDOR = UINT32_C(1) << 1U,
    RGN_GROUND_DEBUG_POLYGON_START = UINT32_C(1) << 2U,
    RGN_GROUND_DEBUG_POLYGON_GOAL = UINT32_C(1) << 3U,
    RGN_GROUND_DEBUG_POLYGON_FRONTIER = UINT32_C(1) << 4U
};

typedef uint32_t RgnGroundDebugLinkFlags;
enum {
    RGN_GROUND_DEBUG_LINK_BIDIRECTIONAL = UINT32_C(1) << 0U,
    RGN_GROUND_DEBUG_LINK_CORRIDOR = UINT32_C(1) << 1U,
    RGN_GROUND_DEBUG_LINK_START_ATTACHED = UINT32_C(1) << 2U,
    RGN_GROUND_DEBUG_LINK_END_ATTACHED = UINT32_C(1) << 3U,
    RGN_GROUND_DEBUG_LINK_ATTACHMENT_KNOWN = UINT32_C(1) << 4U
};

enum {
    RGN_GROUND_DEBUG_MAX_POLYGON_VERTICES = 6
};

typedef struct RgnGroundDebugSnapshotInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnGroundDebugQueryState query_state;
    uint32_t has_projected_start;
    uint32_t has_projected_goal;
    RgnGroundPathExtractionFailure extraction_failure;
    RgnVec3 query_start;
    RgnVec3 query_goal;
    RgnVec3 projected_start;
    RgnVec3 projected_goal;
    uint64_t tile_count;
    uint64_t polygon_count;
    uint64_t link_count;
    uint64_t corridor_polygon_count;
} RgnGroundDebugSnapshotInfo;

typedef struct RgnGroundDebugTile {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnAabb bounds;
    int32_t grid_x;
    int32_t grid_y;
    int32_t layer;
    uint32_t reserved;
    uint64_t first_polygon;
    uint64_t polygon_count;
} RgnGroundDebugTile;

typedef struct RgnGroundDebugPolygon {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 vertices[RGN_GROUND_DEBUG_MAX_POLYGON_VERTICES];
    uint64_t reference;
    uint32_t vertex_count;
    RgnGroundDebugPolygonFlags flags;
    uint32_t area;
    uint32_t reserved;
} RgnGroundDebugPolygon;

typedef struct RgnGroundDebugLink {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 start;
    RgnVec3 end;
    float radius;
    uint32_t identifier;
    RgnGroundDebugLinkFlags flags;
    uint32_t reserved;
} RgnGroundDebugLink;

/** Stale-safe identity of a region or agent owned by one navigation engine. */
typedef struct RgnNavigationEngineHandle {
    uint32_t index;
    uint32_t generation;
} RgnNavigationEngineHandle;

typedef int32_t RgnNavigationEngineAgentState;
enum {
    RGN_NAVIGATION_ENGINE_AGENT_UNKNOWN = 0,
    RGN_NAVIGATION_ENGINE_AGENT_IDLE = 1,
    RGN_NAVIGATION_ENGINE_AGENT_MOVING = 2,
    RGN_NAVIGATION_ENGINE_AGENT_TRAVERSING = 3,
    RGN_NAVIGATION_ENGINE_AGENT_SUCCEEDED = 4,
    RGN_NAVIGATION_ENGINE_AGENT_FAILED = 5,
    RGN_NAVIGATION_ENGINE_AGENT_CANCELLED = 6,
    RGN_NAVIGATION_ENGINE_AGENT_AWAITING_PATH = 7
};

typedef int32_t RgnNavigationEngineRequestState;
enum {
    RGN_NAVIGATION_ENGINE_REQUEST_INVALID = 0,
    RGN_NAVIGATION_ENGINE_REQUEST_QUEUED = 1,
    RGN_NAVIGATION_ENGINE_REQUEST_RUNNING = 2,
    RGN_NAVIGATION_ENGINE_REQUEST_SUCCEEDED = 3,
    RGN_NAVIGATION_ENGINE_REQUEST_FAILED = 4,
    RGN_NAVIGATION_ENGINE_REQUEST_CANCELLED = 5
};

typedef int32_t RgnNavigationTemporaryObstacleState;
enum {
    RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT = 0,
    RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING = 1,
    RGN_NAVIGATION_TEMPORARY_OBSTACLE_INTEGRATED = 2
};

/** Product-level engine policy. */
typedef struct RgnNavigationEngineCreateInfo {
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
} RgnNavigationEngineCreateInfo;

/** Geometry welding, slope and work budgets for a surface provider. */
typedef struct RgnSurfaceNavigationSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float maximum_projection_distance;
    float edge_weld_tolerance;
    float maximum_normal_angle_degrees;
    float normal_change_cost;
    uint64_t maximum_triangles;
    uint64_t maximum_edges;
} RgnSurfaceNavigationSettings;

/** Region identity and immutable build metadata returned by the engine. */
typedef struct RgnNavigationEngineRegionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationEngineHandle handle;
    uint64_t domain;
    RgnAabb bounds;
} RgnNavigationEngineRegionInfo;

/** Borrowed input/output buffers for one atomic Ground LOD level. Initialize all structures;
 * buffers must not alias. The request is passed through a pointer array, not a fixed ABI stride.
 */
typedef struct RgnGroundLodLevelRequest {
    uint32_t struct_size;
    uint32_t struct_version;
    const RgnGroundNavigationSettings* ground;
    const RgnGroundStreamingSettings* streaming;
    RgnNavigationEngineRegionInfo* output_region;
    RgnGroundStreamingUpdate* output_update;
} RgnGroundLodLevelRequest;

/** Last phase reached by an atomic Ground LOD build. */
typedef uint32_t RgnGroundLodStage;
enum {
    RGN_GROUND_LOD_VALIDATION = 0,
    RGN_GROUND_LOD_CAPTURE = 1,
    RGN_GROUND_LOD_BUILD = 2,
    RGN_GROUND_LOD_PUBLICATION = 3,
    RGN_GROUND_LOD_COMPLETE = 4
};

/** Batch diagnostics. UINT64_MAX means the failure is not specific to one level.
 * Attempted updates form a prefix and include the failed build, when any.
 */
typedef struct RgnGroundLodResultInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnGroundLodStage stage;
    uint32_t reserved;
    uint64_t failed_level;
    uint64_t attempted_level_count;
    uint64_t input_triangle_count;
} RgnGroundLodResultInfo;

#define RGN_GROUND_LOD_LEVEL_REQUEST_INIT                                                          \
    {sizeof(RgnGroundLodLevelRequest), RGN_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
#define RGN_GROUND_LOD_RESULT_INFO_INIT                                                            \
    {sizeof(RgnGroundLodResultInfo),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_GROUND_LOD_VALIDATION,                                                                    \
     0,                                                                                            \
     UINT64_MAX,                                                                                   \
     0,                                                                                            \
     0}

/** Kinematic model used while traversing an explicit engine connection. */
typedef int32_t RgnNavigationTransitionMotion;
enum {
    RGN_NAVIGATION_TRANSITION_UNCONSTRAINED = 0,
    RGN_NAVIGATION_TRANSITION_BALLISTIC = 1,
    RGN_NAVIGATION_TRANSITION_GUIDED = 2
};

/** Complete explicit connection between two engine-owned navigation regions. */
typedef struct RgnNavigationConnection {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationEngineHandle from_region;
    RgnNavigationEngineHandle to_region;
    RgnVec3 entry;
    RgnVec3 exit;
    uint64_t action;
    uint64_t user_data;
    float traversal_cost;
    uint32_t bidirectional;
    uint32_t enabled;
    RgnNavigationTransitionMotion motion;
    RgnVec3 entry_direction;
    RgnVec3 exit_direction;
    float direction_tolerance_radians;
    float minimum_speed;
    float maximum_speed;
    float duration;
    RgnVec3 gravity;
    const RgnVec3* guide_points;
    uint64_t guide_point_count;
} RgnNavigationConnection;

/** Fixed identity of the immutable collision snapshot and policy supplied by the host. */
typedef struct RgnTrajectoryConstraintStamp {
    uint64_t domain;
    uint64_t source;
    uint64_t revision;
} RgnTrajectoryConstraintStamp;

/** Per-query swept-segment provenance; legacy false results remain UNCLASSIFIED_REFUSAL. */
typedef int32_t RgnTrajectorySegmentStatus;
enum {
    RGN_TRAJECTORY_SEGMENT_PERMITTED,
    RGN_TRAJECTORY_SEGMENT_REJECTED,
    RGN_TRAJECTORY_SEGMENT_INVALID_REQUEST,
    RGN_TRAJECTORY_SEGMENT_BUDGET_EXCEEDED,
    RGN_TRAJECTORY_SEGMENT_STALE_SOURCE,
    RGN_TRAJECTORY_SEGMENT_CANCELLED,
    RGN_TRAJECTORY_SEGMENT_TIMED_OUT,
    RGN_TRAJECTORY_SEGMENT_UNCLASSIFIED_REFUSAL
};

/** Borrowed synchronous collision oracle. Initialize with RGN_TRAJECTORY_CONSTRAINT_INIT.
 * All callbacks run on the calling thread and must return SUCCESS after writing their output.
 * Contains/sweep write exactly 0 (reject) or 1 (allow). Sweep certifies the ENTIRE swept sphere,
 * including endpoints; unknown space must be rejected. Stamp must change if data/policy changes.
 * No callbacks, data pointers, or output pointers are retained after the connection call.
 * Callbacks must not throw across C or destroy the engine executing the call. Failure aborts
 * publication. This certifies the supplied geometry, not physical contact or future edits.
 */
typedef struct RgnTrajectoryConstraint {
    uint32_t struct_size;
    uint32_t struct_version;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* stamp)(void*, RgnTrajectoryConstraintStamp*);
    RgnNavigationStatus(RGN_NATIVE_CALL* contains)(void*, const RgnVec3*, uint32_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* permits_segment)(
        void*, const RgnVec3*, const RgnVec3*, float, uint32_t*);
    /** Optional ABI 1.66 soft score in [0,horizon]; null uses native bounded probes. */
    RgnNavigationStatus(RGN_NATIVE_CALL* preferred_room)(
        void*, const RgnVec3*, float, float, float*);
    /** ABI 1.133 optional typed result, consistent with permits_segment permissions.
     * Return SUCCESS after writing a known identity. Failure/exception aborts the call;
     * never infer a collision from a legacy false when this callback is absent. */
    RgnNavigationStatus(RGN_NATIVE_CALL* classify_segment)(
        void*, const RgnVec3*, const RgnVec3*, float, RgnTrajectorySegmentStatus*);
} RgnTrajectoryConstraint;

#define RGN_TRAJECTORY_CONSTRAINT_INIT                                                             \
    {sizeof(RgnTrajectoryConstraint),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}

/** Accepted movement request metadata. */
typedef struct RgnNavigationEngineStartInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t request_id;
    RgnNavigationStatus path_status;
    uint32_t reserved;
} RgnNavigationEngineStartInfo;

/** One engine update suitable for direct host movement integration. */
typedef struct RgnNavigationEngineFrame {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationEngineHandle agent;
    uint64_t request_id;
    RgnNavigationEngineAgentState state;
    RgnNavigationStatus path_status;
    RgnMovementCommand movement;
    RgnVec3 destination;
    uint64_t segment_index;
    uint64_t segment_count;
    uint32_t has_transition;
    uint32_t reserved;
    RgnMovementProgress progress;
} RgnNavigationEngineFrame;

/** Engine-wide scheduler, automatic-repath and managed-cache counters. */
typedef struct RgnNavigationEngineRuntimeStats {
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
} RgnNavigationEngineRuntimeStats;

/** One host-side observation used by automatic stationary-obstacle promotion. */
typedef struct RgnNavigationTemporaryObstacleObservation {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t id;
    RgnAabb bounds;
    float speed;
    float delta_seconds;
    uint32_t enabled;
    uint32_t reserved;
} RgnNavigationTemporaryObstacleObservation;

#define RGN_NATIVE_VERSION_INFO_INIT                                                               \
    {sizeof(RgnNativeVersionInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}
#define RGN_ERROR_INFO_INIT                                                                        \
    {sizeof(RgnErrorInfo), RGN_NATIVE_STRUCT_VERSION_1, RGN_NAVIGATION_SUCCESS, {0}}
#define RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT                                                     \
    {sizeof(RgnNavigationVolumeCreateInfo),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     RGN_CONFIG_VOLUME_BUILD_VOXEL_SIZE,                                                           \
     RGN_CONFIG_VOLUME_BUILD_MAXIMUM_VOXEL_COUNT,                                                  \
     RGN_CONFIG_VOLUME_BUILD_MAXIMUM_DISTANCE_FIELD_VOXEL_COUNT,                                   \
     RGN_CONFIG_VOLUME_BUILD_MAXIMUM_PROPAGATED_DISTANCE,                                          \
     0,                                                                                            \
     RGN_CONFIG_VOLUME_BUILD_OBSTACLE_PADDING}
#define RGN_NAVIGATION_AGENT_PROFILE_INIT                                                          \
    {sizeof(RgnNavigationAgentProfile),                                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     0,                                                                                            \
     NULL,                                                                                         \
     0,                                                                                            \
     0.0F,                                                                                         \
     RGN_CONFIG_RUNTIME_AGENT_HEIGHT,                                                              \
     RGN_CONFIG_RUNTIME_AGENT_MAXIMUM_SPEED,                                                       \
     RGN_CONFIG_RUNTIME_AGENT_MAXIMUM_ACCELERATION,                                                \
     RGN_CONFIG_RUNTIME_AGENT_MAXIMUM_DECELERATION,                                                \
     RGN_CONFIG_RUNTIME_AGENT_MAXIMUM_JERK,                                                        \
     RGN_CONFIG_RUNTIME_AGENT_MAXIMUM_TURN_RATE_RADIANS,                                           \
     0}
#define RGN_NAVIGATION_PATH_QUERY_INIT                                                             \
    {sizeof(RgnNavigationPathQuery),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     RGN_CONFIG_PATHFINDING_TRAVERSAL_AGENT_RADIUS,                                                \
     RGN_CONFIG_PATHFINDING_SEARCH_ALGORITHM,                                                      \
     RGN_CONFIG_PATHFINDING_SEARCH_MAXIMUM_EXPANDED_NODES,                                         \
     RGN_CONFIG_PATHFINDING_TRAVERSAL_PREFERRED_CLEARANCE,                                         \
     RGN_CONFIG_PATHFINDING_TRAVERSAL_CLEARANCE_WEIGHT,                                            \
     RGN_CONFIG_PATHFINDING_ROUTING_MAXIMUM_INTER_VOLUME_GAP,                                      \
     RGN_CONFIG_PATHFINDING_SEARCH_ALLOW_PARTIAL,                                                  \
     RGN_CONFIG_PATHFINDING_POST_PROCESS_SMOOTHING_SUBDIVISIONS,                                   \
     {1.0F, 0.0F, 0.0F},                                                                           \
     RGN_CONFIG_PATHFINDING_KINEMATIC_MINIMUM_TURNING_RADIUS,                                      \
     RGN_CONFIG_PATHFINDING_KINEMATIC_MAXIMUM_TURN_RADIANS_PER_STEP,                               \
     RGN_CONFIG_PATHFINDING_KINEMATIC_MAXIMUM_PITCH_RADIANS,                                       \
     RGN_CONFIG_PATHFINDING_KINEMATIC_ALLOW_REVERSE,                                               \
     RGN_CONFIG_PATHFINDING_SEARCH_HEURISTIC,                                                      \
     RGN_CONFIG_PATHFINDING_SEARCH_CONNECTIVITY,                                                   \
     RGN_CONFIG_PATHFINDING_SEARCH_HEURISTIC_WEIGHT,                                               \
     RGN_CONFIG_PATHFINDING_TRAVERSAL_FIXED_TRAVERSAL_COST,                                        \
     RGN_CONFIG_PATHFINDING_POST_PROCESS_SHORTCUT_PATH,                                            \
     RGN_CONFIG_PATHFINDING_POST_PROCESS_COST_TOLERANCE,                                           \
     RGN_CONFIG_PATHFINDING_POST_PROCESS_CORRIDOR_SAMPLE_SPACING,                                  \
     RGN_CONFIG_PATHFINDING_TRAJECTORY_MAXIMUM_SPEED,                                              \
     RGN_CONFIG_PATHFINDING_TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION,                               \
     RGN_CONFIG_PATHFINDING_HIERARCHY_ENABLED,                                                     \
     RGN_CONFIG_PATHFINDING_HIERARCHY_MINIMUM_DISTANCE_VOXELS,                                     \
     RGN_CONFIG_PATHFINDING_HIERARCHY_MAXIMUM_EXPANDED_NODES,                                      \
     RGN_CONFIG_PATHFINDING_KINEMATIC_VERTICAL_MOVEMENT_COST_MULTIPLIER,                           \
     RGN_CONFIG_PATHFINDING_KINEMATIC_REVERSE_COST_MULTIPLIER,                                     \
     RGN_CONFIG_PATHFINDING_KINEMATIC_REQUIRE_GOAL_DIRECTION,                                      \
     {1.0F, 0.0F, 0.0F},                                                                           \
     RGN_CONFIG_PATHFINDING_KINEMATIC_GOAL_DIRECTION_TOLERANCE_RADIANS,                            \
     RGN_CONFIG_PATHFINDING_POST_PROCESS_MAXIMUM_CORRIDOR_CELLS,                                   \
     NULL}
#define RGN_NAVIGATION_PATH_POINT_INFO_INIT                                                        \
    {sizeof(RgnNavigationPathPointInfo),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, 0}}
#define RGN_NAVIGATION_PATH_INFO_INIT                                                              \
    {sizeof(RgnNavigationPathInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0}
#define RGN_NAVIGATION_WORLD_CREATE_INFO_INIT                                                      \
    {sizeof(RgnNavigationWorldCreateInfo), RGN_NATIVE_STRUCT_VERSION_1}
#define RGN_NAVIGATION_SNAPSHOT_INFO_INIT                                                          \
    {sizeof(RgnNavigationSnapshotInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0}
#define RGN_NAVIGATION_SCHEDULER_CREATE_INFO_INIT                                                  \
    {sizeof(RgnNavigationSchedulerCreateInfo),                                                     \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_SCHEDULER_WORKER_COUNT,                                                    \
     RGN_CONFIG_RUNTIME_SCHEDULER_MAXIMUM_QUEUED_QUERIES,                                          \
     NULL}
#define RGN_NAVIGATION_SCHEDULER_STATS_INIT                                                        \
    {sizeof(RgnNavigationSchedulerStats), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
#define RGN_NAVIGATION_ASYNC_QUERY_INIT                                                            \
    {sizeof(RgnNavigationAsyncQuery),                                                              \
     RGN_NATIVE_STRUCT_VERSION_3,                                                                  \
     RGN_NAVIGATION_PATH_QUERY_INIT,                                                               \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     {0, 0}}
#define RGN_NAVIGATION_TRAJECTORY_SETTINGS_INIT                                                    \
    {sizeof(RgnNavigationTrajectorySettings),                                                      \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_TRAJECTORY_FITTING_AGENT_RADIUS,                                                   \
     RGN_CONFIG_TRAJECTORY_FITTING_TANGENT_SCALE,                                                  \
     RGN_CONFIG_TRAJECTORY_FITTING_MAXIMUM_CHORD_LENGTH,                                           \
     RGN_CONFIG_TRAJECTORY_FITTING_MAXIMUM_CURVE_DEVIATION,                                        \
     RGN_CONFIG_TRAJECTORY_FITTING_MAXIMUM_SAMPLES,                                                \
     RGN_CONFIG_TRAJECTORY_FITTING_MAXIMUM_REPAIR_ITERATIONS}
#define RGN_NAVIGATION_TRAJECTORY_INFO_INIT                                                        \
    {sizeof(RgnNavigationTrajectoryInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
#define RGN_NAVIGATION_TRAJECTORY_SAMPLE_INIT                                                      \
    {sizeof(RgnNavigationTrajectorySample),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define RGN_SMOOTHING_SETTINGS_INIT                                                                \
    {RGN_CONFIG_TRAJECTORY_SMOOTHING_MODE,                                                         \
     RGN_CONFIG_TRAJECTORY_SMOOTHING_MAXIMUM_KNOT_OFFSET,                                          \
     RGN_CONFIG_TRAJECTORY_SMOOTHING_PREFERRED_CLEARANCE,                                          \
     RGN_CONFIG_TRAJECTORY_SMOOTHING_CURVATURE_WEIGHT,                                             \
     RGN_CONFIG_TRAJECTORY_SMOOTHING_CLEARANCE_WEIGHT,                                             \
     RGN_CONFIG_TRAJECTORY_SMOOTHING_ITERATIONS}
#define RGN_MOTION_PLAN_SETTINGS_INIT                                                              \
    {sizeof(RgnMotionPlanSettings),                                                                \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_NAVIGATION_TRAJECTORY_SETTINGS_INIT,                                                      \
     RGN_CONFIG_TRAJECTORY_GROUND_MAXIMUM_STEERING_REFINEMENTS,                                    \
     RGN_CONFIG_TRAJECTORY_GROUND_MAXIMUM_SURFACE_DEVIATION,                                       \
     RGN_CONFIG_TRAJECTORY_GROUND_MAXIMUM_CORRIDOR_TRIANGLES,                                      \
     RGN_SMOOTHING_SETTINGS_INIT,                                                                  \
     {0, 0, 0, 0}}
#define RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT                                                      \
    {sizeof(RgnMovementControllerSettings),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_CONTROLLER_WAYPOINT_TOLERANCE,                                             \
     RGN_CONFIG_RUNTIME_CONTROLLER_LOOK_AHEAD_DISTANCE,                                            \
     RGN_CONFIG_RUNTIME_CONTROLLER_SLOWDOWN_DISTANCE,                                              \
     RGN_CONFIG_RUNTIME_CONTROLLER_MINIMUM_PROGRESS_DISTANCE,                                      \
     RGN_CONFIG_RUNTIME_CONTROLLER_STALL_TIMEOUT_SECONDS,                                          \
     RGN_CONFIG_RUNTIME_CONTROLLER_MAXIMUM_PROGRESS_SAMPLE_SECONDS,                                \
     RGN_MOTION_PLAN_SETTINGS_INIT,                                                                \
     NULL,                                                                                         \
     RGN_CONFIG_RUNTIME_CONTROLLER_MAXIMUM_PREDICTION_STEPS,                                       \
     RGN_CONFIG_RUNTIME_CONTROLLER_ARRIVAL_TOLERANCE,                                              \
     RGN_NATIVE_RESERVED_ZERO,                                                                     \
     RGN_CONFIG_RUNTIME_CONTROLLER_PREDICTION_MODE}
#define RGN_MOVEMENT_PROGRESS_INIT                                                                 \
    {sizeof(RgnMovementProgress), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, RGN_NAVIGATION_PROGRESSING}
#define RGN_MOVEMENT_STATE_INIT                                                                    \
    {sizeof(RgnMovementState),                                                                     \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     {1, 0, 0},                                                                                    \
     {0, 0, 1},                                                                                    \
     RGN_NAVIGATION_SUPPORT_UNKNOWN}
#define RGN_MOVEMENT_COMMAND_INIT                                                                  \
    {sizeof(RgnMovementCommand),                                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
#define RGN_GROUND_NAVIGATION_SETTINGS_INIT                                                        \
    {sizeof(RgnGroundNavigationSettings),                                                          \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_GROUND_RASTER_CELL_SIZE,                                                           \
     RGN_CONFIG_GROUND_RASTER_CELL_HEIGHT,                                                         \
     RGN_CONFIG_GROUND_RASTER_MAXIMUM_WALKABLE_SLOPE_DEGREES,                                      \
     RGN_CONFIG_GROUND_AGENT_HEIGHT,                                                               \
     RGN_CONFIG_GROUND_AGENT_RADIUS,                                                               \
     RGN_CONFIG_GROUND_TRAVERSAL_MAXIMUM_CLIMB,                                                    \
     RGN_CONFIG_GROUND_POLYGONIZATION_MAXIMUM_EDGE_LENGTH,                                         \
     RGN_CONFIG_GROUND_POLYGONIZATION_MAXIMUM_EDGE_ERROR,                                          \
     RGN_CONFIG_GROUND_POLYGONIZATION_MINIMUM_REGION_SIZE,                                         \
     RGN_CONFIG_GROUND_POLYGONIZATION_MERGED_REGION_SIZE,                                          \
     RGN_CONFIG_GROUND_POLYGONIZATION_MAXIMUM_VERTICES_PER_POLYGON,                                \
     RGN_CONFIG_GROUND_DETAIL_SAMPLE_DISTANCE,                                                     \
     RGN_CONFIG_GROUND_DETAIL_SAMPLE_MAXIMUM_ERROR,                                                \
     RGN_CONFIG_GROUND_RASTER_SPAN_MERGE_THRESHOLD,                                                \
     RGN_CONFIG_GROUND_BUDGET_MAXIMUM_TRIANGLES,                                                   \
     RGN_CONFIG_GROUND_BUDGET_MAXIMUM_CELL_COUNT,                                                  \
     RGN_CONFIG_GROUND_BUDGET_MAXIMUM_PATH_POLYGONS,                                               \
     RGN_CONFIG_GROUND_BUDGET_MAXIMUM_STRAIGHT_PATH_POINTS,                                        \
     RGN_CONFIG_GROUND_TRAVERSAL_MAXIMUM_JUMP_RISE,                                                \
     RGN_CONFIG_GROUND_TRAVERSAL_MAXIMUM_JUMP_DISTANCE,                                            \
     RGN_CONFIG_GROUND_BUDGET_MAXIMUM_GENERATED_LINKS,                                             \
     RGN_CONFIG_GROUND_TRAVERSAL_MAXIMUM_FALL_DISTANCE,                                            \
     RGN_CONFIG_GROUND_BUDGET_CANDIDATE_OVERSAMPLING,                                              \
     RGN_CONFIG_GROUND_BUDGET_MAXIMUM_CANDIDATE_LINKS,                                             \
     RGN_CONFIG_GROUND_DIAGNOSTICS_MAXIMUM_REJECTED_LINKS,                                         \
     RGN_GROUND_REGION_PARTITIONING_WATERSHED,                                                     \
     0}
#define RGN_GROUND_STREAMING_SETTINGS_INIT                                                         \
    {sizeof(RgnGroundStreamingSettings),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_GROUND_STREAMING_TILE_SIZE,                                                        \
     RGN_CONFIG_GROUND_STREAMING_TILE_BORDER,                                                      \
     RGN_CONFIG_GROUND_STREAMING_COARSE_CELL_SCALE,                                                \
     RGN_CONFIG_GROUND_STREAMING_MAXIMUM_TILES,                                                    \
     RGN_CONFIG_GROUND_STREAMING_MAXIMUM_INPUT_TRIANGLES,                                          \
     RGN_CONFIG_GROUND_STREAMING_MAXIMUM_TRIANGLE_REFERENCES,                                      \
     1,                                                                                            \
     0.0F,                                                                                         \
     FLT_MAX,                                                                                      \
     1.0F,                                                                                         \
     0,                                                                                            \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_ENGINE_MAXIMUM_CACHED_PATHS}
#define RGN_GROUND_STREAMING_UPDATE_INIT                                                           \
    {sizeof(RgnGroundStreamingUpdate), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}

#define RGN_GROUND_STREAMING_STATE_INIT                                                            \
    {sizeof(RgnGroundStreamingState),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     RGN_NAVIGATION_SUCCESS}
#define RGN_GROUND_NAVIGATION_INFO_INIT                                                            \
    {sizeof(RgnGroundNavigationInfo),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
#define RGN_GROUND_DEBUG_SNAPSHOT_INFO_INIT                                                        \
    {sizeof(RgnGroundDebugSnapshotInfo),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_GROUND_DEBUG_QUERY_NONE,                                                                  \
     RGN_GROUND_EXTRACTION_NONE,                                                                   \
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
#define RGN_GROUND_DEBUG_TILE_INIT                                                                 \
    {sizeof(RgnGroundDebugTile),                                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define RGN_GROUND_DEBUG_POLYGON_INIT                                                              \
    {sizeof(RgnGroundDebugPolygon),                                                                \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},                           \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
#define RGN_GROUND_DEBUG_LINK_INIT                                                                 \
    {sizeof(RgnGroundDebugLink), RGN_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, 0, 0, 0, 0}
#define RGN_NAVIGATION_ENGINE_HANDLE_INVALID {UINT32_MAX, 0}
#define RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT                                                     \
    {sizeof(RgnNavigationEngineCreateInfo),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_ENGINE_MAXIMUM_DIAGNOSTIC_RECORDS,                                         \
     RGN_CONFIG_RUNTIME_SCHEDULER_WORKER_COUNT,                                                    \
     RGN_CONFIG_RUNTIME_SCHEDULER_MAXIMUM_QUEUED_QUERIES,                                          \
     RGN_CONFIG_RUNTIME_ENGINE_MAXIMUM_CACHED_PATHS,                                               \
     RGN_CONFIG_RUNTIME_ENGINE_LOCAL_REBUILD_PRIORITY,                                             \
     RGN_CONFIG_RUNTIME_ENGINE_NEAR_AGENT_PRIORITY_BOOST,                                          \
     RGN_CONFIG_RUNTIME_ENGINE_NEAR_AGENT_DISTANCE,                                                \
     RGN_CONFIG_RUNTIME_ENGINE_STATIONARY_OBSTACLE_SPEED,                                          \
     RGN_CONFIG_RUNTIME_ENGINE_STATIONARY_OBSTACLE_SECONDS,                                        \
     RGN_CONFIG_RUNTIME_ENGINE_TEMPORARY_OBSTACLE_PADDING,                                         \
     RGN_CONFIG_RUNTIME_ENGINE_MAXIMUM_CACHED_PATH_BYTES,                                          \
     RGN_CONFIG_RUNTIME_ENGINE_MAXIMUM_RETAINED_BYTES}
#define RGN_SURFACE_NAVIGATION_SETTINGS_INIT                                                       \
    {sizeof(RgnSurfaceNavigationSettings),                                                         \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     1.0F,                                                                                         \
     0.0001F,                                                                                      \
     100.0F,                                                                                       \
     0.25F,                                                                                        \
     UINT64_C(100000),                                                                             \
     UINT64_C(500000)}
#define RGN_NAVIGATION_ENGINE_REGION_INFO_INIT                                                     \
    {                                                                                              \
        sizeof(RgnNavigationEngineRegionInfo), RGN_NATIVE_STRUCT_VERSION_1,                        \
            RGN_NAVIGATION_ENGINE_HANDLE_INVALID, 0, {                                             \
            {0, 0, 0}, {0, 0, 0}                                                                   \
        }                                                                                          \
    }
#define RGN_NAVIGATION_CONNECTION_INIT                                                             \
    {sizeof(RgnNavigationConnection),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_NAVIGATION_ENGINE_HANDLE_INVALID,                                                         \
     RGN_NAVIGATION_ENGINE_HANDLE_INVALID,                                                         \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0.0F,                                                                                         \
     1,                                                                                            \
     1,                                                                                            \
     RGN_NAVIGATION_TRANSITION_UNCONSTRAINED,                                                      \
     {0, 0, 0},                                                                                    \
     {0, 0, 0},                                                                                    \
     3.14159265358979323846F,                                                                      \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     0.0F,                                                                                         \
     {0, 0, 0},                                                                                    \
     NULL,                                                                                         \
     0}
#define RGN_NAVIGATION_ENGINE_START_INFO_INIT                                                      \
    {sizeof(RgnNavigationEngineStartInfo),                                                         \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     RGN_NAVIGATION_NOT_READY,                                                                     \
     0}
#define RGN_NAVIGATION_ENGINE_FRAME_INIT                                                           \
    {sizeof(RgnNavigationEngineFrame),                                                             \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_NAVIGATION_ENGINE_HANDLE_INVALID,                                                         \
     0,                                                                                            \
     RGN_NAVIGATION_ENGINE_AGENT_UNKNOWN,                                                          \
     RGN_NAVIGATION_NOT_READY,                                                                     \
     RGN_MOVEMENT_COMMAND_INIT,                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     RGN_MOVEMENT_PROGRESS_INIT}
#define RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT                                                   \
    {sizeof(RgnNavigationEngineRuntimeStats),                                                      \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
#define RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT                                         \
    {sizeof(RgnNavigationTemporaryObstacleObservation),                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
RGN_NATIVE_API uint32_t RGN_NATIVE_CALL rgn_native_api_version(void);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_native_get_version(RgnNativeVersionInfo* version_info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_native_get_last_error(RgnErrorInfo* error);
/** @} */

/** @name Volume construction and incremental occupancy
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_create(
    const RgnNavigationVolumeCreateInfo* create_info, RgnNavigationVolume** output_volume);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_create_empty(
    RgnAabb bounds, float voxel_size, uint64_t maximum_voxels, RgnNavigationVolume** output_volume);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_volume_destroy(RgnNavigationVolume* volume);
RGN_NATIVE_API uint64_t RGN_NATIVE_CALL rgn_navigation_volume_id(const RgnNavigationVolume* volume);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_set_occupied(
    RgnNavigationVolume* volume, int32_t x, int32_t y, int32_t z, int occupied);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_volume_replace_occupied(RgnNavigationVolume* volume,
                                       const RgnAabb* area,
                                       const RgnInt3* occupied_coordinates,
                                       uint64_t occupied_count,
                                       uint64_t* output_changed_count);
/** @} */

/** @name Synchronous path queries and owned path results
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_find_path(const RgnNavigationVolume* volume,
                         RgnVec3 start,
                         RgnVec3 goal,
                         float agent_radius,
                         RgnNavigationPath** output_path);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_find(const RgnNavigationVolume* volume,
                         const RgnNavigationPathQuery* query,
                         RgnNavigationPath** output_path);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_path_destroy(RgnNavigationPath* path);
RGN_NATIVE_API size_t RGN_NATIVE_CALL
rgn_navigation_path_point_count(const RgnNavigationPath* path);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_get_count(const RgnNavigationPath* path, uint64_t* output_count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_point(const RgnNavigationPath* path, size_t index, RgnPathPoint* output_point);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_get_point(
    const RgnNavigationPath* path, uint64_t index, RgnNavigationPathPointInfo* output_point);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_get_info(const RgnNavigationPath* path, RgnNavigationPathInfo* output_info);
/** @} */

/** @name Atomic worlds and immutable snapshots
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_create(
    const RgnNavigationWorldCreateInfo* create_info, RgnNavigationWorld** output_world);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_world_destroy(RgnNavigationWorld* world);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_add_volume(RgnNavigationWorld* world, const RgnNavigationVolume* volume);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_remove_volume(RgnNavigationWorld* world, uint64_t volume_id);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_capture_snapshot(
    const RgnNavigationWorld* world, RgnNavigationSnapshot** output_snapshot);

RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_snapshot_destroy(RgnNavigationSnapshot* snapshot);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_snapshot_get_info(
    const RgnNavigationSnapshot* snapshot, RgnNavigationSnapshotInfo* output_info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_snapshot_find_path(const RgnNavigationSnapshot* snapshot,
                                  const RgnNavigationPathQuery* query,
                                  RgnNavigationPath** output_path);
/** @} */

/** @name Asynchronous scheduler and cancellable query handles
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_scheduler_create(
    const RgnNavigationSchedulerCreateInfo* create_info, RgnNavigationScheduler** output_scheduler);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_scheduler_destroy(RgnNavigationScheduler* scheduler);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_scheduler_get_stats(
    const RgnNavigationScheduler* scheduler, RgnNavigationSchedulerStats* output_stats);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_scheduler_submit(RgnNavigationScheduler* scheduler,
                                const RgnNavigationSnapshot* snapshot,
                                const RgnNavigationAsyncQuery* query,
                                RgnNavigationQuery** output_query);

RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_query_destroy(RgnNavigationQuery* query);
RGN_NATIVE_API uint64_t RGN_NATIVE_CALL rgn_navigation_query_id(const RgnNavigationQuery* query);
RGN_NATIVE_API RgnNavigationQueryState RGN_NATIVE_CALL
rgn_navigation_query_state(const RgnNavigationQuery* query);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_cancel(RgnNavigationQuery* query);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_wait(RgnNavigationQuery* query, uint64_t timeout_milliseconds);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_get_result(const RgnNavigationQuery* query, RgnNavigationPath** output_path);
/** @} */

/** @name Continuous collision-checked trajectories
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_create(const RgnNavigationPath* path,
                                 const RgnNavigationVolume* volume,
                                 const RgnNavigationTrajectorySettings* settings,
                                 RgnNavigationTrajectory** output_trajectory);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_trajectory_destroy(RgnNavigationTrajectory* trajectory);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_trajectory_get_info(
    const RgnNavigationTrajectory* trajectory, RgnNavigationTrajectoryInfo* output_info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_sample(const RgnNavigationTrajectory* trajectory,
                                 float distance,
                                 RgnNavigationTrajectorySample* output_sample);
/** @} */

/** @name Engine-neutral movement controller
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_create(const RgnNavigationAgentProfile* agent,
                               const RgnMovementControllerSettings* settings,
                               RgnMovementController** output_controller);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_movement_controller_destroy(RgnMovementController* controller);
/** Installs continuous movement only. Unsplit provider links/portal traversals return
 * INVALID_ARGUMENT without replacing current movement; use route execution for actions. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_path(RgnMovementController* controller, const RgnNavigationPath* path);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_trajectory(RgnMovementController* controller,
                                       const RgnNavigationPath* path,
                                       const RgnNavigationVolume* volume,
                                       const RgnNavigationTrajectorySettings* settings);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_update(RgnMovementController* controller,
                               const RgnMovementState* state,
                               float delta_time,
                               RgnMovementCommand* output_command);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_movement_controller_clear(RgnMovementController* controller);
/** Installs one continuous immutable plan, retaining its constraints independently of the handle.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_controller_set_motion_plan(
    RgnMovementController* controller, const RgnMotionPlan* plan);
/** Isolated continuous MotionPlan controller. NOT_READY if no supported retained plan exists.
 * Shared constraint callbacks must be thread-safe before using the snapshot on another thread. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_controller_snapshot(
    const RgnMovementController* controller, RgnMovementController** output_controller);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_controller_get_progress(
    const RgnMovementController* controller, RgnMovementProgress* output_progress);
/** @} */

/** @name Ground navigation mesh
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_ground_navigation_create(const RgnTriangle* triangles,
                             uint64_t triangle_count,
                             const RgnAabb* bounds,
                             const RgnGroundNavigationSettings* settings,
                             RgnGroundNavigation** output_navigation);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_ground_navigation_destroy(RgnGroundNavigation* navigation);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_navigation_get_info(
    const RgnGroundNavigation* navigation, RgnGroundNavigationInfo* output_info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_ground_navigation_find_path(const RgnGroundNavigation* navigation,
                                const RgnNavigationPathQuery* query,
                                RgnNavigationPath** output_path);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_navigation_capture_debug(
    const RgnGroundNavigation* navigation, RgnGroundDebugSnapshot** output_snapshot);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_ground_debug_snapshot_destroy(RgnGroundDebugSnapshot* snapshot);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_debug_snapshot_get_info(
    const RgnGroundDebugSnapshot* snapshot, RgnGroundDebugSnapshotInfo* output_info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_debug_snapshot_get_tile(
    const RgnGroundDebugSnapshot* snapshot, uint64_t index, RgnGroundDebugTile* output_tile);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_debug_snapshot_get_polygon(
    const RgnGroundDebugSnapshot* snapshot, uint64_t index, RgnGroundDebugPolygon* output_polygon);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_debug_snapshot_get_link(
    const RgnGroundDebugSnapshot* snapshot, uint64_t index, RgnGroundDebugLink* output_link);
/** @} */

/** @name High-level navigation engine
 *
 * Engine mutation, navigation and update calls require external serialization. Region and agent
 * handles are meaningful only to the engine that issued them and reject stale generations.
 * @{ */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_create(
    const RgnNavigationEngineCreateInfo* create_info, RgnNavigationEngine** output_engine);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_engine_destroy(RgnNavigationEngine* engine);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_add_volume(RgnNavigationEngine* engine,
                                 const RgnNavigationVolume* volume,
                                 RgnNavigationEngineRegionInfo* output_region);
/** Builds an SVO volume directly from triangle geometry and registers the resulting region. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_volume(RgnNavigationEngine* engine,
                                   const RgnTriangle* triangles,
                                   uint64_t triangle_count,
                                   const RgnNavigationVolumeCreateInfo* settings,
                                   RgnNavigationEngineRegionInfo* output_region);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_surface(RgnNavigationEngine* engine,
                                    const RgnTriangle* triangles,
                                    uint64_t triangle_count,
                                    const RgnSurfaceNavigationSettings* settings,
                                    RgnNavigationEngineRegionInfo* output_region);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_ground(RgnNavigationEngine* engine,
                                   const RgnTriangle* triangles,
                                   uint64_t triangle_count,
                                   const RgnAabb* bounds,
                                   const RgnGroundNavigationSettings* settings,
                                   RgnNavigationEngineRegionInfo* output_region);
/** Atomically replaces one monolithic Ground region using the native Engine contract.
 * Logical bounds and handle are preserved. Stale/non-monolithic regions and changed bounds
 * return INVALID_ARGUMENT; builds without Ground return NOT_SUPPORTED. Output is unchanged
 * on refusal. Active physical actions retain their existing observation/acknowledgement contract.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replace_ground(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* region,
                                     const RgnTriangle* triangles,
                                     uint64_t triangle_count,
                                     const RgnAabb* bounds,
                                     const RgnGroundNavigationSettings* settings,
                                     RgnNavigationEngineRegionInfo* output_region);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_ground_stream(RgnNavigationEngine* engine,
                                          const RgnTriangle* triangles,
                                          uint64_t triangle_count,
                                          const RgnAabb* bounds,
                                          const RgnGroundNavigationSettings* ground_settings,
                                          const RgnGroundStreamingSettings* streaming_settings,
                                          RgnNavigationEngineRegionInfo* output_region,
                                          RgnGroundStreamingUpdate* output_update);
/** Polls a live persistent Ground region. Invalid/stale/non-stream handles return INVALID_ARGUMENT;
 * builds without Ground return NOT_SUPPORTED. On failure output fields are unchanged. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_ground_stream_state(const RgnNavigationEngine* engine,
                                              const RgnNavigationEngineHandle* region,
                                              RgnGroundStreamingState* output_state);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_synchronize_ground_stream(
    RgnNavigationEngine* engine,
    const RgnNavigationEngineHandle* region,
    const RgnTriangle* triangles,
    uint64_t triangle_count,
    const RgnAabb* bounds,
    const RgnGroundNavigationSettings* ground_settings,
    const RgnGroundStreamingSettings* streaming_settings,
    RgnGroundStreamingUpdate* output_update);
/** Captures once and publishes every LOD in one native transaction. All pointed-to structures
 * must be initialized. Valid output buffers are cleared before processing. On build/publication
 * failure no level is registered; existing regions remain unchanged. Last-error text and info
 * identify the failure. Successful output regions remain independently removable. Borrowed
 * input is never retained after this synchronous call; optional refinement is native-owned.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_ground_lod(RgnNavigationEngine* engine,
                                       const RgnTriangle* triangles,
                                       uint64_t triangle_count,
                                       const RgnAabb* bounds,
                                       const RgnGroundLodLevelRequest* const* levels,
                                       uint64_t level_count,
                                       RgnGroundLodResultInfo* output_info);

/** Removes a registered region. Graph publication requires temporary metadata headroom;
 * allocation failure is reported as OUT_OF_MEMORY, never as a C++ exception across this ABI.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_remove_region(
    RgnNavigationEngine* engine, const RgnNavigationEngineHandle* region);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_connect_regions(
    RgnNavigationEngine* engine, const RgnNavigationConnection* connection, uint64_t* output_link);

/** Validates an exact guided rail and publishes once, preserving all connection metadata.
 * Radius must be finite/nonnegative. Output is zero on failure, including callback failures.
 * Collision is borrowed only for this call; future changes require explicit invalidation.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_connect_guided_regions(RgnNavigationEngine* engine,
                                             const RgnNavigationConnection* connection,
                                             const RgnTrajectoryConstraint* collision,
                                             float agent_radius,
                                             uint64_t* output_link);
/** ABI 1.76: route observation independent of locomotion; flags are strict 0/1. */
typedef struct RgnNavigationObservationSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t no_locomotion;
    uint32_t replan_on_deviation;
    float maximum_deviation;
    float replan_interval_seconds;
} RgnNavigationObservationSettings;
#define RGN_NAVIGATION_OBSERVATION_SETTINGS_INIT                                                   \
    {sizeof(RgnNavigationObservationSettings),                                                     \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     RGN_CONFIG_TRAJECTORY_TRACKING_MAXIMUM_DEVIATION,                                             \
     RGN_CONFIG_RUNTIME_NAVIGATOR_REPLAN_CHECK_INTERVAL}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_agent_create_configured(RgnNavigationEngine* engine,
                                              const RgnNavigationAgentProfile* agent,
                                              const RgnMovementControllerSettings* movement,
                                              const RgnNavigationObservationSettings* observation,
                                              RgnNavigationEngineHandle* output_agent);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_agent_create(RgnNavigationEngine* engine,
                                   const RgnNavigationAgentProfile* agent,
                                   const RgnMovementControllerSettings* movement,
                                   RgnNavigationEngineHandle* output_agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_agent_destroy(
    RgnNavigationEngine* engine, const RgnNavigationEngineHandle* agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate(RgnNavigationEngine* engine,
                               const RgnNavigationEngineHandle* agent,
                               const RgnVec3* current_position,
                               const RgnVec3* destination,
                               RgnNavigationEngineStartInfo* output_start);
/** Stops the agent and discards its remaining destinations; world maintenance continues. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_cancel(RgnNavigationEngine* engine, const RgnNavigationEngineHandle* agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_update(RgnNavigationEngine* engine,
                             const RgnNavigationEngineHandle* agent,
                             const RgnMovementState* state,
                             float delta_time,
                             RgnNavigationEngineFrame* output_frame);
/** ABI 1.101: admit a pure host proposal before advancing the external action. Apply
 * proposed only when output_frame->movement.valid; rejection preserves its clock and ack. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_update_action(RgnNavigationEngine* engine,
                                    const RgnNavigationEngineHandle* agent,
                                    uint64_t execution,
                                    uint64_t request,
                                    const RgnMovementState* observed,
                                    const RgnMovementState* proposed,
                                    float delta_time,
                                    RgnNavigationEngineFrame* output_frame);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_status(const RgnNavigationEngine* engine,
                                 const RgnNavigationEngineHandle* agent,
                                 RgnNavigationEngineFrame* output_frame);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_route(const RgnNavigationEngine* engine,
                                const RgnNavigationEngineHandle* agent,
                                RgnNavigationPath** output_path);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_capture_ground_debug(RgnNavigationEngine* engine,
                                           const RgnNavigationEngineHandle* region,
                                           RgnGroundDebugSnapshot** output_snapshot);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_ground_info(const RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* region,
                                      RgnGroundNavigationInfo* output_info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_query(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* agent,
                                     const RgnNavigationPathQuery* query,
                                     RgnNavigationEngineStartInfo* output_start);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_async(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* agent,
                                     const RgnVec3* current_position,
                                     const RgnVec3* destination,
                                     RgnNavigationEngineRequest** output_request);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_through(RgnNavigationEngine* engine,
                                       const RgnNavigationEngineHandle* agent,
                                       const RgnVec3* current_position,
                                       const RgnVec3* destinations,
                                       uint64_t destination_count,
                                       RgnNavigationEngineStartInfo* output_start);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_append_destination(RgnNavigationEngine* engine,
                                         const RgnNavigationEngineHandle* agent,
                                         const RgnVec3* destination);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_engine_request_destroy(RgnNavigationEngineRequest* request);
RGN_NATIVE_API uint64_t RGN_NATIVE_CALL
rgn_navigation_engine_request_id(const RgnNavigationEngineRequest* request);
RGN_NATIVE_API RgnNavigationEngineRequestState RGN_NATIVE_CALL
rgn_navigation_engine_request_state(const RgnNavigationEngineRequest* request);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_request_cancel(RgnNavigationEngineRequest* request);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_request_wait(
    const RgnNavigationEngineRequest* request, uint64_t timeout_milliseconds);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_request_get_result(
    const RgnNavigationEngineRequest* request, RgnNavigationEngineStartInfo* output_start);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_notify_changed(RgnNavigationEngine* engine, const RgnAabb* changed_bounds);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_get_runtime_stats(
    const RgnNavigationEngine* engine, RgnNavigationEngineRuntimeStats* output_stats);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_observe_temporary_obstacle(
    RgnNavigationEngine* engine,
    const RgnNavigationTemporaryObstacleObservation* observation,
    RgnNavigationTemporaryObstacleState* output_state);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_remove_temporary_obstacle(RgnNavigationEngine* engine, uint64_t obstacle_id);
/** @} */

/** A complete provider route owns leaf plans and explicit departures; composite plans have no
 * single curve. */
enum {
    RGN_MOTION_PLAN_INVALID = 0,
    RGN_MOTION_PLAN_CERTIFIED_GROUND = 1,
    RGN_MOTION_PLAN_MISSING_CORRIDOR = 2,
    RGN_MOTION_PLAN_REQUIRES_ACTION_SPLIT = 3,
    RGN_MOTION_PLAN_INCOMPATIBLE_BODY = 4,
    RGN_MOTION_PLAN_INVALID_CORRIDOR = 5,
    RGN_MOTION_PLAN_FITTING_FAILED = 6,
    RGN_MOTION_PLAN_COMPOSITE = 7,
    /** Curve certified against a retained provider snapshot; inspect its domain/revision. */
    RGN_MOTION_PLAN_CERTIFIED_PROVIDER = 8,
    /** Prepared storage failed admission; no executable path or segment. */
    RGN_MOTION_PLAN_BUDGET_EXCEEDED = 9,
    /** Requested discrete following; no smooth curve is claimed. */
    RGN_MOTION_PLAN_DISCRETE = 10
};

/** Stable fitter outcomes, independent of C++ enumeration ordinals. */
enum {
    RGN_TRAJECTORY_FITTING_NOT_ATTEMPTED = 0,
    RGN_TRAJECTORY_FITTING_SUCCESS = 1,
    RGN_TRAJECTORY_FITTING_INVALID_SETTINGS = 2,
    RGN_TRAJECTORY_FITTING_INVALID_PATH = 3,
    RGN_TRAJECTORY_FITTING_NO_COLLISION_FREE_CURVE = 4,
    RGN_TRAJECTORY_FITTING_SAMPLE_BUDGET_EXCEEDED = 5,
    RGN_TRAJECTORY_FITTING_CUSTOM_SMOOTHING_FAILED = 6
};

/** Immutable fitting outcome and domain-neutral identity of the constraint used for fitting.
 * A stamp on a failed fit is diagnostic information, NOT a certificate. When no constraint was
 * submitted, has_constraint_stamp and all identity fields are zero. Ground revision identifies
 * the surface-deviation policy; it is not the revision of the live Minecraft world.
 */
typedef struct RgnMotionPlanDiagnostics {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t fitting_status;
    uint32_t has_constraint_stamp;
    uint64_t constraint_domain;
    uint64_t constraint_source;
    uint64_t constraint_revision;
} RgnMotionPlanDiagnostics;

#define RGN_MOTION_PLAN_DIAGNOSTICS_INIT                                                           \
    {sizeof(RgnMotionPlanDiagnostics),                                                             \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_TRAJECTORY_FITTING_NOT_ATTEMPTED,                                                         \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}

/** Captures an independently owned immutable complete provider-route plan; caller destroys it. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_motion_plan(const RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* agent,
                                      RgnMotionPlan** output_plan);
/** Releases a captured plan, including its retained corridor. Null is accepted. */
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_motion_plan_destroy(RgnMotionPlan* plan);
/** Returns plan status and curve metadata. Discrete fallbacks have zero curve metadata. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_info(
    const RgnMotionPlan* plan, uint32_t* output_status, RgnNavigationTrajectoryInfo* output_curve);
/** Samples a certified curve; returns NOT_READY for a discrete fallback. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_sample(
    const RgnMotionPlan* plan, float distance, RgnNavigationTrajectorySample* output_sample);
/** Copies the original discrete path, preserving its metadata and query-owned corridor. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_plan_get_path(const RgnMotionPlan* plan, RgnNavigationPath** output_path);

/** Provider-local range within the captured plan's original path. */
typedef struct RgnMotionPlanSegmentInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t provider;
    uint64_t domain;
    uint64_t first_path_point;
    uint64_t last_path_point;
    uint32_t has_departure;
    uint32_t reserved;
} RgnMotionPlanSegmentInfo;

/** Explicit departure after a provider span; guidance and physics are never inferred from a curve.
 */
typedef struct RgnMotionPlanActionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t transition;
    uint64_t from_provider;
    uint64_t to_provider;
    uint64_t action;
    uint64_t user_data;
    uint64_t path_point_index;
    float traversal_cost;
    RgnNavigationTransitionMotion motion;
    RgnVec3 entry_direction;
    RgnVec3 exit_direction;
    float direction_tolerance_radians;
    float minimum_speed;
    float maximum_speed;
    float duration;
    RgnVec3 gravity;
    RgnVec3 takeoff;
    RgnVec3 landing;
    uint64_t guide_point_count;
    /** ABI 1.22 tail: zero for a registered transition; otherwise provider-local link provenance.
     * transition is zero for these links. The reference is NOT a global transition identifier. */
    uint64_t provider_domain;
    uint64_t provider_source;
    uint64_t provider_reference;
} RgnMotionPlanActionInfo;

#define RGN_MOTION_PLAN_SEGMENT_INFO_INIT                                                          \
    {sizeof(RgnMotionPlanSegmentInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0}
#define RGN_MOTION_PLAN_ACTION_INFO_INIT                                                           \
    {sizeof(RgnMotionPlanActionInfo),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     RGN_NAVIGATION_TRANSITION_UNCONSTRAINED,                                                      \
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
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_plan_get_segment_count(const RgnMotionPlan* plan, uint64_t* output_count);
/** Returns range metadata and an independently owned leaf capture. Both outputs are required. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_motion_plan_get_segment(const RgnMotionPlan* plan,
                            uint64_t index,
                            RgnMotionPlanSegmentInfo* output_info,
                            RgnMotionPlan** output_segment);
/** Returns NOT_READY for a segment with no departure. Accepts the ABI 1.20 prefix (152 bytes);
 * provider provenance is written only when the full ABI 1.22 tail fits in struct_size. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_departure(
    const RgnMotionPlan* plan, uint64_t index, RgnMotionPlanActionInfo* output_action);
/** Reads one immutable guide point, bounded by departure.guide_point_count. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_departure_guide_point(
    const RgnMotionPlan* plan, uint64_t segment_index, uint64_t point_index, RgnVec3* output_point);

/** Reads diagnostics without materializing samples or copying corridor geometry. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_motion_plan_get_diagnostics(
    const RgnMotionPlan* plan, RgnMotionPlanDiagnostics* output_diagnostics);

/** Immutable selected topology metadata. Path indices address the capturing path, not debug traces.
 * storage_bytes reports native payload capacity, excluding handles and allocator metadata.
 * A corridor describes geometry at query time; its presence does not certify a swept-agent curve.
 */
typedef enum RgnNavigationCorridorGeometry {
    RGN_NAVIGATION_CORRIDOR_SURFACE = 0,
    RGN_NAVIGATION_CORRIDOR_VOLUME = 1
} RgnNavigationCorridorGeometry;

typedef struct RgnNavigationCorridorInfo {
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
} RgnNavigationCorridorInfo;

#define RGN_NAVIGATION_CORRIDOR_INFO_INIT                                                          \
    {sizeof(RgnNavigationCorridorInfo),                                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
typedef struct RgnNavigationCorridorCell {
    uint64_t reference;
    uint64_t first_vertex;
    uint64_t boundary_vertex_count;
    uint64_t vertex_count;
    uint64_t first_triangle;
    uint64_t triangle_count;
    uint32_t transition;
    uint32_t reserved;
} RgnNavigationCorridorCell;

/** Three indices into the corridor vertex buffer, not into the source world's geometry. */
typedef struct RgnNavigationCorridorTriangle {
    uint64_t vertices[3];
} RgnNavigationCorridorTriangle;

/** Number of topology spans captured by a path. Zero means no topology evidence is available. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_get_corridor_count(const RgnNavigationPath* path, uint64_t* output);
/** Retains one immutable query snapshot without copying its buffers; caller destroys the handle.
 * Capture survives path/provider/Engine destruction and can be read concurrently, but must not
 * be destroyed concurrently with readers. Invalid ranges/data are rejected before publication. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_capture_corridor(
    const RgnNavigationPath* path, uint64_t index, RgnNavigationCorridor** output);
/** Releases a corridor capture; null is permitted. */
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_corridor_destroy(RgnNavigationCorridor* corridor);
/** Reads immutable metadata into an initialized output structure. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_corridor_get_info(
    const RgnNavigationCorridor* corridor, RgnNavigationCorridorInfo* output);
/** Copies exactly count vertices starting at first. Caller supplies count elements of storage.
 * Invalid ranges are rejected before writing anything; count zero permits a null output.
 * This contract also applies to copy_triangles and copy_cells. Work O(count), no native allocation.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_corridor_copy_vertices(
    const RgnNavigationCorridor* corridor, uint64_t first, uint64_t count, RgnVec3* output);
/** Bulk copies triangle indices; see copy_vertices for bounds, lifetime and output requirements. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_corridor_copy_triangles(const RgnNavigationCorridor* corridor,
                                       uint64_t first,
                                       uint64_t count,
                                       RgnNavigationCorridorTriangle* output);
/** Bulk copies ordered cells, including explicit transition flags; same contract as copy_vertices.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_corridor_copy_cells(const RgnNavigationCorridor* corridor,
                                   uint64_t first,
                                   uint64_t count,
                                   RgnNavigationCorridorCell* output);

/** Explicit registration target: semantic action, provider-local domain, or global transition. */
typedef uint32_t RgnNavigationActionTarget;
enum {
    RGN_ACTION_TARGET_ACTION = 0,
    RGN_ACTION_TARGET_DOMAIN = 1,
    RGN_ACTION_TARGET_TRANSITION = 2
};
/** Only these outcomes may be acknowledged. Cancellation and timeout remain native-owned. */
typedef uint32_t RgnNavigationActionOutcome;
enum {
    RGN_ACTION_SUCCEEDED = 0,
    RGN_ACTION_FAILED = 1
};
/** External execution policy. Positive capacity and finite positive timeout are required. */
typedef struct RgnNavigationActionPolicy {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t capacity;
    float timeout_seconds;
    uint32_t reserved;
    /** ABI 1.28 tail: success requires a fresh SUPPORTED state. Exactly 0 or 1. */
    uint32_t require_landing_support;
} RgnNavigationActionPolicy;
#define RGN_NAVIGATION_ACTION_POLICY_INIT                                                          \
    {sizeof(RgnNavigationActionPolicy),                                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     1,                                                                                            \
     RGN_CONFIG_RUNTIME_ACTION_TIMEOUT_SECONDS,                                                    \
     0,                                                                                            \
     0}
/** Identity and timing of an immutable pending action capture. Polling never advances time. */
/** Full-body action prediction outcomes. INTERRUPTED requires braking intent and a resting body. */
enum {
    RGN_DRIVEN_ACTION_RUNNING = 0,
    RGN_DRIVEN_ACTION_SUCCEEDED = 1,
    RGN_DRIVEN_ACTION_INTERRUPTED = 2
};
typedef struct RgnNavigationActionInfo {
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
} RgnNavigationActionInfo;
#define RGN_NAVIGATION_ACTION_INFO_INIT                                                            \
    {sizeof(RgnNavigationActionInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}
/** Independently owned immutable action snapshot; survives cancellation, replanning and Engine
 * destruction. */
typedef struct RgnNavigationAction RgnNavigationAction;
/** Mutate on the Engine owner thread. Existing registrations are not replaced, and active ones
 * cannot be removed. Registration does not grant an agent the action capability. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_register_external_action(RgnNavigationEngine* engine,
                                               RgnNavigationActionTarget target,
                                               uint64_t identity,
                                               const RgnNavigationActionPolicy* policy);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_unregister_external_action(
    RgnNavigationEngine* engine, RgnNavigationActionTarget target, uint64_t identity);
/** Captures metadata and exact plan endpoints atomically. NOT_READY means no pending external
 * action (including an unknown/stale agent). Output is null on failure. Caller must destroy it. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_capture_pending_action(const RgnNavigationEngine* engine,
                                             const RgnNavigationEngineHandle* agent,
                                             RgnNavigationAction** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_action_destroy(RgnNavigationAction* action);
/** Reads immutable data, including the full shared motion-envelope contract. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_action_get_info(const RgnNavigationAction* action,
                               RgnNavigationActionInfo* info,
                               RgnMotionPlanActionInfo* traversal);
/** Paged copy; first/count must fit the captured guide. Null output is allowed only for zero count.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_action_copy_guide_points(
    const RgnNavigationAction* action, uint64_t first, uint64_t count, RgnVec3* output);
/** Queues one result for the exact agent/request/execution; rejected acknowledgements return
 * INVALID_ARGUMENT. Next Engine update consumes it with fresh position; timeout and cancellation
 * have priority, and host success never bypasses Ground landing validation. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_complete_action(RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* agent,
                                      uint64_t execution,
                                      uint64_t request,
                                      RgnNavigationActionOutcome outcome);

/** ABI 1.36: per-provider query applicability. Bit i identifies C++ QueryFeature i.
 * Algorithm masks use bit (RgnNavigationSearchAlgorithm - 1).
 * Adapted features use the documented native backend semantics; zero masks mean unknown.
 * This descriptor does not replace validation of an individual body, world or request. */
enum {
    RGN_QUERY_FEATURE_HEURISTIC = 1U << 0U,
    RGN_QUERY_FEATURE_HEURISTIC_WEIGHT = 1U << 1U,
    RGN_QUERY_FEATURE_CONNECTIVITY = 1U << 2U,
    RGN_QUERY_FEATURE_EXPANSION_BUDGET = 1U << 3U,
    RGN_QUERY_FEATURE_PARTIAL_PATH = 1U << 4U,
    RGN_QUERY_FEATURE_AGENT_RADIUS = 1U << 5U,
    RGN_QUERY_FEATURE_CLEARANCE_PREFERENCE = 1U << 6U,
    RGN_QUERY_FEATURE_FIXED_TRAVERSAL_COST = 1U << 7U,
    RGN_QUERY_FEATURE_SLOPE_COST = 1U << 8U,
    RGN_QUERY_FEATURE_ACTION_COST = 1U << 9U,
    RGN_QUERY_FEATURE_SHORTCUT = 1U << 10U,
    RGN_QUERY_FEATURE_SUBDIVISION_SMOOTHING = 1U << 11U,
    RGN_QUERY_FEATURE_POST_PROCESS_COST_TOLERANCE = 1U << 12U,
    RGN_QUERY_FEATURE_CORRIDOR_SAMPLING = 1U << 13U,
    RGN_QUERY_FEATURE_CORRIDOR_CAPTURE = 1U << 14U,
    RGN_QUERY_FEATURE_TRAJECTORY_SPEED = 1U << 15U,
    RGN_QUERY_FEATURE_HIERARCHY = 1U << 16U,
    RGN_QUERY_FEATURE_KINEMATIC_LIMITS = 1U << 17U,
    RGN_QUERY_FEATURE_HEURISTIC_CALLBACK = 1U << 18U,
    RGN_QUERY_FEATURE_TRAVERSAL_COST_CALLBACK = 1U << 19U,
    RGN_QUERY_FEATURE_FILTER_CALLBACK = 1U << 20U,
    RGN_QUERY_FEATURE_OBSERVATION = 1U << 21U,
    RGN_QUERY_FEATURE_CANCELLATION = 1U << 22U,
    RGN_QUERY_FEATURE_DEADLINE = 1U << 23U,
    RGN_QUERY_FEATURE_SCRATCH_ADMISSION = 1U << 24U,
    RGN_QUERY_FEATURE_GENERIC_POLICY = 1U << 25U,
    RGN_QUERY_FEATURE_RETAINED_FINE_ROUTING = 1U << 26U,
};

typedef struct RgnQueryCapabilities {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t native_algorithms;
    uint32_t adapted_algorithms;
    uint64_t supported_features;
    uint64_t adapted_features;
    uint64_t unavailable_features;
} RgnQueryCapabilities;
#define RGN_QUERY_CAPABILITIES_INIT                                                                \
    {sizeof(RgnQueryCapabilities), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0}
/** Built-in backend profile; unknown domains and disabled backends return NOT_SUPPORTED. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_capabilities(uint64_t domain, RgnQueryCapabilities* output);
/** Resolves the actual registered provider, including custom-provider declarations. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_query_capabilities(const RgnNavigationEngine* engine,
                                         const RgnNavigationEngineHandle* region,
                                         RgnQueryCapabilities* output);

/** ABI 1.33: owned, domain-neutral inspection. Layer absence and truncation are explicit. */
typedef struct RgnNavigationInspection RgnNavigationInspection;
enum {
    RGN_INSPECTION_OCCUPIED_CELLS = 1U << 0U,
    RGN_INSPECTION_SURFACE = 1U << 1U,
    RGN_INSPECTION_REGIONS = 1U << 2U,
    RGN_INSPECTION_PARTITIONS = 1U << 3U,
    RGN_INSPECTION_LINKS = 1U << 4U,
    RGN_INSPECTION_ALL_LAYERS = 31U,
    RGN_INSPECTION_POINT = 0,
    RGN_INSPECTION_LINE = 1,
    RGN_INSPECTION_TRIANGLE = 2,
    RGN_INSPECTION_BOX = 3,
    RGN_INSPECTION_SUCCESS = 0,
    RGN_INSPECTION_INVALID_REQUEST = 1,
    RGN_INSPECTION_UNAVAILABLE = 2,
    RGN_INSPECTION_BUDGET_EXCEEDED = 3
};
typedef struct RgnInspectionSettings {
    uint32_t struct_size, struct_version;
    uint32_t layers, reserved;
    uint64_t maximum_primitives;
    uint64_t maximum_work_items, maximum_scratch_bytes;
} RgnInspectionSettings;
typedef struct RgnInspectionInfo {
    uint32_t struct_size, struct_version;
    uint32_t status, supported_layers, available_layers, truncated_layers;
    uint64_t domain, source, revision, reference_frame, frame_revision, primitive_count;
    uint64_t work_items;
} RgnInspectionInfo;
typedef struct RgnInspectionPrimitive {
    uint32_t struct_size, struct_version;
    uint32_t kind, layer;
    uint64_t reference, source;
    uint32_t region, reserved;
    RgnVec3 points[8];
} RgnInspectionPrimitive;
#define RGN_INSPECTION_SETTINGS_INIT                                                               \
    {sizeof(RgnInspectionSettings),                                                                \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_INSPECTION_ALL_LAYERS,                                                                    \
     0,                                                                                            \
     RGN_CONFIG_INSPECTION_CAPTURE_MAXIMUM_PRIMITIVES,                                             \
     RGN_CONFIG_INSPECTION_CAPTURE_MAXIMUM_WORK_ITEMS,                                             \
     RGN_CONFIG_INSPECTION_CAPTURE_MAXIMUM_SCRATCH_BYTES}
#define RGN_INSPECTION_INFO_INIT                                                                   \
    {sizeof(RgnInspectionInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
#define RGN_INSPECTION_PRIMITIVE_INIT                                                              \
    {                                                                                              \
        sizeof(RgnInspectionPrimitive), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, {{0, 0, 0}} \
    }
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_inspect(
    const RgnNavigationVolume*, const RgnInspectionSettings*, RgnNavigationInspection**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_ground_navigation_inspect(
    const RgnGroundNavigation*, const RgnInspectionSettings*, RgnNavigationInspection**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_inspect(const RgnNavigationEngine*,
                              const RgnNavigationEngineHandle*,
                              const RgnInspectionSettings*,
                              RgnNavigationInspection**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_inspection_destroy(RgnNavigationInspection*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_inspection_get_info(const RgnNavigationInspection*, RgnInspectionInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_inspection_get_primitive(
    const RgnNavigationInspection*, uint64_t, RgnInspectionPrimitive*);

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
struct RgnPluginPathRequest;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_write_result(
    const RgnNavigationPath* path, const struct RgnPluginPathRequest* request);

typedef struct RgnNavigationProvider RgnNavigationProvider;
struct RgnPluginProviderDescriptor;
struct RgnRetainedConstraint;
typedef struct RgnNavigationProviderSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    const struct RgnPluginProviderDescriptor* descriptor;
    void* user_data;
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
    /** Optional ABI 1.66 callbacks. Each result is owned and transfers to native.
     * path is borrowed only for capture; it must never be destroyed or retained by the host. */
    RgnNavigationStatus(RGN_NATIVE_CALL* inspect)(void*,
                                                  const RgnInspectionSettings*,
                                                  RgnNavigationInspection**);
    RgnNavigationStatus(RGN_NATIVE_CALL* capture_constraint)(void*,
                                                             const RgnNavigationPath*,
                                                             struct RgnRetainedConstraint**);
} RgnNavigationProviderSettings;
#define RGN_NAVIGATION_PROVIDER_SETTINGS_INIT                                                      \
    {sizeof(RgnNavigationProviderSettings),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_create(const RgnNavigationProviderSettings*, RgnNavigationProvider**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_provider_destroy(RgnNavigationProvider*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_find_path(
    const RgnNavigationProvider*, const RgnNavigationPathQuery*, RgnNavigationPath**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_add_provider(
    RgnNavigationEngine*, const RgnNavigationProvider*, RgnNavigationEngineRegionInfo*);

/** ABI 1.41: retained Volume planner extensions using the common plugin request/writer. */
typedef struct RgnNavigationPlanner RgnNavigationPlanner;
typedef struct RgnNavigationPlannerRegistry RgnNavigationPlannerRegistry;
struct RgnPluginPlannerDescriptor;
typedef struct RgnNavigationPlannerSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    const struct RgnPluginPlannerDescriptor* descriptor;
    void* user_data;
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnNavigationPlannerSettings;
#define RGN_NAVIGATION_PLANNER_SETTINGS_INIT                                                       \
    {sizeof(RgnNavigationPlannerSettings), RGN_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
/** Selects one built-in search; its algorithm takes precedence over the query selection. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_builtin(
    RgnNavigationSearchAlgorithm algorithm, RgnNavigationPlanner** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_create(
    const RgnNavigationPlannerSettings* settings, RgnNavigationPlanner** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_planner_destroy(RgnNavigationPlanner* planner);
/** Host planners read an immutable Volume snapshot and retain callback owners through return. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_find_path(const RgnNavigationPlanner* planner,
                                 const RgnNavigationVolume* volume,
                                 const RgnNavigationPathQuery* query,
                                 RgnNavigationPath** output);
/** Returns a RGN_SEARCH_* value, or zero for a host implementation. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_get_algorithm(
    const RgnNavigationPlanner* planner, RgnNavigationSearchAlgorithm* algorithm);
/** Copies UTF-8 bytes without a terminator; null output/capacity zero queries the byte count. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_copy_name(
    const RgnNavigationPlanner* planner, char* output, size_t capacity, size_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_registry_create(RgnNavigationPlannerRegistry** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_planner_registry_destroy(RgnNavigationPlannerRegistry* registry);
/** Handles encode index/generation and are meaningful only in their issuing registry. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_register(
    RgnNavigationPlannerRegistry* registry, const RgnNavigationPlanner* planner, uint64_t* handle);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_registry_unregister(RgnNavigationPlannerRegistry* registry, uint64_t handle);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_resolve(
    const RgnNavigationPlannerRegistry* registry, uint64_t handle, RgnNavigationPlanner** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_contains(
    const RgnNavigationPlannerRegistry* registry, uint64_t handle, uint32_t* found);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_planner_registry_get_count(
    const RgnNavigationPlannerRegistry* registry, uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_registry_clear(RgnNavigationPlannerRegistry* registry);

/* Included by native_api.h after its common value types. All buffers are counted;
 * creation copies them, capture owns them independently of the source path. */
typedef struct RgnNavigationPathDataOwner RgnNavigationPathDataOwner;

typedef struct RgnPathDataPoint {
    RgnVec3 position;
    RgnInt3 voxel;
    uint64_t volume;
    RgnVec3 direction, facing_direction;
    float clearance, curvature, recommended_speed;
    uint32_t reserved;
    uint64_t reference_frame;
} RgnPathDataPoint;

typedef struct RgnPathDataSample {
    RgnVec3 center;
    RgnInt3 voxel;
    float available_radius;
    uint32_t reserved;
    uint64_t volume, reference_frame;
} RgnPathDataSample;

typedef struct RgnPathDataRevision {
    uint64_t volume, revision;
} RgnPathDataRevision;

typedef struct RgnPathDataFrame {
    uint64_t frame, revision;
    RgnVec3 translation, forward, up;
    uint32_t reserved;
} RgnPathDataFrame;

typedef struct RgnPathDataPortal {
    uint64_t from, to;
    RgnVec3 exit, entry;
    float traversal_cost;
    uint32_t reserved;
    uint64_t user_data, path_point;
} RgnPathDataPortal;

typedef struct RgnPathDataDiscontinuity {
    uint64_t source, reference, entry_path_point, exit_path_point;
} RgnPathDataDiscontinuity;

typedef struct RgnPathDataSummary {
    float cost, length, minimum_clearance;
    uint32_t hierarchy_layer;
    uint64_t expanded_nodes, line_of_sight_checks, volume_revision, hierarchy_expanded_nodes;
    uint32_t hierarchy_fallback, reserved;
    uint64_t raw_point_count, final_point_count, shortcut_attempts, accepted_shortcuts;
    uint64_t smoothing_attempts, accepted_smooth_segments, validation_samples, reverted_to_raw_path;
} RgnPathDataSummary;

/** Full snapshot geometry. Spans may share a snapshot and select different cell ranges. */
typedef struct RgnPathDataSnapshot {
    uint64_t domain, source, revision, reference_frame, frame_revision;
    float baked_agent_radius, baked_agent_height, baked_vertical_resolution;
    uint32_t geometry;
    uint64_t vertex_count;
    const RgnVec3* vertices;
    uint64_t triangle_count;
    const RgnNavigationCorridorTriangle* triangles;
    uint64_t cell_count;
    const RgnNavigationCorridorCell* cells;
} RgnPathDataSnapshot;

typedef struct RgnPathDataSpan {
    const RgnPathDataSnapshot* snapshot;
    uint64_t first_cell, cell_count, first_path_point, last_path_point;
} RgnPathDataSpan;

/** Complete Path value, excluding query outcome and physical oracles (not Path fields).
 * Counters/identities are uint64; hierarchy_layer UINT32_MAX means no hierarchy.
 * Clearance may be +infinity; coordinates, costs and speeds must be finite.
 * Reserved fields must be zero, booleans exactly 0/1. A capture's pointers are
 * valid until its owner is destroyed; never modify or free them individually.
 * Create validates data structure, not collision safety or host executability. */
typedef struct RgnNavigationPathData {
    uint32_t struct_size, struct_version;
    RgnPathDataSummary summary;
    uint64_t point_count;
    const RgnPathDataPoint* points;
    uint64_t sample_count;
    const RgnPathDataSample* samples;
    uint64_t volume_revision_count;
    const RgnPathDataRevision* volume_revisions;
    uint64_t frame_revision_count;
    const RgnPathDataFrame* frame_revisions;
    uint64_t portal_count;
    const RgnPathDataPortal* portals;
    uint64_t span_count;
    const RgnPathDataSpan* spans;
    uint64_t discontinuity_count;
    const RgnPathDataDiscontinuity* discontinuities;
} RgnNavigationPathData;

/** Copies all input arrays and shares repeated snapshot pointers within this call.
 * Caller owns output path; failure leaves it null. Input lifetime ends on return. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_create_data(const RgnNavigationPathData*, RgnNavigationPath**);
/** Allocates an immutable copy of every field. Initialize output struct_size/version.
 * Owner survives source destruction. On failure owner is null and data is unchanged. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_capture_data(
    const RgnNavigationPath*, RgnNavigationPathData*, RgnNavigationPathDataOwner**);
/** Releases all captured buffers. Null permitted; no concurrent readers while destroying. */
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_path_data_destroy(RgnNavigationPathDataOwner*);

typedef struct RgnNavigationChunk RgnNavigationChunk;
typedef struct RgnNavigationStreaming RgnNavigationStreaming;
typedef struct RgnNavigationChunkLoadRequest RgnNavigationChunkLoadRequest;

typedef struct RgnNavigationStreamingSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_loaded_chunks;
    uint64_t memory_budget_bytes;
    float maximum_connection_gap;
    uint32_t reserved;
    const RgnNavigationEventStream* events;
} RgnNavigationStreamingSettings;

/** Retained synchronous loader. Complete the borrowed request once during load().
 * Hooks must not throw. Mutating the same streaming system from a callback is rejected.
 * Descriptor bounds and byte estimates describe the payload supplied by the host. */
typedef struct RgnNavigationChunkLoaderSettings {
    uint32_t struct_size, struct_version;
    uint64_t id;
    RgnAabb bounds;
    uint64_t estimated_bytes;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* load)(void*, RgnNavigationChunkLoadRequest*);
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnNavigationChunkLoaderSettings;

typedef struct RgnNavigationStreamingInvoker {
    uint64_t id;
    RgnVec3 position;
    float load_radius, unload_radius;
    uint32_t reserved;
} RgnNavigationStreamingInvoker;

typedef struct RgnNavigationStreamingStats {
    uint32_t struct_size, struct_version;
    uint64_t registered_chunks, loaded_chunks, loaded_volumes, estimated_loaded_bytes;
    uint64_t load_count, unload_count, failed_load_count;
} RgnNavigationStreamingStats;

/** Creates a chunk retaining the supplied Volume owners. No generated boundary data yet. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_chunk_create(
    const RgnNavigationVolume* const*, uint64_t count, RgnNavigationChunk**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_chunk_destroy(RgnNavigationChunk*);
/** Retains a payload immediately; caller may destroy its chunk handle before callback return.
 * Duplicate/invalid completion poisons this invocation; requests cannot escape the callback. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_load_complete(RgnNavigationChunkLoadRequest*, const RgnNavigationChunk*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_create(const RgnNavigationStreamingSettings*, RgnNavigationStreaming**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_streaming_destroy(RgnNavigationStreaming*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_register_chunk(
    RgnNavigationStreaming*, const RgnNavigationChunkLoaderSettings*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_unregister_chunk(RgnNavigationStreaming*, uint64_t id);
/** id must be zero on addition; returned identity is native-owned. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_add_invoker(
    RgnNavigationStreaming*, const RgnNavigationStreamingInvoker*, uint64_t* output_id);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_update_invoker(
    RgnNavigationStreaming*, const RgnNavigationStreamingInvoker*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_remove_invoker(RgnNavigationStreaming*, uint64_t id);
/** Native residency transaction. Individual loader failures are counters/events, not a failed
 * update; inability to publish required unloads returns BUILD_FAILED. Calls are serialized by
 * admission: overlapping or reentrant operations return NOT_READY instead of blocking. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_update(RgnNavigationStreaming*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_clear(RgnNavigationStreaming*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_get_stats(const RgnNavigationStreaming*, RgnNavigationStreamingStats*);
/** Null buffer/capacity zero queries count. Short buffers are rejected before writing. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_loaded_chunks(
    const RgnNavigationStreaming*, uint64_t* output, uint64_t capacity, uint64_t* count);
/** Captures the same immutable registry generation consumed by existing query/scheduler APIs. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_capture_snapshot(const RgnNavigationStreaming*, RgnNavigationSnapshot**);

typedef struct RgnNavigationWorldArchive RgnNavigationWorldArchive;

/** Borrowed input, either a synchronous callback or a contiguous immutable buffer (not both).
 * read returns SUCCESS with 0 bytes only at EOF; counts above capacity are rejected.
 * Do not mutate archive/chunk inputs from stream callbacks. Descriptors live only for the call. */
typedef struct RgnNavigationReadStream {
    uint32_t struct_size, struct_version;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* read)(void*, uint8_t*, uint64_t capacity, uint64_t* count);
    const uint8_t* data;
    uint64_t data_size;
} RgnNavigationReadStream;
/** Synchronous borrowed output. A successful callback must consume the entire buffer.
 * Native writes are buffered; callback data must be copied before returning. */
typedef struct RgnNavigationWriteStream {
    uint32_t struct_size, struct_version;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* write)(void*, const uint8_t*, uint64_t count);
} RgnNavigationWriteStream;
typedef struct RgnNavigationChunkLimits {
    uint32_t struct_size, struct_version;
    uint64_t maximum_volumes, maximum_boundary_voxels, maximum_adjacency_entries;
    uint64_t maximum_voxel_count, maximum_occupied_voxel_count;
} RgnNavigationChunkLimits;
typedef struct RgnNavigationWorldArchiveLimits {
    uint32_t struct_size, struct_version;
    uint64_t maximum_archive_bytes, maximum_chunks, maximum_deltas, maximum_delta_voxels;
    RgnNavigationChunkLimits chunk_limits;
} RgnNavigationWorldArchiveLimits;

typedef struct RgnNavigationChunkBuildSettings {
    uint32_t struct_size, struct_version;
    float maximum_connection_gap;
    uint32_t reserved;
    uint64_t maximum_boundary_voxels_per_chunk;
    uint64_t maximum_neighbours_per_voxel;
    uint64_t worker_count;
} RgnNavigationChunkBuildSettings;
typedef struct RgnNavigationChunkBuildStats {
    uint32_t struct_size, struct_version;
    uint64_t chunks, chunks_evaluated, chunks_rebuilt, chunks_reused, volumes;
    uint64_t boundary_voxels, connections, spatial_buckets, candidate_pairs_tested, workers_used;
} RgnNavigationChunkBuildStats;
typedef struct RgnNavigationChunkUpdateStats {
    uint32_t struct_size, struct_version;
    uint64_t volumes_touched, voxels_changed, hierarchy_nodes_touched;
} RgnNavigationChunkUpdateStats;
typedef struct RgnNavigationWorldDeltaStats {
    uint32_t struct_size, struct_version;
    uint64_t deltas_applied, volumes_touched, voxels_changed, hierarchy_nodes_touched;
} RgnNavigationWorldDeltaStats;

typedef struct RgnNavigationChunkInfo {
    uint32_t struct_size, struct_version;
    uint64_t volume_count, boundary_count;
    RgnAabb bounds;
    uint32_t has_bounds, reserved;
} RgnNavigationChunkInfo;
typedef struct RgnNavigationChunkAdjacentVoxel {
    uint64_t volume, spatial_code;
} RgnNavigationChunkAdjacentVoxel;
typedef struct RgnNavigationChunkBoundaryVoxel {
    uint64_t spatial_code, volume_index;
    uint32_t layer, boundary_faces, navigable, reserved;
    uint64_t adjacency_count;
    const RgnNavigationChunkAdjacentVoxel* adjacent;
} RgnNavigationChunkBoundaryVoxel;

typedef struct RgnNavigationWorldChunkRecord {
    uint64_t id, estimated_bytes;
    RgnNavigationChunk* data;
} RgnNavigationWorldChunkRecord;
typedef struct RgnNavigationWorldDelta {
    uint64_t sequence, chunk;
    RgnAabb bounds;
    uint64_t occupied_count;
    const RgnInt3* occupied;
} RgnNavigationWorldDelta;
typedef struct RgnNavigationWorldArchiveInfo {
    uint32_t struct_size, struct_version;
    uint64_t chunk_count, delta_count;
} RgnNavigationWorldArchiveInfo;

/** Native chunk stream codecs; data/limits are borrowed, returned chunks are owned. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_chunk_read(
    const RgnNavigationReadStream*, const RgnNavigationChunkLimits*, RgnNavigationChunk**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_write(const RgnNavigationChunk*, const RgnNavigationWriteStream*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_get_info(const RgnNavigationChunk*, RgnNavigationChunkInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_get_volume(const RgnNavigationChunk*, uint64_t index, RgnNavigationVolume**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_add_volume(RgnNavigationChunk*, const RgnNavigationVolume*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_clear_volumes(RgnNavigationChunk*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_chunk_set_boundaries(
    RgnNavigationChunk*, const RgnNavigationChunkBoundaryVoxel*, uint64_t count);
/** Null adjacency buffer/capacity zero reads metadata. Otherwise copies every adjacency entry
 * into caller storage and sets output.adjacent to that storage. Short buffers change no output. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_get_boundary(const RgnNavigationChunk*,
                                  uint64_t index,
                                  RgnNavigationChunkBoundaryVoxel*,
                                  RgnNavigationChunkAdjacentVoxel* adjacency,
                                  uint64_t capacity);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_chunk_replace_occupied(RgnNavigationChunk*,
                                      const RgnAabb*,
                                      const RgnInt3*,
                                      uint64_t count,
                                      RgnNavigationChunkUpdateStats*);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_create(RgnNavigationWorldArchive**);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_world_archive_destroy(RgnNavigationWorldArchive*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_read(const RgnNavigationReadStream*,
                                  const RgnNavigationWorldArchiveLimits*,
                                  RgnNavigationWorldArchive**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_write(
    const RgnNavigationWorldArchive*, const RgnNavigationWriteStream*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_add_chunk(
    RgnNavigationWorldArchive*, const RgnNavigationWorldChunkRecord*);
/** Initializes an empty generated archive, or incrementally replaces records when rebuild=1.
 * Native preparation works on copies. No partial prepared generation is published on failure. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_prepare(RgnNavigationWorldArchive*,
                                     const RgnNavigationWorldChunkRecord*,
                                     uint64_t count,
                                     const RgnNavigationChunkBuildSettings*,
                                     uint32_t rebuild,
                                     RgnNavigationChunkBuildStats*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_add_delta(RgnNavigationWorldArchive*, const RgnNavigationWorldDelta*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_apply_deltas(
    RgnNavigationWorldArchive*, RgnNavigationWorldDeltaStats*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_install(const RgnNavigationWorldArchive*, RgnNavigationStreaming*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_clear(RgnNavigationWorldArchive*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_get_info(
    const RgnNavigationWorldArchive*, RgnNavigationWorldArchiveInfo*);
/** Returns an independently owned chunk handle in output.data. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_get_chunk(
    const RgnNavigationWorldArchive*, uint64_t index, RgnNavigationWorldChunkRecord*);
/** Null coordinates/capacity zero reads metadata. Otherwise copies the complete occupied list;
 * insufficient capacity leaves output untouched. output.occupied refers to caller storage. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_get_delta(const RgnNavigationWorldArchive*,
                                       uint64_t index,
                                       RgnNavigationWorldDelta*,
                                       RgnInt3* coordinates,
                                       uint64_t capacity);

typedef struct RgnNavigationConnectivityGraph RgnNavigationConnectivityGraph;
typedef struct RgnNavigationCoarseRoute RgnNavigationCoarseRoute;
typedef struct RgnNavigationTopologyNode {
    uint64_t id;
    RgnAabb bounds;
} RgnNavigationTopologyNode;
typedef struct RgnNavigationTopologyPortal {
    uint64_t from, to;
    RgnVec3 exit, entry;
    float traversal_cost;
    uint32_t reserved;
    uint64_t user_data;
} RgnNavigationTopologyPortal;
enum {
    RGN_CONNECTIVITY_GEOMETRIC = 0,
    RGN_CONNECTIVITY_EXPLICIT = 1,
    RGN_CONNECTIVITY_WEIGHTED = 2
};
/** GEOMETRIC generates portals using maximum_connection_gap. EXPLICIT accepts
 * directed portals and adds geometry to traversal_cost. WEIGHTED accepts portals
 * whose traversal_cost is the complete objective, without adding geometry.
 * Both explicit modes require maximum_connection_gap=0. CBS always measures
 * physical traversal time from geometry and agent speed, independently of costs. */
typedef struct RgnNavigationConnectivityInput {
    uint32_t struct_size, struct_version;
    float maximum_connection_gap;
    uint32_t mode;
    uint64_t node_count;
    const RgnNavigationTopologyNode* nodes;
    uint64_t portal_count;
    const RgnNavigationTopologyPortal* portals;
} RgnNavigationConnectivityInput;
typedef struct RgnNavigationTopologyInfo {
    uint32_t struct_size, struct_version;
    uint64_t node_count, portal_count, generation;
} RgnNavigationTopologyInfo;
typedef struct RgnNavigationCoarseRouteInfo {
    uint32_t struct_size, struct_version;
    uint64_t node_count, portal_count, generation;
    float estimated_cost;
    uint32_t reserved;
} RgnNavigationCoarseRouteInfo;
/** Coarse routing is based on registered bounds, regardless of residency. It is not a fine path.
 * Successful output is owned and independent of subsequent topology changes. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_route(
    const RgnNavigationStreaming*, const RgnVec3*, const RgnVec3*, RgnNavigationCoarseRoute**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_create(RgnNavigationConnectivityGraph**);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_connectivity_destroy(RgnNavigationConnectivityGraph*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_connectivity_rebuild(
    RgnNavigationConnectivityGraph*, const RgnNavigationConnectivityInput*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_clear(RgnNavigationConnectivityGraph*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_connectivity_get_info(
    const RgnNavigationConnectivityGraph*, RgnNavigationTopologyInfo*);
/** Range getters validate before writing. Serialize a multi-call graph inspection against rebuild.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_copy_nodes(const RgnNavigationConnectivityGraph*,
                                       uint64_t first,
                                       uint64_t count,
                                       RgnNavigationTopologyNode*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_copy_portals(const RgnNavigationConnectivityGraph*,
                                         uint64_t first,
                                         uint64_t count,
                                         RgnNavigationTopologyPortal*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_route_nodes(const RgnNavigationConnectivityGraph*,
                                        uint64_t start,
                                        uint64_t goal,
                                        RgnNavigationCoarseRoute**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_route_points(const RgnNavigationConnectivityGraph*,
                                         const RgnVec3*,
                                         const RgnVec3*,
                                         RgnNavigationCoarseRoute**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_coarse_route_destroy(RgnNavigationCoarseRoute*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_coarse_route_get_info(
    const RgnNavigationCoarseRoute*, RgnNavigationCoarseRouteInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_coarse_route_copy_nodes(
    const RgnNavigationCoarseRoute*, uint64_t first, uint64_t count, uint64_t*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_coarse_route_copy_portals(
    const RgnNavigationCoarseRoute*, uint64_t first, uint64_t count, RgnNavigationTopologyPortal*);

/** Native Surface residency. Callbacks are retained; same-owner reentrancy is rejected. */
typedef struct RgnSurfaceStreaming RgnSurfaceStreaming;
typedef struct RgnSurfaceLoadRequest RgnSurfaceLoadRequest;

/** Automatic inter-provider topology policy. An action labels a transition; it does not execute it.
 */
typedef struct RgnNavigationTransitionGenerationSettings {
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
} RgnNavigationTransitionGenerationSettings;
#define RGN_NAVIGATION_TRANSITION_GENERATION_SETTINGS_INIT                                         \
    {sizeof(RgnNavigationTransitionGenerationSettings),                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_TRANSITION_MAXIMUM_GAP,                                                    \
     RGN_CONFIG_RUNTIME_TRANSITION_ENDPOINT_INSET,                                                 \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_TRANSITION_COST_PER_UNIT,                                                  \
     RGN_CONFIG_RUNTIME_TRANSITION_MAXIMUM_PROVIDER_PAIRS,                                         \
     RGN_CONFIG_RUNTIME_TRANSITION_MAXIMUM_GENERATED_TRANSITIONS,                                  \
     0,                                                                                            \
     1,                                                                                            \
     1,                                                                                            \
     1,                                                                                            \
     0}

typedef struct RgnSurfaceStreamingSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_loaded_tiles;
    uint64_t memory_budget_bytes;
    RgnNavigationTransitionGenerationSettings transitions;
} RgnSurfaceStreamingSettings;
#define RGN_SURFACE_STREAMING_SETTINGS_INIT                                                        \
    {sizeof(RgnSurfaceStreamingSettings),                                                          \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_SURFACE_STREAMING_MAXIMUM_LOADED_TILES,                                            \
     RGN_CONFIG_SURFACE_STREAMING_MEMORY_BUDGET_BYTES,                                             \
     RGN_NAVIGATION_TRANSITION_GENERATION_SETTINGS_INIT}

/** Load request is borrowed for one callback. complete copies the geometry; no host pointer
 * escapes. */
typedef struct RgnSurfaceTileSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t id;
    RgnAabb bounds;
    uint64_t estimated_bytes;
    RgnSurfaceNavigationSettings build;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* load)(void*, RgnSurfaceLoadRequest*);
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnSurfaceTileSettings;
#define RGN_SURFACE_TILE_SETTINGS_INIT                                                             \
    {sizeof(RgnSurfaceTileSettings),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     0,                                                                                            \
     RGN_SURFACE_NAVIGATION_SETTINGS_INIT,                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL,                                                                                         \
     NULL}

typedef struct RgnSurfaceStreamingStats {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t registered_tiles;
    uint64_t loaded_tiles;
    uint64_t loaded_bytes;
    uint64_t load_count;
    uint64_t unload_count;
    uint64_t rebuild_count;
    uint64_t failed_build_count;
} RgnSurfaceStreamingStats;
#define RGN_SURFACE_STREAMING_STATS_INIT                                                           \
    {sizeof(RgnSurfaceStreamingStats), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}

typedef struct RgnSurfaceProjection {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t patch;
    RgnVec3 position;
    RgnVec3 normal;
    float distance;
    uint32_t found;
} RgnSurfaceProjection;
#define RGN_SURFACE_PROJECTION_INIT                                                                \
    {sizeof(RgnSurfaceProjection), RGN_NATIVE_STRUCT_VERSION_1, 0, {0, 0, 0}, {0, 0, 0}, 0, 0}

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_create(
    const RgnSurfaceStreamingSettings* settings, RgnSurfaceStreaming** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_surface_streaming_destroy(RgnSurfaceStreaming* stream);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_register(RgnSurfaceStreaming* stream, const RgnSurfaceTileSettings* settings);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_unregister(RgnSurfaceStreaming* stream, uint64_t id);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_add_invoker(
    RgnSurfaceStreaming* stream, const RgnNavigationStreamingInvoker* invoker, uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_update_invoker(
    RgnSurfaceStreaming* stream, const RgnNavigationStreamingInvoker* invoker);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_remove_invoker(RgnSurfaceStreaming* stream, uint64_t id);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_update(RgnSurfaceStreaming* stream);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_clear(RgnSurfaceStreaming* stream);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_rebuild(
    RgnSurfaceStreaming* stream, uint64_t id, const RgnTriangle* triangles, uint64_t count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_find_path(const RgnSurfaceStreaming* stream,
                                const RgnNavigationPathQuery* query,
                                RgnNavigationPath** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_project(
    const RgnSurfaceStreaming* stream, const RgnVec3* point, RgnSurfaceProjection* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_tile(
    const RgnSurfaceStreaming* stream, uint64_t id, RgnNavigationProvider** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_surface_streaming_stats(const RgnSurfaceStreaming* stream, RgnSurfaceStreamingStats* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_load_complete(
    RgnSurfaceLoadRequest* request, const RgnTriangle* triangles, uint64_t count);
typedef struct RgnPluginVolumeView RgnPluginVolumeView;

/// Captures immutable query data. The provider survives mutations and destruction of the volume.
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_capture_provider(
    const RgnNavigationVolume* volume, RgnNavigationProvider** output);
/// Borrows read-only voxels until provider destruction. Non-volume providers return NOT_SUPPORTED.
/// The output must have its size/version initialized with the plugin view contract.
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_volume_view(
    const RgnNavigationProvider* provider, RgnPluginVolumeView* output);

typedef struct RgnNavigationResolution RgnNavigationResolution;
typedef struct RgnResolutionSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_regions;
    float maximum_connection_gap;
    uint32_t reject_overlaps;
} RgnResolutionSettings;
#define RGN_RESOLUTION_SETTINGS_INIT                                                               \
    {sizeof(RgnResolutionSettings),                                                                \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_VOLUME_RESOLUTION_MAXIMUM_REGIONS,                                                 \
     RGN_CONFIG_VOLUME_RESOLUTION_MAXIMUM_CONNECTION_GAP,                                          \
     1}
typedef struct RgnResolutionRegion {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnNavigationVolumeCreateInfo volume;
    const char* name;
    uint64_t name_length;
} RgnResolutionRegion;
#define RGN_RESOLUTION_REGION_INIT                                                                 \
    {sizeof(RgnResolutionRegion),                                                                  \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT,                                                       \
     NULL,                                                                                         \
     0}
typedef uint32_t RgnResolutionBuildStatus;
enum {
    RGN_RESOLUTION_SUCCESS = 0,
    RGN_RESOLUTION_INVALID_REGION = 1,
    RGN_RESOLUTION_OVERLAPPING_REGIONS = 2,
    RGN_RESOLUTION_REGION_BUDGET_EXCEEDED = 3,
    RGN_RESOLUTION_BUILD_FAILED = 4
};
typedef struct RgnResolutionBuildResult {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnResolutionBuildStatus status;
    uint32_t reserved;
    uint64_t built_regions;
    char message[256];
} RgnResolutionBuildResult;
#define RGN_RESOLUTION_BUILD_RESULT_INIT                                                           \
    {sizeof(RgnResolutionBuildResult),                                                             \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_RESOLUTION_INVALID_REGION,                                                                \
     0,                                                                                            \
     0,                                                                                            \
     {0}}
typedef struct RgnResolutionInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t region_count;
    uint64_t generation;
} RgnResolutionInfo;
#define RGN_RESOLUTION_INFO_INIT {sizeof(RgnResolutionInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0}
/// Operations are serialized per owner. Build failures preserve the previous publication.
/// Build returns SUCCESS when the result record is valid; inspect its separate build status.
/// Region names are length-delimited UTF-8. A zero-capacity region read reports required length;
/// otherwise capacity must hold name_length bytes (no terminating NUL is written).
/// Providers retain immutable generations independently of rebuild, clear and destruction.

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_resolution_create(RgnNavigationResolution** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_resolution_destroy(RgnNavigationResolution* resolution);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_resolution_build(RgnNavigationResolution* resolution,
                                const RgnTriangle* triangles,
                                uint64_t triangle_count,
                                const RgnResolutionRegion* regions,
                                uint64_t region_count,
                                const RgnResolutionSettings* settings,
                                RgnResolutionBuildResult* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_resolution_find_path(const RgnNavigationResolution* resolution,
                                    const RgnNavigationPathQuery* query,
                                    RgnNavigationPath** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_resolution_clear(RgnNavigationResolution* resolution);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_resolution_info(
    const RgnNavigationResolution* resolution, RgnResolutionInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_resolution_region(const RgnNavigationResolution* resolution,
                                 uint64_t index,
                                 RgnResolutionRegion* output,
                                 char* name,
                                 uint64_t capacity);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_resolution_provider(
    const RgnNavigationResolution* resolution, uint64_t index, RgnNavigationProvider** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_resolution_provider_at(const RgnNavigationResolution* resolution,
                                      const RgnVec3* point,
                                      RgnNavigationProvider** output);

/** ABI 1.55: immutable semantic generations and native shared query policies.
 * Modifier costs are [1,15], flags compose with OR and costs with max.
 * Policies sample directed-edge destinations in the provider frame; they are not swept obstacles.
 * Snapshots/policies survive mutation and destruction of their source store. */
typedef struct RgnNavigationModifiers RgnNavigationModifiers;
typedef struct RgnModifierSnapshot RgnModifierSnapshot;
typedef struct RgnModifierVolume {
    uint32_t struct_size, struct_version;
    uint64_t id;
    RgnAabb bounds;
    float cost_multiplier;
    uint32_t usage_flags, enabled, reserved;
} RgnModifierVolume;
#define RGN_MODIFIER_VOLUME_INIT                                                                   \
    {sizeof(RgnModifierVolume),                                                                    \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     1.F,                                                                                          \
     0,                                                                                            \
     1,                                                                                            \
     0}
typedef struct RgnUsagePolicy {
    uint32_t struct_size, struct_version, allowed, required, blocked;
} RgnUsagePolicy;
#define RGN_USAGE_POLICY_INIT                                                                      \
    {sizeof(RgnUsagePolicy), RGN_NATIVE_STRUCT_VERSION_1, UINT32_MAX, 0, 0}
typedef struct RgnModifierSnapshotInfo {
    uint32_t struct_size, struct_version;
    uint64_t revision, count;
} RgnModifierSnapshotInfo;
#define RGN_MODIFIER_SNAPSHOT_INFO_INIT                                                            \
    {sizeof(RgnModifierSnapshotInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_create(uint64_t maximum_history, RgnNavigationModifiers** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_modifiers_destroy(RgnNavigationModifiers* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifiers_add(
    RgnNavigationModifiers* value, const RgnModifierVolume* modifier, uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_update(RgnNavigationModifiers* value, const RgnModifierVolume* modifier);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_remove(RgnNavigationModifiers* value, uint64_t id);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_clear(RgnNavigationModifiers* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_revision(const RgnNavigationModifiers* value, uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifiers_path_affected(const RgnNavigationModifiers* value,
                                       const RgnNavigationPath* path,
                                       uint64_t since_revision,
                                       uint32_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifiers_snapshot(
    const RgnNavigationModifiers* value, RgnModifierSnapshot** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_modifier_snapshot_destroy(RgnModifierSnapshot* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_info(
    const RgnModifierSnapshot* value, RgnModifierSnapshotInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_volume(
    const RgnModifierSnapshot* value, uint64_t index, RgnModifierVolume* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_modifier_snapshot_sample(
    const RgnModifierSnapshot* value, const RgnVec3* point, uint32_t* usage, float* cost);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_modifier_snapshot_policy(const RgnModifierSnapshot* value,
                                        const RgnUsagePolicy* policy,
                                        RgnNavigationQueryPolicy** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_policy_retain(
    const RgnNavigationQueryPolicy* value, RgnNavigationQueryPolicy** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_policy_evaluate(
    const RgnNavigationQueryPolicy* value, const RgnQueryPolicyContext* context, float* output);

/** ABI 1.56: shared admission ledger and autonomous dynamic voxel ownership.
 * The ledger admits owner/voxel storage, not all Volume publication scratch or process RSS.
 * Null budget disables admission. Occlusions retain the Volume and budget state independently.
 * clear() must succeed for immediate removal confirmation; destruction retains native deferred
 * cleanup semantics on allocation failure. Serialize operations and destruction of each owner. */
typedef RgnAvoidanceShape RgnNavigationShape;
typedef struct RgnRetainedBudget RgnRetainedBudget;
typedef struct RgnNavigationOcclusion RgnNavigationOcclusion;
typedef struct RgnRetainedBudgetInfo {
    uint32_t struct_size, struct_version;
    uint64_t maximum_bytes, used_bytes;
} RgnRetainedBudgetInfo;
typedef struct RgnOcclusionInfo {
    uint32_t struct_size, struct_version;
    uint64_t volume_id, voxel_count;
} RgnOcclusionInfo;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_retained_budget_create(uint64_t maximum_bytes, RgnRetainedBudget** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_retained_budget_destroy(RgnRetainedBudget* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_retained_budget_info(const RgnRetainedBudget* value, RgnRetainedBudgetInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_create(const RgnNavigationVolume* volume,
                                const RgnRetainedBudget* budget,
                                RgnNavigationOcclusion** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_occlusion_destroy(RgnNavigationOcclusion* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_occlusion_update(
    RgnNavigationOcclusion* value, const RgnInt3* voxels, uint64_t count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_update_shape(RgnNavigationOcclusion* value,
                                      const RgnNavigationShape* shape,
                                      const RgnMotionTransform* transform,
                                      uint64_t maximum_voxel_tests);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_clear(RgnNavigationOcclusion* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_occlusion_info(const RgnNavigationOcclusion* value, RgnOcclusionInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_occlusion_copy_voxels(
    const RgnNavigationOcclusion* value, RgnInt3* output, uint64_t capacity, uint64_t* count);

/** ABI 1.57: direct provider contracts and independently retained immutable oracles.
 * No domain capabilities are inferred. A missing constraint reports NOT_SUPPORTED.
 * Estimate query failures are data (RgnEstimateInfo.status); ABI failures return a status.
 * Inspection uses the existing explicit availability/status contract. */
typedef struct RgnRetainedConstraint RgnRetainedConstraint;
typedef struct RgnNavigationEstimate RgnNavigationEstimate;
typedef struct RgnProviderInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t domain;
    RgnAabb bounds;
    uint64_t revision;
    uint64_t query_revision;
    uint32_t valid;
    uint32_t has_query_revision;
} RgnProviderInfo;
/** Exact PathStatus values shared by estimates and route repair. */
typedef enum RgnPathResultStatus {
    RGN_PATH_SUCCESS = 0,
    RGN_PATH_PARTIAL = 1,
    RGN_PATH_NO_PATH = 2,
    RGN_PATH_INVALID_REQUEST = 3,
    RGN_PATH_BUDGET_EXCEEDED = 4,
    RGN_PATH_STALE_VOLUME = 5,
    RGN_PATH_CANCELLED = 6,
    RGN_PATH_TIMED_OUT = 7
} RgnPathResultStatus;
typedef struct RgnEstimateInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t status;
    float cost;
    RgnVec3 endpoint;
    float endpoint_projection_tolerance;
    uint32_t has_path;
    uint32_t reserved;
} RgnEstimateInfo;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_info(const RgnNavigationProvider* value, RgnProviderInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_query_capabilities(
    const RgnNavigationProvider* value, RgnQueryCapabilities* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_inspect(const RgnNavigationProvider* value,
                                const RgnInspectionSettings* settings,
                                RgnNavigationInspection** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_capture_constraint(const RgnNavigationProvider* value,
                                           const RgnNavigationPath* path,
                                           RgnRetainedConstraint** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_constraint_destroy(RgnRetainedConstraint* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_stamp(
    const RgnRetainedConstraint* value, RgnTrajectoryConstraintStamp* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_contains(
    const RgnRetainedConstraint* value, const RgnVec3* point, uint32_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_constraint_permits_segment(const RgnRetainedConstraint* value,
                                          const RgnVec3* start,
                                          const RgnVec3* end,
                                          float radius,
                                          uint32_t* output);
/** ABI 1.133: one query and an explicit refusal reason; output is unchanged on failure.
 * Unknown legacy refusals remain unclassified, never a geometric retry permission. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_constraint_classify_segment(const RgnRetainedConstraint*,
                                           const RgnVec3*,
                                           const RgnVec3*,
                                           float,
                                           RgnTrajectorySegmentStatus*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_constraint_preferred_room(const RgnRetainedConstraint* value,
                                         const RgnVec3* point,
                                         float radius,
                                         float horizon,
                                         float* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_estimate(const RgnNavigationProvider* value,
                                 const RgnNavigationPathQuery* query,
                                 RgnNavigationEstimate** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_estimate_destroy(RgnNavigationEstimate* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_estimate_info(const RgnNavigationEstimate* value, RgnEstimateInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_estimate_path(const RgnNavigationEstimate* value, RgnNavigationPath** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_estimate_message(
    const RgnNavigationEstimate* value, char* output, uint64_t capacity, uint64_t* count);

/** Borrowed callback view; keep the owner alive and serialize its destruction throughout use. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_callbacks(
    const RgnRetainedConstraint* value, RgnTrajectoryConstraint* output);
/** ABI 1.58: bounded native repair of single-volume routes; topology/actions are refused. */
typedef struct RgnNavigationReplan RgnNavigationReplan;
typedef enum RgnReplanLevel {
    RGN_REPLAN_LOCAL_AVOIDANCE = 0,
    RGN_REPLAN_PARTIAL_REPLAN = 1,
    RGN_REPLAN_FULL_REPLAN = 2,
    RGN_REPLAN_FAILED = 3
} RgnReplanLevel;
typedef struct RgnReplanSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_validated_segments;
    uint64_t maximum_repair_candidates;
    uint32_t enable_partial_replan;
    uint32_t reserved;
} RgnReplanSettings;
#define RGN_REPLAN_SETTINGS_INIT                                                                   \
    {sizeof(RgnReplanSettings),                                                                    \
     1,                                                                                            \
     RGN_CONFIG_PLANNING_REPAIR_MAXIMUM_VALIDATED_SEGMENTS,                                        \
     RGN_CONFIG_PLANNING_REPAIR_MAXIMUM_REPAIR_CANDIDATES,                                         \
     RGN_CONFIG_PLANNING_REPAIR_ENABLE_PARTIAL_REPLAN,                                             \
     0}
typedef struct RgnReplanInfo {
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
} RgnReplanInfo;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_volume_repair(const RgnNavigationVolume* volume,
                             const RgnNavigationPath* path,
                             const RgnNavigationPathQuery* query,
                             const RgnReplanSettings* settings,
                             RgnNavigationReplan** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_replan_destroy(RgnNavigationReplan* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_replan_info(const RgnNavigationReplan* value, RgnReplanInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_replan_path(const RgnNavigationReplan* value, RgnNavigationPath** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_replan_message(
    const RgnNavigationReplan* value, char* output, uint64_t capacity, uint64_t* count);

/** ABI 1.59: revisioned semantic areas; captured policies use the shared spatial contract. */
typedef struct RgnSemanticLayer RgnSemanticLayer;
typedef struct RgnSemanticSnapshot RgnSemanticSnapshot;
typedef enum RgnSemanticKind {
    RGN_SEMANTIC_NONE = 0,
    RGN_SEMANTIC_DOOR = 1,
    RGN_SEMANTIC_STAIRS = 2,
    RGN_SEMANTIC_WATER = 3,
    RGN_SEMANTIC_ROAD = 4,
    RGN_SEMANTIC_AIR = 5,
    RGN_SEMANTIC_VENT = 6,
    RGN_SEMANTIC_COVER = 7,
    RGN_SEMANTIC_DANGER = 8,
    RGN_SEMANTIC_RESTRICTED = 9
} RgnSemanticKind;
typedef struct RgnSemanticArea {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t id;
    RgnAabb bounds;
    uint64_t action;
    uint64_t user_data;
    uint32_t semantic;
    float traversal_cost_multiplier;
    int32_t priority;
    uint32_t blocked;
} RgnSemanticArea;
/** No header: bulk output records contain a versioned area and its path point index. */
typedef struct RgnSemanticAnnotation {
    uint64_t path_point_index;
    RgnSemanticArea area;
} RgnSemanticAnnotation;
typedef struct RgnSemanticPolicySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t allowed_semantics_mask;
    uint32_t allow_blocked_areas;
} RgnSemanticPolicySettings;
#define RGN_SEMANTIC_POLICY_SETTINGS_INIT                                                          \
    {sizeof(RgnSemanticPolicySettings), RGN_NATIVE_STRUCT_VERSION_1, UINT32_MAX, 0}
/** put: id zero adds; nonzero updates an existing area. No match returns NOT_READY.
 * Snapshots own coherent generations; policies retain them. resolve/find return NOT_READY
 * on absence. annotate uses a sizing call (null output, capacity zero); insufficient capacity
 * returns BUDGET_EXCEEDED without partial writes. All owners require their destroy function. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_create(RgnSemanticLayer** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_semantic_destroy(RgnSemanticLayer* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_put(RgnSemanticLayer* value, const RgnSemanticArea* area, uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_remove(RgnSemanticLayer* value, uint64_t id);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_clear(RgnSemanticLayer* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_revision(const RgnSemanticLayer* value, uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_snapshot(const RgnSemanticLayer* value, RgnSemanticSnapshot** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_semantic_snapshot_destroy(RgnSemanticSnapshot* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_info(
    const RgnSemanticSnapshot* value, uint64_t* revision, uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_area(
    const RgnSemanticSnapshot* value, uint64_t index, RgnSemanticArea* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_find(
    const RgnSemanticSnapshot* value, uint64_t id, RgnSemanticArea* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_semantic_snapshot_resolve(
    const RgnSemanticSnapshot* value, const RgnVec3* point, RgnSemanticArea* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_snapshot_annotate(const RgnSemanticSnapshot* value,
                                          const RgnNavigationPath* path,
                                          RgnSemanticAnnotation* output,
                                          uint64_t capacity,
                                          uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_semantic_snapshot_policy(const RgnSemanticSnapshot* value,
                                        const RgnSemanticPolicySettings* settings,
                                        RgnNavigationQueryPolicy** output);

/** ABI 1.60: native read-only Volume spatial queries. The direct-volume owner observes
 * edits (serialize queries and mutation); the provider owner retains its captured generation.
 * These factories never clone the source. Non-Volume providers report NOT_SUPPORTED. */
typedef struct RgnSpatialQueries RgnSpatialQueries;
typedef struct RgnSpatialQuerySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float agent_radius;
    float maximum_projection_distance;
    uint64_t maximum_visited_voxels;
    uint64_t random_attempt_budget;
    uint64_t random_seed;
    /** Optional retained ledger for projection scratch only, borrowed for this call. */
    const RgnRetainedBudget* scratch_budget;
} RgnSpatialQuerySettings;
#define RGN_SPATIAL_QUERY_SETTINGS_INIT                                                            \
    {sizeof(RgnSpatialQuerySettings),                                                              \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     RGN_CONFIG_VOLUME_QUERY_MAXIMUM_PROJECTION_DISTANCE,                                          \
     RGN_CONFIG_VOLUME_QUERY_MAXIMUM_VISITED_VOXELS,                                               \
     RGN_CONFIG_VOLUME_QUERY_RANDOM_ATTEMPT_BUDGET,                                                \
     RGN_CONFIG_VOLUME_QUERY_RANDOM_SEED,                                                          \
     NULL}
typedef struct RgnSpatialProjection {
    uint32_t struct_size;
    uint32_t struct_version;
    RgnVec3 position;
    RgnInt3 voxel;
    float distance;
    uint32_t found;
} RgnSpatialProjection;
#define RGN_SPATIAL_PROJECTION_INIT                                                                \
    {sizeof(RgnSpatialProjection), RGN_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, 0, 0}
/** Scalar projection returns NOT_READY when no point is found. Batch output retains one
 * record per input, with found=0 for misses. Arrays require count elements; random output
 * requires requested_count elements and reports the actual count (possibly smaller).
 * Invalid requests and scratch exhaustion never partially write the output arrays. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_spatial_queries(
    const RgnNavigationVolume* volume, RgnSpatialQueries** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_spatial_queries(
    const RgnNavigationProvider* provider, RgnSpatialQueries** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_spatial_destroy(RgnSpatialQueries* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_spatial_navigable(
    const RgnSpatialQueries* value, const RgnVec3* point, float radius, uint32_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_navigable_batch(const RgnSpatialQueries* value,
                                       const RgnVec3* points,
                                       uint64_t count,
                                       float radius,
                                       uint32_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_project(const RgnSpatialQueries* value,
                               const RgnVec3* point,
                               const RgnSpatialQuerySettings* settings,
                               RgnSpatialProjection* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_project_batch(const RgnSpatialQueries* value,
                                     const RgnVec3* points,
                                     uint64_t count,
                                     const RgnSpatialQuerySettings* settings,
                                     RgnSpatialProjection* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_random(const RgnSpatialQueries* value,
                              const RgnAabb* region,
                              uint64_t requested_count,
                              const RgnSpatialQuerySettings* settings,
                              RgnVec3* output,
                              uint64_t* count);

/** ABI 1.61: exact native ray/cone results. All sources share one coordinate frame.
 * No cross-volume gap is inferred to be occupied. Source handles must remain valid for the call;
 * returned results own all their data and survive source closure. */
typedef struct RgnRaycastResult RgnRaycastResult;
typedef struct RgnConeCastResult RgnConeCastResult;
typedef struct RgnRaycastQuery {
    uint32_t struct_size, struct_version;
    RgnVec3 start, end;
    float radius;
    uint32_t collect_traversal;
} RgnRaycastQuery;
#define RGN_RAYCAST_QUERY_INIT                                                                     \
    {sizeof(RgnRaycastQuery), RGN_NATIVE_STRUCT_VERSION_1, {0, 0, 0}, {0, 0, 0}, 0, 0}
/** Volume-qualified cell. Identity zero denotes no hit, never an implicit world volume. */
typedef struct RgnVolumeVoxel {
    uint64_t volume;
    RgnInt3 voxel;
    uint32_t reserved;
} RgnVolumeVoxel;
typedef struct RgnRaycastInfo {
    uint32_t struct_size, struct_version;
    uint32_t blocked;
    float fraction;
    RgnVec3 position, normal;
    RgnInt3 voxel;
    uint32_t reserved;
    uint64_t visited_voxel_count;
    uint64_t volume;
    uint64_t traversal_count;
    uint64_t hit_traversal_count;
} RgnRaycastInfo;
#define RGN_RAYCAST_INFO_INIT                                                                      \
    {sizeof(RgnRaycastInfo),                                                                       \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
typedef struct RgnConeCastQuery {
    uint32_t struct_size, struct_version;
    RgnVec3 origin, direction;
    float length, half_angle_radians;
    uint64_t maximum_results;
} RgnConeCastQuery;
#define RGN_CONE_CAST_QUERY_INIT                                                                   \
    {sizeof(RgnConeCastQuery),                                                                     \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     {1, 0, 0},                                                                                    \
     RGN_CONFIG_VOLUME_QUERY_CONE_LENGTH,                                                          \
     RGN_CONFIG_VOLUME_QUERY_CONE_HALF_ANGLE_RADIANS,                                              \
     RGN_CONFIG_VOLUME_QUERY_MAXIMUM_CONE_RESULTS}
typedef struct RgnConeCastInfo {
    uint32_t struct_size, struct_version;
    uint64_t tested_voxel_count;
    uint64_t voxel_count;
    uint32_t truncated, reserved;
} RgnConeCastInfo;
#define RGN_CONE_CAST_INFO_INIT {sizeof(RgnConeCastInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
/** Traversal collection is optional. hit_only=0 copies every volume visit in source order;
 * hit_only=1 copies the selected hit's native traversal. Single-volume queries preserve their
 * complete native traversal even without a hit. Ranges are validated before any output write.
 * Cone maximum_results bounds emitted cells, not total tested cells or occupied-cell scratch.
 * Invalid cone geometry keeps the native empty-result semantics; truncated preserves native rules.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_spatial_trace(
    const RgnSpatialQueries* source, const RgnRaycastQuery* query, RgnRaycastResult** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_trace_many(const RgnSpatialQueries* const* sources,
                                  uint64_t count,
                                  const RgnRaycastQuery* query,
                                  RgnRaycastResult** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_raycast_destroy(RgnRaycastResult* result);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_raycast_info(const RgnRaycastResult* result, RgnRaycastInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_raycast_traversal(const RgnRaycastResult* result,
                                 uint32_t hit_only,
                                 uint64_t first,
                                 uint64_t count,
                                 RgnVolumeVoxel* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_spatial_cone(
    const RgnSpatialQueries* source, const RgnConeCastQuery* query, RgnConeCastResult** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_cone_many(const RgnSpatialQueries* const* sources,
                                 uint64_t count,
                                 const RgnConeCastQuery* query,
                                 RgnConeCastResult** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_cone_destroy(RgnConeCastResult* result);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_cone_info(const RgnConeCastResult* result, RgnConeCastInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_cone_voxels(
    const RgnConeCastResult* result, uint64_t first, uint64_t count, RgnVolumeVoxel* output);

/** ABI 1.62: connectivity queries use the same native query policy/observer contracts.
 * Only complete routes certify reachability. Batch misses preserve input order.
 * query.start is the origin; query.goal is ignored by batch/random operations.
 * Random sampling filters at most requested_count candidates, without refilling rejected points.
 * Scratch settings cover spatial projection, not searches or result arrays.
 * Source mutation/closure must be serialized with calls. */
typedef struct RgnReachabilityDistance {
    float length;
    uint32_t found;
} RgnReachabilityDistance;
typedef struct RgnReachablePoint {
    RgnVec3 position;
    float path_length;
} RgnReachablePoint;
/** Owned geometric samples. Quota admission failure returns BUDGET_EXCEEDED without a result.
 * Sampling interpolates action spans too; it is not a physical trajectory certificate. */
typedef struct RgnPathSamples RgnPathSamples;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_path_length(const RgnSpatialQueries* source,
                                   const RgnNavigationPathQuery* query,
                                   RgnReachabilityDistance* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_path_lengths(const RgnSpatialQueries* source,
                                    const RgnNavigationPathQuery* query,
                                    const RgnVec3* goals,
                                    uint64_t count,
                                    RgnReachabilityDistance* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_random_reachable(const RgnSpatialQueries* source,
                                        const RgnNavigationPathQuery* query,
                                        const RgnAabb* region,
                                        uint64_t requested_count,
                                        const RgnSpatialQuerySettings* settings,
                                        RgnReachablePoint* output,
                                        uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_sample(const RgnNavigationPath* path,
                           float spacing,
                           uint64_t maximum_samples,
                           RgnPathSamples** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_path_samples_destroy(RgnPathSamples* samples);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_samples_count(const RgnPathSamples* samples, uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_samples_copy(
    const RgnPathSamples* samples, uint64_t first, uint64_t count, RgnVec3* output);

/** ABI 1.63: revision-bound tactical data and native candidate ranking.
 * Results retain the source Volume and own region data. Live-source mutations invalidate ranking,
 * not reading the retained graph. Failed builds still return an owned diagnostic result.
 * Region limits cap retained output, not all construction work or peak memory. */
typedef struct RgnTacticalResult RgnTacticalResult;
typedef enum RgnTacticalBuildStatus {
    RGN_TACTICAL_SUCCESS = 0,
    RGN_TACTICAL_INVALID_SETTINGS = 1,
    RGN_TACTICAL_BUDGET_EXCEEDED = 2,
    RGN_TACTICAL_STALE_VOLUME = 3
} RgnTacticalBuildStatus;
typedef enum RgnVisibilityPreference {
    RGN_VISIBILITY_IGNORE = 0,
    RGN_VISIBILITY_PREFER_VISIBLE = 1,
    RGN_VISIBILITY_PREFER_HIDDEN = 2
} RgnVisibilityPreference;
typedef struct RgnTacticalSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_enumerated_voxels, maximum_regions, maximum_visibility_pairs;
    uint32_t build_visibility, reserved;
} RgnTacticalSettings;
#define RGN_TACTICAL_SETTINGS_INIT                                                                 \
    {sizeof(RgnTacticalSettings),                                                                  \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PLANNING_TACTICAL_MAXIMUM_ENUMERATED_VOXELS,                                       \
     RGN_CONFIG_PLANNING_TACTICAL_MAXIMUM_REGIONS,                                                 \
     RGN_CONFIG_PLANNING_TACTICAL_MAXIMUM_VISIBILITY_PAIRS,                                        \
     RGN_CONFIG_PLANNING_TACTICAL_BUILD_VISIBILITY,                                                \
     0}
typedef struct RgnTacticalInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t volume, revision, region_count;
} RgnTacticalInfo;
#define RGN_TACTICAL_INFO_INIT                                                                     \
    {sizeof(RgnTacticalInfo),                                                                      \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_TACTICAL_INVALID_SETTINGS,                                                                \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct RgnTacticalRegion {
    uint32_t struct_size, struct_version, id, reserved;
    RgnAabb bounds;
    RgnVec3 center;
    uint32_t reserved2;
    uint64_t voxel_count, adjacent_count, visible_count;
} RgnTacticalRegion;
#define RGN_TACTICAL_REGION_INIT                                                                   \
    {sizeof(RgnTacticalRegion),                                                                    \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     {{0, 0, 0}, {0, 0, 0}},                                                                       \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct RgnTacticalQuery {
    uint32_t struct_size, struct_version;
    RgnVec3 origin;
    uint32_t visibility;
    const RgnVec3* observers;
    uint64_t observer_count;
    float distance_weight, visibility_weight, space_weight;
    uint32_t reserved;
    uint64_t maximum_results;
} RgnTacticalQuery;
#define RGN_TACTICAL_QUERY_INIT                                                                    \
    {sizeof(RgnTacticalQuery),                                                                     \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     {0, 0, 0},                                                                                    \
     RGN_CONFIG_PLANNING_TACTICAL_QUERY_VISIBILITY,                                                \
     NULL,                                                                                         \
     0,                                                                                            \
     RGN_CONFIG_PLANNING_TACTICAL_QUERY_DISTANCE_WEIGHT,                                           \
     RGN_CONFIG_PLANNING_TACTICAL_QUERY_VISIBILITY_WEIGHT,                                         \
     RGN_CONFIG_PLANNING_TACTICAL_QUERY_SPACE_WEIGHT,                                              \
     0,                                                                                            \
     RGN_CONFIG_PLANNING_TACTICAL_QUERY_MAXIMUM_RESULTS}
typedef struct RgnTacticalCandidate {
    uint32_t region, reserved;
    RgnVec3 position;
    float score;
    uint64_t visible_observer_count;
} RgnTacticalCandidate;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tactical_create(const RgnSpatialQueries* source,
                               const RgnTacticalSettings* settings,
                               RgnTacticalResult** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_tactical_destroy(RgnTacticalResult* result);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tactical_info(const RgnTacticalResult* result, RgnTacticalInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_tactical_message(
    const RgnTacticalResult* result, char* output, uint64_t capacity, uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_tactical_region(
    const RgnTacticalResult* result, uint64_t index, RgnTacticalRegion* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tactical_region_indices(const RgnTacticalResult* result,
                                       uint64_t index,
                                       uint32_t visible,
                                       uint64_t first,
                                       uint64_t count,
                                       uint32_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tactical_find_best(const RgnTacticalResult* result,
                                  const RgnTacticalQuery* query,
                                  RgnTacticalCandidate* output,
                                  uint64_t capacity,
                                  uint64_t* count);

/** ABI 1.64: retained Volume trajectory tracking. Single owner; serialize updates.
 * Updating may retarget the supplied trajectory, never performs a new graph search.
 * Replan/invalid outcomes preserve the last projection, matching the native tracker. */
typedef struct RgnTrajectoryTracker RgnTrajectoryTracker;
typedef enum RgnTrajectoryTrackingStatus {
    RGN_TRACKING_CURRENT = 0,
    RGN_TRACKING_RETARGETED = 1,
    RGN_TRACKING_REPLAN_REQUIRED = 2,
    RGN_TRACKING_INVALID = 3
} RgnTrajectoryTrackingStatus;
typedef struct RgnTrajectoryTrackingSettings {
    uint32_t struct_size, struct_version;
    float maximum_deviation, target_movement_threshold, projection_spacing;
    uint32_t reserved;
    uint64_t maximum_projection_samples;
} RgnTrajectoryTrackingSettings;
#define RGN_TRAJECTORY_TRACKING_SETTINGS_INIT                                                      \
    {sizeof(RgnTrajectoryTrackingSettings),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_TRAJECTORY_TRACKING_MAXIMUM_DEVIATION,                                             \
     RGN_CONFIG_TRAJECTORY_TRACKING_TARGET_MOVEMENT_THRESHOLD,                                     \
     RGN_CONFIG_TRAJECTORY_TRACKING_PROJECTION_SPACING,                                            \
     0,                                                                                            \
     RGN_CONFIG_TRAJECTORY_TRACKING_MAXIMUM_PROJECTION_SAMPLES}
typedef struct RgnTrajectoryTrackingInfo {
    uint32_t struct_size, struct_version, status;
    float projected_distance, deviation;
    uint32_t reserved;
} RgnTrajectoryTrackingInfo;
#define RGN_TRAJECTORY_TRACKING_INFO_INIT                                                          \
    {sizeof(RgnTrajectoryTrackingInfo), RGN_NATIVE_STRUCT_VERSION_1, RGN_TRACKING_INVALID, 0, 0, 0}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tracker_create(const RgnSpatialQueries* source,
                              const RgnTrajectoryTrackingSettings* settings,
                              RgnTrajectoryTracker** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_tracker_destroy(RgnTrajectoryTracker* tracker);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tracker_update(RgnTrajectoryTracker* tracker,
                              RgnNavigationTrajectory* trajectory,
                              const RgnVec3* agent,
                              const RgnVec3* target,
                              RgnTrajectoryTrackingInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tracker_info(const RgnTrajectoryTracker* tracker, RgnTrajectoryTrackingInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_tracker_reset(RgnTrajectoryTracker* tracker);

/** ABI 1.65: native autonomous Volume navigation over retained world/scheduler/modifiers.
 * Single gameplay owner; update with observed motion. No physics or key input is simulated. */
typedef struct RgnNavigator RgnNavigator;
typedef struct RgnNavigatorEvents RgnNavigatorEvents;
typedef enum RgnNavigationMoveState {
    RGN_MOVE_IDLE = 0,
    RGN_MOVE_AWAITING_PATH = 1,
    RGN_MOVE_MOVING = 2,
    RGN_MOVE_HOLDING = 3,
    RGN_MOVE_SUCCEEDED = 4,
    RGN_MOVE_FAILED = 5,
    RGN_MOVE_CANCELLED = 6
} RgnNavigationMoveState;
typedef enum RgnNavigationMoveEventType {
    RGN_MOVE_EVENT_REQUESTED = 0,
    RGN_MOVE_EVENT_PATH_READY = 1,
    RGN_MOVE_EVENT_REPLANNING = 2,
    RGN_MOVE_EVENT_DESTINATION_REACHED = 3,
    RGN_MOVE_EVENT_COMPLETED = 4,
    RGN_MOVE_EVENT_FAILED = 5,
    RGN_MOVE_EVENT_CANCELLED = 6
} RgnNavigationMoveEventType;
typedef enum RgnNavigatorRequestKind {
    RGN_NAVIGATOR_MOVE_TO = 0,
    RGN_NAVIGATOR_MOVE_THROUGH = 1,
    RGN_NAVIGATOR_TRACK = 2
} RgnNavigatorRequestKind;
typedef struct RgnNavigationMoveSettings {
    uint32_t struct_size, struct_version;
    const RgnNavigationPathQuery* query;
    const RgnUsagePolicy* usage;
    float maximum_inter_volume_gap, arrival_distance, tracked_target_repath_distance,
        replan_check_interval;
    int32_t query_priority;
    uint32_t reserved;
    uint64_t maximum_replans, maximum_query_runtime_ms;
} RgnNavigationMoveSettings;
#define RGN_NAVIGATION_MOVE_SETTINGS_INIT                                                          \
    {sizeof(RgnNavigationMoveSettings),                                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     RGN_CONFIG_RUNTIME_NAVIGATOR_MAXIMUM_INTER_VOLUME_GAP,                                        \
     RGN_CONFIG_RUNTIME_NAVIGATOR_ARRIVAL_DISTANCE,                                                \
     RGN_CONFIG_RUNTIME_NAVIGATOR_TRACKED_TARGET_REPATH_DISTANCE,                                  \
     RGN_CONFIG_RUNTIME_NAVIGATOR_REPLAN_CHECK_INTERVAL,                                           \
     RGN_CONFIG_RUNTIME_NAVIGATOR_QUERY_PRIORITY,                                                  \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_NAVIGATOR_MAXIMUM_REPLANS,                                                 \
     RGN_CONFIG_RUNTIME_NAVIGATOR_MAXIMUM_QUERY_RUNTIME}
typedef struct RgnNavigatorInfo {
    uint32_t struct_size, struct_version, state, reserved;
    uint64_t request;
} RgnNavigatorInfo;
#define RGN_NAVIGATOR_INFO_INIT                                                                    \
    {sizeof(RgnNavigatorInfo), RGN_NATIVE_STRUCT_VERSION_1, RGN_MOVE_IDLE, 0, 0}
typedef struct RgnNavigatorOutput {
    uint32_t struct_size, struct_version, state, reserved;
    uint64_t request;
    RgnMovementCommand movement;
    RgnVec3 destination;
    uint32_t reserved2;
    uint64_t destinations_remaining, replan_count;
} RgnNavigatorOutput;
#define RGN_NAVIGATOR_OUTPUT_INIT                                                                  \
    {sizeof(RgnNavigatorOutput),                                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_MOVE_IDLE,                                                                                \
     0,                                                                                            \
     0,                                                                                            \
     RGN_MOVEMENT_COMMAND_INIT,                                                                    \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct RgnNavigationMoveEvent {
    uint32_t type, path_status;
    uint64_t request;
    RgnVec3 destination;
    uint32_t reserved;
} RgnNavigationMoveEvent;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_create(const RgnNavigationWorld* world,
                                const RgnNavigationScheduler* scheduler,
                                const RgnNavigationModifiers* modifiers,
                                const RgnNavigationAgentProfile* agent,
                                const RgnMovementControllerSettings* controller,
                                RgnNavigator** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_navigator_destroy(RgnNavigator* navigator);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_request(RgnNavigator* navigator,
                                 uint32_t kind,
                                 const RgnVec3* position,
                                 const RgnVec3* destinations,
                                 uint64_t count,
                                 const RgnNavigationMoveSettings* settings,
                                 uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_update_target(
    RgnNavigator* navigator, const RgnVec3* target, uint32_t* accepted);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_append_destination(
    RgnNavigator* navigator, const RgnVec3* destination, uint32_t* accepted);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_look_target(
    RgnNavigator* navigator, const RgnVec3* target, uint32_t* accepted);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_stop(RgnNavigator* navigator, uint32_t* accepted);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_cancel(RgnNavigator* navigator, uint32_t* accepted);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_reset(RgnNavigator* navigator);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_update(RgnNavigator* navigator,
                                const RgnMovementState* state,
                                float delta_time,
                                RgnNavigatorOutput* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_info(const RgnNavigator* navigator, RgnNavigatorInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_drain_events(RgnNavigator* navigator, RgnNavigatorEvents** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_navigator_events_destroy(RgnNavigatorEvents* events);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_events_count(const RgnNavigatorEvents* events, uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_event(
    const RgnNavigatorEvents* events, uint64_t index, RgnNavigationMoveEvent* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_event_message(const RgnNavigatorEvents* events,
                                       uint64_t index,
                                       char* output,
                                       uint64_t capacity,
                                       uint64_t* count);

/** ABI 1.66: retained host oracle. Callbacks and user_data are copied/retained.
 * The snapshot must be immutable and match the path's exact source and revision. */
typedef struct RgnRetainedConstraintSettings {
    uint32_t struct_size, struct_version;
    const RgnTrajectoryConstraint* callbacks;
    void* user_data;
    void(RGN_NATIVE_CALL* retain)(void*);
    void(RGN_NATIVE_CALL* release)(void*);
} RgnRetainedConstraintSettings;
#define RGN_RETAINED_CONSTRAINT_SETTINGS_INIT                                                      \
    {sizeof(RgnRetainedConstraintSettings), RGN_NATIVE_STRUCT_VERSION_1, NULL, NULL, NULL, NULL}
/** Copies validated owned inspection geometry. Host callbacks must honor the supplied budgets.
 * Callback output handles transfer ownership to native even when the callback returns an error. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_inspection_create(const RgnInspectionInfo* info,
                                 const RgnInspectionPrimitive* primitives,
                                 uint64_t count,
                                 RgnNavigationInspection** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_create(
    const RgnRetainedConstraintSettings* settings, RgnRetainedConstraint** output);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_retain(
    const RgnRetainedConstraint* source, RgnRetainedConstraint** output);

/** ABI 1.67: existing single-Volume post-processing services. No search is performed.
 * Validation checks consecutive geometric segments, not path provenance or actions.
 * Processing copies the path; unsupported topology/actions or failed validation return NOT_READY.
 * Source edits must be serialized. Query endpoints are used only by evaluate_segment. */
typedef struct RgnSegmentEvaluation {
    uint32_t struct_size, struct_version, valid;
    float cost, minimum_clearance;
    uint32_t reserved;
    uint64_t validation_samples;
} RgnSegmentEvaluation;
#define RGN_SEGMENT_EVALUATION_INIT                                                                \
    {sizeof(RgnSegmentEvaluation), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0}
typedef struct RgnPathValidation {
    uint32_t struct_size, struct_version, valid, reserved;
    uint64_t validation_samples;
} RgnPathValidation;
#define RGN_PATH_VALIDATION_INIT {sizeof(RgnPathValidation), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_evaluate_segment(const RgnSpatialQueries* source,
                                        const RgnNavigationPathQuery* query,
                                        RgnSegmentEvaluation* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_validate_path(const RgnSpatialQueries* source,
                                     const RgnNavigationPath* path,
                                     const RgnNavigationPathQuery* query,
                                     RgnPathValidation* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_process_path(const RgnSpatialQueries* source,
                                    const RgnNavigationPath* path,
                                    const RgnNavigationPathQuery* query,
                                    RgnNavigationPath** output);

/** ABI 1.69: shared opt-in Volume/Surface residency policy. Pins never bypass budgets. */
typedef struct RgnNavigationResidencySettings {
    uint32_t struct_size;
    uint32_t struct_version;
    float prediction_seconds;
    float retention_distance;
    float rebuild_cost_weight;
    uint32_t evict_under_pressure;
} RgnNavigationResidencySettings;
#define RGN_NAVIGATION_RESIDENCY_SETTINGS_INIT                                                     \
    {sizeof(RgnNavigationResidencySettings),                                                       \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_RESIDENCY_PREDICTION_SECONDS,                                              \
     RGN_CONFIG_RUNTIME_RESIDENCY_RETENTION_DISTANCE,                                              \
     RGN_CONFIG_RUNTIME_RESIDENCY_REBUILD_COST_WEIGHT,                                             \
     RGN_CONFIG_RUNTIME_RESIDENCY_EVICT_UNDER_PRESSURE}
typedef struct RgnNavigationResidencyHint {
    uint32_t struct_size;
    uint32_t struct_version;
    float rebuild_cost_ms;
    uint32_t pinned;
} RgnNavigationResidencyHint;
#define RGN_NAVIGATION_RESIDENCY_HINT_INIT                                                         \
    {sizeof(RgnNavigationResidencyHint), RGN_NATIVE_STRUCT_VERSION_1, 0, 0}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_residency(
    RgnNavigationStreaming* stream, const RgnNavigationResidencySettings* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_residency_hint(
    RgnNavigationStreaming* stream, uint64_t id, const RgnNavigationResidencyHint* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_invoker_velocity(
    RgnNavigationStreaming* stream, uint64_t id, const RgnVec3* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_residency(
    RgnSurfaceStreaming* stream, const RgnNavigationResidencySettings* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_residency_hint(
    RgnSurfaceStreaming* stream, uint64_t id, const RgnNavigationResidencyHint* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_surface_streaming_invoker_velocity(
    RgnSurfaceStreaming* stream, uint64_t id, const RgnVec3* value);

/** ABI 1.68: native one-shot path batches. Only cancellation may overlap execution.
 * Each result receives an equal share of the payload quota, excluding query scratch.
 * Query policies and the provider are retained. Destroy only after execution returns. */
typedef struct RgnPathBatch RgnPathBatch;
typedef struct RgnPathBatchSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint64_t maximum_queries;
    uint64_t maximum_result_bytes;
    uint64_t worker_count;
} RgnPathBatchSettings;
#define RGN_PATH_BATCH_SETTINGS_INIT                                                               \
    {sizeof(RgnPathBatchSettings),                                                                 \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PATHFINDING_BATCH_MAXIMUM_QUERIES,                                                 \
     RGN_CONFIG_PATHFINDING_BATCH_MAXIMUM_RESULT_BYTES,                                            \
     RGN_CONFIG_PATHFINDING_BATCH_WORKER_COUNT}
/** Result status uses RGN_PATH_*; a non-null returned path is independently owned. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_create(
    const RgnNavigationProvider*, const RgnPathBatchSettings*, RgnPathBatch**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_batch_add(RgnPathBatch*, const RgnNavigationPathQuery*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_execute(RgnPathBatch*);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_batch_cancel(RgnPathBatch*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_count(const RgnPathBatch*,
                                                                              uint64_t*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_result(const RgnPathBatch*,
                                                                               uint64_t,
                                                                               uint32_t*,
                                                                               RgnNavigationPath**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_batch_destroy(RgnPathBatch*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_ground_capture_provider(const RgnGroundNavigation*, RgnNavigationProvider**);

/** ABI 1.74: bounded formation target assignment. Capacity spheres of custom slots
 * must be disjoint. Routing/execution is a separate host operation. Only cancel
 * may overlap execution; other operations and destruction must be serialized. */
typedef struct RgnNavigationFormation RgnNavigationFormation;
enum RgnFormationShape {
    RGN_FORMATION_LINE = 0,
    RGN_FORMATION_COLUMN = 1,
    RGN_FORMATION_GRID = 2,
    RGN_FORMATION_WEDGE = 3,
    RGN_FORMATION_CIRCLE = 4,
    RGN_FORMATION_CUSTOM = 5
};
typedef struct RgnFormationSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_slots, maximum_evaluations;
    uint32_t shape, reserved;
    uint64_t columns;
    float spacing, corridor_width, clearance_margin;
    uint32_t reserved2;
    double switch_penalty;
    /** ABI 1.114: optional candidate limit; old 72-byte input preserves one matching. */
    uint64_t maximum_assignments;
} RgnFormationSettings;
#define RGN_FORMATION_SETTINGS_INIT                                                                \
    {sizeof(RgnFormationSettings),                                                                 \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PATHFINDING_FORMATION_MAXIMUM_AGENTS,                                              \
     RGN_CONFIG_PATHFINDING_FORMATION_MAXIMUM_SLOTS,                                               \
     RGN_CONFIG_PATHFINDING_FORMATION_MAXIMUM_EVALUATIONS,                                         \
     RGN_CONFIG_PATHFINDING_FORMATION_SHAPE,                                                       \
     0,                                                                                            \
     RGN_CONFIG_PATHFINDING_FORMATION_COLUMNS,                                                     \
     RGN_CONFIG_PATHFINDING_FORMATION_SPACING,                                                     \
     RGN_CONFIG_PATHFINDING_FORMATION_CORRIDOR_WIDTH,                                              \
     RGN_CONFIG_PATHFINDING_FORMATION_CLEARANCE_MARGIN,                                            \
     0,                                                                                            \
     RGN_CONFIG_PATHFINDING_FORMATION_SWITCH_PENALTY,                                              \
     RGN_CONFIG_PATHFINDING_FORMATION_MAXIMUM_ASSIGNMENTS}
typedef struct RgnFormationAgent {
    uint64_t id;
    RgnVec3 position;
    float radius, maximum_speed;
    uint32_t reserved;
    uint64_t previous_slot;
} RgnFormationAgent;
typedef struct RgnFormationSlot {
    uint64_t id;
    RgnVec3 position;
    float clearance;
} RgnFormationSlot;
typedef struct RgnFormationAssignment {
    uint64_t agent, slot;
    RgnVec3 position;
    uint32_t reserved;
    double cost;
} RgnFormationAssignment;
typedef struct RgnFormationInfo {
    uint32_t struct_size, struct_version, status, shape, narrowed, reserved;
    uint64_t columns, evaluations, assignment_count;
    double total_cost;
} RgnFormationInfo;
#define RGN_FORMATION_INFO_INIT                                                                    \
    {sizeof(RgnFormationInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0}
/** ABI 1.90: generated layout only; no terrain or physical routing is implied.
 * Supply count output slots. Failure leaves slots untouched and publishes no partial layout. */
typedef struct RgnFormationLayoutInfo {
    uint32_t struct_size, struct_version, status, shape, narrowed, reserved;
    uint64_t columns, evaluations, slot_count;
} RgnFormationLayoutInfo;
#define RGN_FORMATION_LAYOUT_INFO_INIT                                                             \
    {sizeof(RgnFormationLayoutInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0}
RGN_NATIVE_API
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_layout(const RgnFormationSettings*,
                                                                    const RgnPluginTransform*,
                                                                    uint64_t count,
                                                                    float radius,
                                                                    RgnFormationLayoutInfo*,
                                                                    RgnFormationSlot*,
                                                                    uint64_t capacity);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_create(
    const RgnFormationSettings* settings, RgnNavigationFormation** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_formation_destroy(RgnNavigationFormation* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_frame(RgnNavigationFormation* value, const RgnPluginTransform* frame);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_add(RgnNavigationFormation* value, const RgnFormationAgent* agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_formation_slots(
    RgnNavigationFormation* value, const RgnFormationSlot* slots, uint64_t count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_costs(RgnNavigationFormation* value, const double* costs, uint64_t count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_execute(RgnNavigationFormation* value, double timeout_seconds);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_next(RgnNavigationFormation* value);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_formation_cancel(RgnNavigationFormation* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_info(const RgnNavigationFormation* value, RgnFormationInfo* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_formation_copy_assignments(const RgnNavigationFormation* value,
                                          uint64_t first,
                                          uint64_t count,
                                          RgnFormationAssignment* output);

/** ABI 1.73: bounded coarse CBS schedules. Only cancel may overlap execution;
 * results remain immutable and generation-tagged. Fine terrain/execution need adapters. */
typedef struct RgnNavigationMapf RgnNavigationMapf;
typedef struct RgnTimedPoint RgnTimedPoint;
typedef struct RgnMapfSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_nodes, maximum_portals, maximum_time_steps,
        maximum_high_level_nodes, maximum_low_level_states, maximum_expansions,
        maximum_retained_steps;
    double time_step_seconds;
} RgnMapfSettings;
#define RGN_MAPF_SETTINGS_INIT                                                                     \
    {sizeof(RgnMapfSettings),                                                                      \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_AGENTS,                                                   \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_NODES,                                                    \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_PORTALS,                                                  \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_TIME_STEPS,                                               \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_HIGH_LEVEL_NODES,                                         \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_LOW_LEVEL_STATES,                                         \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_EXPANSIONS,                                               \
     RGN_CONFIG_PATHFINDING_MAPF_MAXIMUM_RETAINED_STEPS,                                           \
     RGN_CONFIG_PATHFINDING_MAPF_TIME_STEP_SECONDS}
typedef struct RgnMapfAgent {
    uint64_t id, start, goal;
    float radius, maximum_speed;
} RgnMapfAgent;
typedef struct RgnMapfInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t generation, high_level_nodes, expanded_states, conflicts, route_count;
    double sum_arrival_seconds;
} RgnMapfInfo;
#define RGN_MAPF_INFO_INIT                                                                         \
    {sizeof(RgnMapfInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0}
typedef struct RgnMapfStep {
    uint64_t from, to, portal_index;
    double begin_seconds, end_seconds;
} RgnMapfStep;
typedef struct RgnMapfRouteInfo {
    uint32_t struct_size, struct_version;
    uint64_t agent;
    double arrival_seconds;
    uint64_t point_count, step_count;
} RgnMapfRouteInfo;
#define RGN_MAPF_ROUTE_INFO_INIT {sizeof(RgnMapfRouteInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_create(const RgnNavigationConnectivityGraph* graph,
                           const RgnMapfSettings* settings,
                           RgnNavigationMapf** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_mapf_destroy(RgnNavigationMapf* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_add(RgnNavigationMapf* value, const RgnMapfAgent* agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_execute(RgnNavigationMapf* value, double timeout_seconds);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_mapf_cancel(RgnNavigationMapf* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_info(const RgnNavigationMapf* value, RgnMapfInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_mapf_route_info(
    const RgnNavigationMapf* value, uint64_t route, RgnMapfRouteInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_copy_points(const RgnNavigationMapf* value,
                                uint64_t route,
                                uint64_t first,
                                uint64_t count,
                                RgnTimedPoint* output);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_mapf_copy_steps(const RgnNavigationMapf* value,
                               uint64_t route,
                               uint64_t first,
                               uint64_t count,
                               RgnMapfStep* output);

/** ABI 1.72: coarse reverse LPA* and flow fields. Status in info uses RGN_PATH_* values.
 * Fine paths/body clearance remain the responsibility of the domain query. */
typedef struct RgnNavigationIncremental RgnNavigationIncremental;
typedef struct RgnDomainRoutes RgnDomainRoutes;
typedef struct RgnProviderRoutes RgnProviderRoutes;
typedef struct RgnNavigationFlowField RgnNavigationFlowField;
enum {
    RGN_INCREMENTAL_REVERSE_LPA = 0,
    RGN_INCREMENTAL_D_STAR_LITE = 1,
    RGN_INCREMENTAL_BATCH_BELLMAN_FORD = 2
};
typedef struct RgnIncrementalSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_nodes, maximum_portals, maximum_expansions;
    /** ABI 1.77. Older 32-byte settings select reverse LPA*. */
    uint32_t algorithm, reserved;
    /** ABI 1.111: require fine terrain graphs for domain routes. Older sizes select 0. */
    uint32_t fine_graph, reserved2;
    /** ABI 1.113: optional retained graph/search ledger, shared beyond this handle's lifetime. */
    const RgnRetainedBudget* memory_budget;
    /** ABI 1.116: optional hardware backend. Earlier settings select CPU. */
    uint32_t compute_backend, reserved3;
} RgnIncrementalSettings;
#define RGN_INCREMENTAL_SETTINGS_INIT                                                              \
    {sizeof(RgnIncrementalSettings),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PATHFINDING_INCREMENTAL_MAXIMUM_NODES,                                             \
     RGN_CONFIG_PATHFINDING_INCREMENTAL_MAXIMUM_PORTALS,                                           \
     RGN_CONFIG_PATHFINDING_INCREMENTAL_MAXIMUM_EXPANSIONS,                                        \
     RGN_CONFIG_PATHFINDING_INCREMENTAL_ALGORITHM,                                                 \
     0,                                                                                            \
     RGN_CONFIG_PATHFINDING_INCREMENTAL_FINE_GRAPH,                                                \
     0,                                                                                            \
     NULL,                                                                                         \
     RGN_CONFIG_PATHFINDING_INCREMENTAL_COMPUTE_BACKEND,                                           \
     0}
enum {
    RGN_COMPUTE_CPU = 0,
    RGN_COMPUTE_VULKAN = 1
};
enum {
    RGN_COMPUTE_HARDWARE = 1,
    RGN_COMPUTE_BINARY64_COSTS = 2,
    RGN_COMPUTE_TIMESTAMPS = 4
};
typedef struct RgnComputeCapabilities {
    uint32_t struct_size, struct_version, backend, status, flags, algorithm;
    uint64_t maximum_storage_bytes;
    char device[256], message[256];
} RgnComputeCapabilities;
#define RGN_COMPUTE_CAPABILITIES_INIT                                                              \
    {sizeof(RgnComputeCapabilities), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, {0}, {0}}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_compute_capabilities(
    uint32_t backend, uint32_t algorithm, RgnComputeCapabilities* output);

typedef struct RgnIncrementalInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t generation, goal, node_count, portal_count, expanded_nodes, reused_nodes, queued_nodes;
} RgnIncrementalInfo;
#define RGN_INCREMENTAL_INFO_INIT                                                                  \
    {sizeof(RgnIncrementalInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, 0, 0, 0, 0, 0}
typedef struct RgnFlowEntry {
    uint64_t node, next;
    double cost;
    RgnVec3 direction;
    uint32_t reachable;
    uint64_t portal_index;
} RgnFlowEntry;

/** ABI 1.103: retained complete routing through fine providers. flow=1 repairs all
 * landing states. Agent attachment retains ownership; null detaches future queries.
 * Changes to goal, policy or provider revisions invalidate cached fine costs. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_domain_routes_create(
    const RgnIncrementalSettings* settings, uint32_t flow, RgnDomainRoutes** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_domain_routes_destroy(RgnDomainRoutes* routes);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_domain_routes_clear(RgnDomainRoutes* routes);
/** ABI 1.112: independent retained copies and exact flow origins. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_copy(const RgnProviderRoutes*, RgnProviderRoutes**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_flow_copy_positions(const RgnNavigationFlowField*, uint64_t, uint64_t, RgnVec3*);

/** ABI 1.111: provider-owned fine graph queries and internal terrain diagnostics. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_source(RgnProviderRoutes*, const RgnNavigationProvider*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_routes_create(
    const RgnNavigationProvider*, const RgnIncrementalSettings*, uint32_t, RgnProviderRoutes**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_provider_routes_destroy(RgnProviderRoutes*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_routes_find(
    RgnProviderRoutes*, const RgnNavigationPathQuery*, RgnNavigationPath**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_routes_field(
    RgnProviderRoutes*, const RgnNavigationPathQuery*, RgnNavigationFlowField**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_info(const RgnProviderRoutes*, RgnIncrementalInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_routes_clear(RgnProviderRoutes*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_domain_routes_provider_info(const RgnDomainRoutes*, uint64_t, RgnIncrementalInfo*);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_domain_routes_info(const RgnDomainRoutes* routes, RgnIncrementalInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_domain_routes(RgnNavigationEngine* engine,
                                        const RgnNavigationEngineHandle* agent,
                                        const RgnDomainRoutes* routes);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_create(const RgnNavigationConnectivityGraph* graph,
                                  const RgnIncrementalSettings* settings,
                                  RgnNavigationIncremental** output);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_incremental_destroy(RgnNavigationIncremental* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_incremental_refresh(
    RgnNavigationIncremental* value, uint64_t goal, RgnIncrementalInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_find(RgnNavigationIncremental* value,
                                uint64_t start,
                                RgnNavigationCoarseRoute** route,
                                RgnIncrementalInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_flow(RgnNavigationIncremental* value, RgnNavigationFlowField** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_incremental_info(const RgnNavigationIncremental* value, RgnIncrementalInfo* info);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_flow_destroy(RgnNavigationFlowField* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_flow_info(const RgnNavigationFlowField* value, RgnIncrementalInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_flow_copy_entries(
    const RgnNavigationFlowField* value, uint64_t first, uint64_t count, RgnFlowEntry* output);

/** ABI 1.71: congestion snapshots and continuous spherical space-time reservations.
 * Reserve the complete occupancy schedule, including waits and goal dwell. Reservations
 * do not certify terrain collision or execution; invalidate them when the world/frame changes. */
typedef struct RgnCongestion RgnCongestion;
typedef struct RgnReservations RgnReservations;
enum {
    RGN_RESERVATION_SUCCESS = 0,
    RGN_RESERVATION_INVALID_REQUEST = 1,
    RGN_RESERVATION_CONFLICT = 2,
    RGN_RESERVATION_STALE = 3,
    RGN_RESERVATION_BUDGET_EXCEEDED = 4
};
enum {
    RGN_CONGESTION_PROVIDER = 0,
    RGN_CONGESTION_WORLD = 1
};
typedef struct RgnCongestionSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_observations;
    double half_life_seconds, expiry_seconds;
    float blend_factor, deadband, maximum_penalty;
    uint32_t scope;
} RgnCongestionSettings;
#define RGN_CONGESTION_SETTINGS_INIT                                                               \
    {sizeof(RgnCongestionSettings),                                                                \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PATHFINDING_CONGESTION_MAXIMUM_OBSERVATIONS,                                       \
     RGN_CONFIG_PATHFINDING_CONGESTION_HALF_LIFE_SECONDS,                                          \
     RGN_CONFIG_PATHFINDING_CONGESTION_EXPIRY_SECONDS,                                             \
     RGN_CONFIG_PATHFINDING_CONGESTION_BLEND_FACTOR,                                               \
     RGN_CONFIG_PATHFINDING_CONGESTION_DEADBAND,                                                   \
     RGN_CONFIG_PATHFINDING_CONGESTION_MAXIMUM_PENALTY,                                            \
     RGN_CONFIG_PATHFINDING_CONGESTION_SCOPE}
typedef struct RgnReservationSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_points;
    double delay_step_seconds;
    uint64_t maximum_delay_steps;
} RgnReservationSettings;
#define RGN_RESERVATION_SETTINGS_INIT                                                              \
    {sizeof(RgnReservationSettings),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_PATHFINDING_RESERVATIONS_MAXIMUM_AGENTS,                                           \
     RGN_CONFIG_PATHFINDING_RESERVATIONS_MAXIMUM_POINTS,                                           \
     RGN_CONFIG_PATHFINDING_RESERVATIONS_DELAY_STEP_SECONDS,                                       \
     RGN_CONFIG_PATHFINDING_RESERVATIONS_MAXIMUM_DELAY_STEPS}
typedef struct RgnTimedPoint {
    RgnVec3 position;
    uint32_t reserved;
    double seconds;
} RgnTimedPoint;
/** ABI 1.78. Borrowed schedule for atomic group publication; reserved must be zero. */
typedef struct RgnReservationRequest {
    uint64_t agent;
    float radius;
    uint32_t reserved;
    const RgnTimedPoint* points;
    uint64_t point_count;
} RgnReservationRequest;
/** ABI 1.78. Linear schedule sample; velocity is right-continuous, zero at the final knot. */
typedef struct RgnReservationSample {
    uint32_t struct_size, struct_version;
    uint32_t status, reserved;
    RgnVec3 position, velocity;
    double next_seconds;
    float radius;
    uint32_t reserved2;
} RgnReservationSample;
#define RGN_RESERVATION_SAMPLE_INIT                                                                \
    {sizeof(RgnReservationSample), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, {0, 0, 0}, {0, 0, 0}, 0, 0, 0}
typedef struct RgnCongestionObservation {
    uint64_t id;
    RgnAabb bounds;
    float pressure;
    uint32_t reserved;
    double seconds;
} RgnCongestionObservation;
typedef struct RgnReservationConflict {
    uint32_t struct_size, struct_version;
    uint32_t status, reserved;
    uint64_t other_agent;
    double seconds;
} RgnReservationConflict;
#define RGN_RESERVATION_CONFLICT_INIT                                                              \
    {sizeof(RgnReservationConflict), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}
typedef struct RgnReservationInfo {
    uint32_t struct_size, struct_version;
    uint64_t revision;
    double seconds;
    uint64_t agents, points;
} RgnReservationInfo;
#define RGN_RESERVATION_INFO_INIT                                                                  \
    {sizeof(RgnReservationInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0}

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_create(const RgnCongestionSettings* settings, RgnCongestion** output);
/** ABI 1.75: retain an initialized world-scoped source for fresh per-request costs.
 * NULL detaches. The source handle may be destroyed after attachment. Hosts remain
 * responsible for observations and advancing simulation time/world generations.
 * Applies when a request begins planning; does not trigger replanning existing routes. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_congestion(RgnNavigationEngine* engine, const RgnCongestion* congestion);
/** ABI 1.78. Atomic complete observation frame; timestamps must equal seconds. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_collect(RgnCongestion*,
                                  uint64_t domain,
                                  uint64_t source,
                                  uint64_t revision,
                                  double seconds,
                                  const RgnCongestionObservation*,
                                  uint64_t count);
/** ABI 1.78. Collect last accepted Engine agent anchors and attach the world-scoped source. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_collect_congestion(RgnNavigationEngine*,
                                         RgnCongestion*,
                                         uint64_t domain,
                                         uint64_t source,
                                         uint64_t revision,
                                         double seconds,
                                         float padding,
                                         float pressure);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_congestion_destroy(RgnCongestion* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_congestion_advance(
    RgnCongestion* value, uint64_t domain, uint64_t source, uint64_t revision, double seconds);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_congestion_observe(
    RgnCongestion* value, uint64_t id, const RgnAabb* bounds, float pressure);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_capture(const RgnCongestion* value,
                                  const RgnNavigationQueryPolicy* base,
                                  RgnNavigationQueryPolicy** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_congestion_observations(const RgnCongestion* value,
                                       RgnCongestionObservation* output,
                                       uint64_t capacity,
                                       uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_create(
    const RgnReservationSettings* settings, RgnReservations** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_reservations_destroy(RgnReservations* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_advance(
    RgnReservations* value, uint64_t revision, double seconds, uint32_t* status);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_reservations_release(
    RgnReservations* value, uint64_t revision, uint64_t agent, uint32_t* status);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_check(RgnReservations* value,
                                  uint64_t revision,
                                  uint64_t agent,
                                  float radius,
                                  const RgnTimedPoint* points,
                                  uint64_t count,
                                  RgnReservationConflict* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_reserve_all(RgnReservations*,
                                        uint64_t revision,
                                        const RgnReservationRequest*,
                                        uint64_t count,
                                        RgnReservationConflict*);
/** ABI 1.78. Sample a published schedule, or check the entire proposed linear step against its
 * tube. check_step uses reserved radius minus actual radius as tracking tolerance. A conflict with
 * other_agent zero is a witnessed tracking violation, not an earliest inter-agent collision. */
/** ABI 1.79. Retains a reservation table as an execution gate for one engine agent.
 * The table clock must be advanced before the frame. radius/offset describe a conservative
 * world-space body sphere. Single-span locomotion only; no retiming or physical stopping.
 * A rejected command is invalid and the reservation stays published. NULL table detaches;
 * revision/identity/radius/offset are ignored in that case. Refusal preserves the old binding. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_set_reservation_execution(RgnNavigationEngine*,
                                                const RgnNavigationEngineHandle*,
                                                const RgnReservations*,
                                                uint64_t revision,
                                                uint64_t identity,
                                                float radius,
                                                const RgnVec3* center_offset);
/** Last gate result; fails before a check, for an unknown agent or absent binding.
 * Attachment and new requests clear the previous result. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_reservation_execution_status(const RgnNavigationEngine*,
                                                   const RgnNavigationEngineHandle*,
                                                   RgnReservationConflict*);
/** ABI 1.80: fixed-step preview of the installed controller through braking to rest.
 * No agent or table mutation. Actions and observation-only routes are explicitly refused.
 * A successful result includes goal dwell. Publish before attaching the execution gate.
 * Use the same fixed step during execution; invalidate after world or state changes.
 * Insufficient output capacity returns BUDGET_EXCEEDED with the required point count. */
typedef struct RgnMotionScheduleSettings {
    uint32_t struct_size, struct_version;
    double start_seconds;
    float time_step;
    uint32_t reserved;
    uint64_t maximum_steps;
    double goal_hold_seconds;
    RgnVec3 center_offset;
    uint32_t reserved2;
    uint32_t braking, reserved3;
} RgnMotionScheduleSettings;
#define RGN_MOTION_SCHEDULE_SETTINGS_INIT                                                          \
    {sizeof(RgnMotionScheduleSettings),                                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0.0,                                                                                          \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_TIME_STEP,                                                 \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_MAXIMUM_STEPS,                                             \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_GOAL_HOLD_SECONDS,                                         \
     {0, 0, 0},                                                                                    \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_BRAKING,                                                   \
     0}
/** ABI 1.134 atomic ordered movement preparation; these are result identities. */
typedef int32_t RgnMovementPreparationStatus;
enum {
    RGN_MOVEMENT_PREPARATION_SUCCESS,
    RGN_MOVEMENT_PREPARATION_NO_PATH,
    RGN_MOVEMENT_PREPARATION_INVALID_REQUEST,
    RGN_MOVEMENT_PREPARATION_BUDGET_EXCEEDED,
    RGN_MOVEMENT_PREPARATION_STALE_SOURCE,
    RGN_MOVEMENT_PREPARATION_CANCELLED,
    RGN_MOVEMENT_PREPARATION_TIMED_OUT,
    RGN_MOVEMENT_PREPARATION_UNSUPPORTED_PLAN,
    RGN_MOVEMENT_PREPARATION_UNCLASSIFIED_REFUSAL
};
/** Modes are ordered, nonempty, borrowed int32 identities; no implicit alternative.
 * A null schedule uses the shared schema defaults. Control spans the WHOLE native
 * call, never a fresh deadline or ledger per mode. Transport handles/caller buffers
 * are outside native payload admission. Runtime failures still return an owned
 * diagnostic handle on SUCCESS; inspect info.status before requesting a controller. */
typedef struct RgnMovementPreparationSettings {
    uint32_t struct_size, struct_version;
    const RgnMovementPredictionMode* modes;
    uint64_t mode_count;
    const RgnMotionScheduleSettings* schedule;
    const struct RgnExecutionControl* control;
} RgnMovementPreparationSettings;
#define RGN_MOVEMENT_PREPARATION_SETTINGS_INIT                                                     \
    {sizeof(RgnMovementPreparationSettings),                                                       \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     NULL,                                                                                         \
     NULL}
typedef struct RgnMovementPreparationInfo {
    uint32_t struct_size, struct_version;
    RgnMovementPreparationStatus status;
    RgnMovementPredictionMode selected_mode;
    uint32_t has_selected_mode;
    RgnTrajectorySegmentStatus refusal;
    uint32_t has_refusal, reserved;
    uint64_t attempts, physical_steps, segment_queries, forecast_steps, point_count;
    RgnMovementState terminal;
} RgnMovementPreparationInfo;
#define RGN_MOVEMENT_PREPARATION_INFO_INIT                                                         \
    {sizeof(RgnMovementPreparationInfo),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_MOVEMENT_PREPARATION_INVALID_REQUEST,                                                     \
     RGN_NATIVE_RESERVED_ZERO,                                                                     \
     RGN_NATIVE_OPTION_ABSENT,                                                                     \
     RGN_TRAJECTORY_SEGMENT_UNCLASSIFIED_REFUSAL,                                                  \
     RGN_NATIVE_OPTION_ABSENT,                                                                     \
     RGN_NATIVE_RESERVED_ZERO,                                                                     \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_MOVEMENT_STATE_INIT}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_prepare(const RgnMovementController*,
                                const RgnMovementState*,
                                const RgnMovementPreparationSettings*,
                                RgnPreparedMovement**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_movement_preparation_destroy(RgnPreparedMovement*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_preparation_info(const RgnPreparedMovement*, RgnMovementPreparationInfo*);
/** Copies a bounded range into caller-owned storage. No oracle or physical work.
 * Insufficient capacity returns BUDGET_EXCEEDED with total required count, no points.
 * Null points/capacity zero queries the count only. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_preparation_points(
    const RgnPreparedMovement*, RgnTimedPoint*, uint64_t capacity, uint64_t* count);
/** Independent INITIAL controller copy. Its copied identifiers and native owner
 * are admitted on the preparation ledger before allocation; close independently. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_preparation_controller(const RgnPreparedMovement*, RgnMovementController**);

/** ABI 1.136 exact-kinematic continuation of already published reservations.
 * No search, order selection, retiming, publication or margin fallback. All new
 * native owner/workspace/identifier payload is admitted on control.memory_budget;
 * preexisting table/plan/support and transport handles/caller buffers are separate.
 * Captured controls/deadline span the lifetime; source controller/control handles
 * may close afterwards. Keep the table's mutable clock handle live.
 * Every step needs all members' bit-identical expected full states and intention
 * revisions, in any order. Advance the table clock first. Apply all controlled
 * outputs together. A refusal publishes no output and never forces physical rest.
 * Serialize table/world changes and all operations; recover safely after revocation.
 */
typedef int32_t RgnMovementContinuationStatus;
enum {
    RGN_MOVEMENT_CONTINUATION_READY,
    RGN_MOVEMENT_CONTINUATION_SUCCESS,
    RGN_MOVEMENT_CONTINUATION_INVALID_REQUEST,
    RGN_MOVEMENT_CONTINUATION_UNSUPPORTED_CAPABILITY,
    RGN_MOVEMENT_CONTINUATION_STALE,
    RGN_MOVEMENT_CONTINUATION_CANCELLED,
    RGN_MOVEMENT_CONTINUATION_TIMED_OUT,
    RGN_MOVEMENT_CONTINUATION_BUDGET_EXCEEDED,
    RGN_MOVEMENT_CONTINUATION_REJECTED,
    RGN_MOVEMENT_CONTINUATION_REVOKED
};
typedef struct RgnMovementContinuationMember {
    uint32_t struct_size, struct_version;
    const RgnMovementController* controller; /**< NULL promises stationary occupation. */
    uint64_t identity, intention_revision;
    float radius;
    RgnVec3 center_offset;
    RgnMovementState initial;
} RgnMovementContinuationMember;
#define RGN_MOVEMENT_CONTINUATION_MEMBER_INIT                                                      \
    {sizeof(RgnMovementContinuationMember),                                                        \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     {RGN_NATIVE_DESCRIPTOR_ZERO, RGN_NATIVE_DESCRIPTOR_ZERO, RGN_NATIVE_DESCRIPTOR_ZERO},         \
     RGN_MOVEMENT_STATE_INIT}
typedef struct RgnMovementContinuationObservation {
    uint32_t struct_size, struct_version;
    uint64_t identity, intention_revision;
    RgnMovementState state;
} RgnMovementContinuationObservation;
#define RGN_MOVEMENT_CONTINUATION_OBSERVATION_INIT                                                 \
    {sizeof(RgnMovementContinuationObservation),                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_MOVEMENT_STATE_INIT}
typedef struct RgnMovementContinuationStep {
    uint32_t struct_size, struct_version;
    uint64_t identity;
    uint32_t controlled, waiting;
    RgnMovementCommand movement;
    RgnMovementState next;
} RgnMovementContinuationStep;
#define RGN_MOVEMENT_CONTINUATION_STEP_INIT                                                        \
    {sizeof(RgnMovementContinuationStep),                                                          \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_NATIVE_OPTION_ABSENT,                                                                     \
     RGN_NATIVE_OPTION_ABSENT,                                                                     \
     RGN_MOVEMENT_COMMAND_INIT,                                                                    \
     RGN_MOVEMENT_STATE_INIT}
typedef struct RgnMovementContinuationInfo {
    uint32_t struct_size, struct_version;
    RgnMovementContinuationStatus status;
    uint32_t active;
    uint64_t identity, members, controlled, steps;
    double next_seconds;
    RgnReservationConflict reservation;
} RgnMovementContinuationInfo;
#define RGN_MOVEMENT_CONTINUATION_INFO_INIT                                                        \
    {sizeof(RgnMovementContinuationInfo),                                                          \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_MOVEMENT_CONTINUATION_INVALID_REQUEST,                                                    \
     RGN_NATIVE_OPTION_ABSENT,                                                                     \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_NO_ELEMENTS,                                                                       \
     RGN_NATIVE_DESCRIPTOR_ZERO,                                                                   \
     RGN_RESERVATION_CONFLICT_INIT}
/** Logical refusal returns SUCCESS with a diagnostic handle; inspect info.status. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_continuation_capture(const RgnReservations*,
                                  uint64_t revision,
                                  const RgnMovementContinuationMember*,
                                  uint64_t count,
                                  float time_step,
                                  const struct RgnExecutionControl*,
                                  RgnMovementContinuation**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_movement_continuation_destroy(RgnMovementContinuation*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_continuation_info(const RgnMovementContinuation*, RgnMovementContinuationInfo*);
/** Too-small output returns BUDGET_EXCEEDED without consuming a frame. A logical
 * refusal writes info only, leaving every output element unchanged. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_continuation_step(RgnMovementContinuation*,
                               const RgnMovementContinuationObservation*,
                               uint64_t count,
                               RgnMovementContinuationStep*,
                               uint64_t capacity,
                               RgnMovementContinuationInfo*);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_movement_continuation_revoke(RgnMovementContinuation*);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_reservation_trajectory(const RgnNavigationEngine*,
                                             const RgnNavigationEngineHandle*,
                                             const RgnMovementState*,
                                             const RgnMotionScheduleSettings*,
                                             RgnTimedPoint*,
                                             uint64_t capacity,
                                             uint64_t* point_count,
                                             RgnMovementState* terminal,
                                             uint64_t* steps,
                                             uint32_t* path_status);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_sample(const RgnReservations*,
                                   uint64_t revision,
                                   uint64_t agent,
                                   double seconds,
                                   RgnReservationSample*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_check_step(const RgnReservations*,
                                       uint64_t revision,
                                       uint64_t agent,
                                       float radius,
                                       const RgnTimedPoint* from,
                                       const RgnTimedPoint* to,
                                       RgnReservationConflict*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_reserve(RgnReservations* value,
                                    uint64_t revision,
                                    uint64_t agent,
                                    float radius,
                                    const RgnTimedPoint* points,
                                    uint64_t count,
                                    RgnReservationConflict* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_info(const RgnReservations* value, RgnReservationInfo* output);

/** Atomically reserves a delayed route including its starting wait. Output capacity must be
 * count+1. A failed search preserves the old reservation and returns zero scheduled points. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_reservations_schedule(RgnReservations* value,
                                     uint64_t revision,
                                     uint64_t agent,
                                     float radius,
                                     const RgnTimedPoint* points,
                                     uint64_t count,
                                     RgnTimedPoint* scheduled,
                                     uint64_t capacity,
                                     uint64_t* scheduled_count,
                                     double* delay_seconds,
                                     uint64_t* attempts,
                                     RgnReservationConflict* output);

/** ABI 1.81: atomically re-preview a group from observed physical states.
 * Every agent must already target this table. Failure preserves all published schedules.
 * Callers serialize world/table changes and movement. Output buffers must accommodate
 * agent_count schedules and settings.maximum_points points before this mutating call.
 * Only overall path_status SUCCESS publishes schedules; failure may return diagnostic previews.
 * failed_agent is UINT64_MAX for a group-level failure or success. */
enum {
    RGN_RESERVATION_ALGORITHM_PRIORITY = 0,
    RGN_RESERVATION_ALGORITHM_CBS = 1
};
/** Physical CBS search limits; memory_budget is borrowed for the synchronous call. */
typedef struct RgnCancellationToken RgnCancellationToken;
typedef struct RgnExecutionControl {
    uint32_t struct_size;
    uint32_t struct_version;
    const RgnRetainedBudget* memory_budget;
    const RgnCancellationToken* cancellation;
    double maximum_seconds; /* 0=no deadline; starts at call entry. */
} RgnExecutionControl;
#define RGN_EXECUTION_CONTROL_INIT                                                                 \
    {sizeof(RgnExecutionControl), RGN_NATIVE_STRUCT_VERSION_1, NULL, NULL, 0.0}

typedef enum RgnReservationCbsSearchAlgorithm {
    RGN_RESERVATION_CBS_SEARCH_EXACT = 0,
    /* ABI 1.124: identity 2 is retired, rejected and must never be reused. */
    RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL = 1
} RgnReservationCbsSearchAlgorithm;

typedef enum RgnReservationCbsBudgetMode {
    RGN_RESERVATION_CBS_BUDGET_FIXED,
    RGN_RESERVATION_CBS_BUDGET_TIME_AND_MEMORY
} RgnReservationCbsBudgetMode;
typedef struct RgnReservationCbsSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_nodes, maximum_expansions, maximum_bytes;
    const RgnRetainedBudget* memory_budget;
    /** ABI 1.117: optional control shared by preparation, search and publication. */
    const RgnExecutionControl* execution;
    /** ABI 1.122: explicit search family; older 40/48-byte callers use exact/factor one. */
    uint32_t search_algorithm, reserved;
    /** Finite >=1; exact requires 1. Bounds the prepared catalog objective, not run latency. */
    double maximum_objective_factor;
    /** ABI 1.125: fixed counts or automatic time/memory; older prefixes stay fixed. */
    uint32_t budget_mode, reserved_budget;
    /** Automatic preview seconds after route preparation; ignored in fixed mode. */
    double maximum_seconds;
} RgnReservationCbsSettings;
#define RGN_RESERVATION_CBS_SETTINGS_INIT                                                          \
    {sizeof(RgnReservationCbsSettings),                                                            \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_NODES,                                             \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_EXPANSIONS,                                        \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_BYTES,                                             \
     NULL,                                                                                         \
     NULL,                                                                                         \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_SEARCH_ALGORITHM,                                          \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_OBJECTIVE_FACTOR,                                  \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_BUDGET_MODE,                                               \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_SECONDS}
typedef struct RgnReservationRecoverySettings {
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
    const RgnReservationCbsSettings* cbs_settings;
} RgnReservationRecoverySettings;
#define RGN_RESERVATION_RECOVERY_SETTINGS_INIT                                                     \
    {sizeof(RgnReservationRecoverySettings),                                                       \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_TIME_STEP,                                                 \
     RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_TRACKING_MARGIN,                                      \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_MAXIMUM_STEPS,                                             \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_GOAL_HOLD_SECONDS,                                         \
     RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_MAXIMUM_AGENTS,                                       \
     RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_MAXIMUM_POINTS,                                       \
     RGN_CONFIG_RUNTIME_MOTION_SCHEDULE_BRAKING,                                                   \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_DELAY_DEPARTURE,                                      \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_MAXIMUM_PRIORITY_ORDERS,                              \
     RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_ALGORITHM,                                            \
     0,                                                                                            \
     NULL}
typedef struct RgnReservationRecoveryObservation {
    RgnNavigationEngineHandle agent;
    RgnMovementState observed;
} RgnReservationRecoveryObservation;
typedef struct RgnReservationRecoverySchedule {
    uint64_t point_offset, point_count, steps;
    RgnMovementState terminal;
} RgnReservationRecoverySchedule;
typedef struct RgnReservationRecoveryInfo {
    uint32_t struct_size, struct_version;
    uint32_t path_status, reservation_status;
    uint64_t failed_agent, other_agent;
    double conflict_seconds;
    uint64_t schedule_count, point_count;
} RgnReservationRecoveryInfo;
#define RGN_RESERVATION_RECOVERY_INFO_INIT                                                         \
    {sizeof(RgnReservationRecoveryInfo),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_PATH_INVALID_REQUEST,                                                                     \
     RGN_RESERVATION_INVALID_REQUEST,                                                              \
     UINT64_MAX,                                                                                   \
     0,                                                                                            \
     0.0,                                                                                          \
     0,                                                                                            \
     0}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_recover_reservations(RgnNavigationEngine*,
                                           RgnReservations*,
                                           const RgnReservationRecoveryObservation*,
                                           uint64_t agent_count,
                                           const RgnReservationRecoverySettings*,
                                           RgnReservationRecoverySchedule*,
                                           uint64_t schedule_capacity,
                                           RgnTimedPoint*,
                                           uint64_t point_capacity,
                                           RgnReservationRecoveryInfo*);
/** ABI 1.84: requery retained destinations before atomic group admission. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replan_reservations(RgnNavigationEngine*,
                                          RgnReservations*,
                                          const RgnReservationRecoveryObservation*,
                                          uint64_t agent_count,
                                          const RgnReservationRecoverySettings*,
                                          RgnReservationRecoverySchedule*,
                                          uint64_t schedule_capacity,
                                          RgnTimedPoint*,
                                          uint64_t point_capacity,
                                          RgnReservationRecoveryInfo*);

/** ABI 1.87: atomically replace group goals, paths and schedules. One destination per
 * observation, in input order. All agents must be bound to the table; idle agents are accepted.
 * Output capacity is admitted before mutation. Failure retains queues and request identities. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_reservations(RgnNavigationEngine*,
                                            RgnReservations*,
                                            const RgnReservationRecoveryObservation*,
                                            uint64_t agent_count,
                                            const RgnVec3* destinations,
                                            const RgnReservationRecoverySettings*,
                                            RgnReservationRecoverySchedule*,
                                            uint64_t schedule_capacity,
                                            RgnTimedPoint*,
                                            uint64_t point_capacity,
                                            RgnReservationRecoveryInfo*);

/** ABI 1.88: match formation targets using per-agent fine routes and physical duration,
 * then atomically admit goals and schedules. Both placement and admission must succeed.
 * Assignment agent IDs are one-based observation indices. Capacity is checked before mutation. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_formation(RgnNavigationEngine*,
                                         RgnReservations*,
                                         const RgnReservationRecoveryObservation*,
                                         uint64_t agent_count,
                                         const RgnPluginTransform*,
                                         const RgnFormationSettings*,
                                         const RgnFormationSlot*,
                                         uint64_t slot_count,
                                         const RgnReservationRecoverySettings*,
                                         RgnFormationInfo*,
                                         RgnFormationAssignment*,
                                         uint64_t assignment_capacity,
                                         RgnReservationRecoverySchedule*,
                                         uint64_t schedule_capacity,
                                         RgnTimedPoint*,
                                         uint64_t point_capacity,
                                         RgnReservationRecoveryInfo*);

/** ABI 1.82: request bounded braking, retaining the route until explicitly resumed.
 * Reserved execution requires admission of a matching braking schedule first. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_braking(RgnMovementController*, uint32_t braking);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_get_braking(const RgnMovementController*, uint32_t* braking);

typedef enum RgnTrafficDecision {
    RGN_TRAFFIC_DEFERRED = 0,
    RGN_TRAFFIC_RETAINED = 1,
    RGN_TRAFFIC_REPLACED = 2,
    RGN_TRAFFIC_UNSUPPORTED = 3,
    RGN_TRAFFIC_FAILED = 4
} RgnTrafficDecision;
typedef struct RgnTrafficSettings {
    uint32_t struct_size, struct_version;
    uint32_t enabled, reserved;
    double interval_seconds, cooldown_seconds, minimum_gain_seconds, minimum_gain_ratio;
    float forecast_time_step;
    uint32_t reserved2;
    uint64_t maximum_forecast_steps;
} RgnTrafficSettings;
#define RGN_TRAFFIC_SETTINGS_INIT                                                                  \
    {sizeof(RgnTrafficSettings),                                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_TRAFFIC_ENABLED,                                                           \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_TRAFFIC_INTERVAL_SECONDS,                                                  \
     RGN_CONFIG_RUNTIME_TRAFFIC_COOLDOWN_SECONDS,                                                  \
     RGN_CONFIG_RUNTIME_TRAFFIC_MINIMUM_GAIN_SECONDS,                                              \
     RGN_CONFIG_RUNTIME_TRAFFIC_MINIMUM_GAIN_RATIO,                                                \
     RGN_CONFIG_RUNTIME_TRAFFIC_FORECAST_TIME_STEP,                                                \
     0,                                                                                            \
     RGN_CONFIG_RUNTIME_TRAFFIC_MAXIMUM_FORECAST_STEPS}
typedef struct RgnTrafficInfo {
    uint32_t struct_size, struct_version;
    uint32_t decision, status;
    double current_seconds, candidate_seconds;
    uint64_t forecast_steps;
} RgnTrafficInfo;
#define RGN_TRAFFIC_INFO_INIT                                                                      \
    {sizeof(RgnTrafficInfo),                                                                       \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_TRAFFIC_DEFERRED,                                                                         \
     RGN_PATH_SUCCESS,                                                                             \
     0,                                                                                            \
     0,                                                                                            \
     0}
/** Configure automatic bounded synchronous arbitration during Engine update. ABI 1.89. */
/** ABI 1.110: stop/resume an unreserved route, braking must be 0 or 1.
 * Full-body action predictors may certify a physical interruption after braking is requested.
 * Other engaged actions finish before braking on their following segment.
 * Reserved agents require atomic recovery with braking enabled. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_set_braking(
    RgnNavigationEngine* engine, const RgnNavigationEngineHandle* agent, uint32_t braking);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_set_traffic(
    RgnNavigationEngine*, const RgnNavigationEngineHandle*, const RgnTrafficSettings*);
/** Last arbitration result. Ordinary movement state remains independent of candidate failure. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_get_traffic(
    const RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnTrafficInfo*);

/** Borrowed bounded output storage. Every field must remain alive for the call. */
typedef struct RgnReservationRecoveryBuffer {
    uint32_t struct_size, struct_version;
    RgnReservationRecoverySchedule* schedules;
    uint64_t schedule_capacity;
    RgnTimedPoint* points;
    uint64_t point_capacity;
    RgnReservationRecoveryInfo* info;
} RgnReservationRecoveryBuffer;
#define RGN_RESERVATION_RECOVERY_BUFFER_INIT                                                       \
    {sizeof(RgnReservationRecoveryBuffer), RGN_NATIVE_STRUCT_VERSION_1, NULL, 0, NULL, 0, NULL}
/** ABI 1.91: collective traffic reconsideration. Both buffers must admit the complete bounded
 * output before any mutation. Only REPLACED means candidate schedules/routes were published.
 * Current and candidate are independently rescheduled physical previews, including waits.
 * Fixed steps must agree; interval/cooldown use the table clock. No automatic table advance. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_reconsider_reservations(RgnNavigationEngine*,
                                              RgnReservations*,
                                              const RgnReservationRecoveryObservation*,
                                              uint64_t agent_count,
                                              const RgnTrafficSettings*,
                                              const RgnReservationRecoverySettings*,
                                              RgnReservationRecoveryBuffer* current,
                                              RgnReservationRecoveryBuffer* candidate,
                                              RgnTrafficInfo*);

/** ABI 1.93: stateless physical execution and forecast, sharing the same controller and model.
 * Never moves a live body. The host certifies shape contacts and applies accepted proposals.
 * Parking is an explicit promise to hold a settled pose, including scheduled waits. */
typedef enum RgnDrivenStatus {
    RGN_DRIVEN_ADVANCED,
    RGN_DRIVEN_PARKED,
    RGN_DRIVEN_INVALID_REQUEST,
    RGN_DRIVEN_UNSUPPORTED_PLAN,
    RGN_DRIVEN_COMMAND_REJECTED,
    RGN_DRIVEN_SUPPORT_REJECTED
} RgnDrivenStatus;
typedef struct RgnDrivenState RgnDrivenState;
/** Pure borrowed full-body action callback. May run on formation workers; no live side effects.
 * Return SUCCESS with RGN_DRIVEN_ACTION_RUNNING/SUCCEEDED/INTERRUPTED, or refuse.
 * INTERRUPTED requires captured braking intent and a full resting body; old 0/1 remain valid. */
typedef RgnNavigationStatus(RGN_NATIVE_CALL* RgnDrivenActionPredictionCallback)(
    void*, const RgnNavigationAction*, const RgnDrivenState*, float, RgnDrivenState*, uint32_t*);
typedef struct RgnDrivenSettings {
    uint32_t struct_size, struct_version;
    RgnMotionDriverSettings driver;
    RgnMotionEnvironment environment;
    uint32_t parking_enabled;
    float parking_speed, parking_angular_speed;
    /** ABI 1.115 optional tail; the 104-byte prefix remains accepted. */
    RgnDrivenActionPredictionCallback action_prediction;
    void* action_context;
} RgnDrivenSettings;
typedef struct RgnDrivenState {
    uint32_t struct_size, struct_version;
    RgnMotionStep motion;
    RgnMotionControl control;
    RgnVec3 observed_acceleration;
    uint32_t support;
} RgnDrivenState;
typedef struct RgnDrivenInput {
    uint32_t struct_size, struct_version;
    RgnMovementController* controller;
    const RgnMotionModel* model;
    const RgnDrivenSettings* settings;
    const RgnDrivenState* observed;
} RgnDrivenInput;
typedef struct RgnDrivenMovement {
    uint32_t struct_size, struct_version;
    uint32_t status, reserved;
    RgnDrivenState next;
    RgnMovementCommand movement;
    uint64_t model_steps;
} RgnDrivenMovement;
typedef struct RgnDrivenScheduleInfo {
    uint32_t struct_size, struct_version;
    uint32_t path_status, reserved;
    uint64_t steps, model_steps, point_count;
    RgnDrivenState terminal;
} RgnDrivenScheduleInfo;
typedef struct RgnDrivenReservationBody {
    uint64_t revision, identity;
    float radius;
    RgnVec3 center_offset;
} RgnDrivenReservationBody;
typedef struct RgnReservedDrivenMovement {
    uint32_t struct_size, struct_version;
    RgnDrivenMovement driven;
    RgnReservationConflict reservation;
    uint32_t waiting, reserved;
} RgnReservedDrivenMovement;
typedef struct RgnDrivenReservationAgent {
    RgnDrivenInput input;
    RgnDrivenReservationBody body;
} RgnDrivenReservationAgent;
/** ABI 1.141: computational producer, independent of completion and model work.
 * These identities describe facts, never an actuator command or execution grant. */
typedef enum RgnDrivenStepOrigin {
    RGN_DRIVEN_STEP_MODEL,
    RGN_DRIVEN_STEP_HOST_PARKING,
    RGN_DRIVEN_STEP_RESERVED_HOLD,
    RGN_DRIVEN_STEP_ACTION_PREDICTION,
    RGN_DRIVEN_STEP_OBSERVED_ACTION_ACKNOWLEDGEMENT
} RgnDrivenStepOrigin;
/** Per-call metadata separate from all existing movement layouts. origin is meaningful only
 * when present is 1; constraint only when has_constraint is 1. A stamp identifies the checked
 * source, not host contact/actuation or fresh-observation validity. Neither fact grants authority.
 * An observed acknowledgement consumes a host observation, never permission to replay a prediction.
 */
typedef struct RgnDrivenStepReceipt {
    uint32_t struct_size, struct_version;
    uint32_t present, origin;
    uint32_t has_constraint, reserved;
    RgnTrajectoryConstraintStamp constraint;
} RgnDrivenStepReceipt;
#define RGN_DRIVEN_STEP_RECEIPT_INIT                                                               \
    {sizeof(RgnDrivenStepReceipt), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0, {0, 0, 0}}
/** Execute the same single step as the legacy entry point, without moving a host body.
 * Initialize receipt's header. Invalid receipt storage leaves all outputs unchanged. Valid
 * receipt storage is cleared BEFORE input validation/callbacks; it stays absent on API error,
 * domain refusal or a final frame without an applicable command. Other outputs retain their
 * legacy failure contract. Borrow input descriptors under their existing contracts; own output
 * storage exclusively through callbacks/reentrancy. receipt must not overlap inputs or other
 * outputs. No output pointer is retained; existing model/action callback lifetime contracts apply.
 * Controller entries report origin only; Engine may also report its prepared-segment stamp.
 * Work/rollback, host contact/actuation/acknowledgement and parking promises remain mandatory. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_driven_step_with_receipt(
    const RgnDrivenInput*, float, RgnDrivenMovement*, RgnDrivenStepReceipt*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_driven_reserved_step_with_receipt(const RgnDrivenInput*,
                                      const RgnReservations*,
                                      const RgnDrivenReservationBody*,
                                      float,
                                      RgnReservedDrivenMovement*,
                                      RgnDrivenStepReceipt*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_driven_step_with_receipt(RgnNavigationEngine*,
                                               const RgnNavigationEngineHandle*,
                                               const RgnDrivenInput*,
                                               float,
                                               RgnNavigationEngineFrame*,
                                               RgnDrivenMovement*,
                                               RgnDrivenStepReceipt*);

/** On API failure, output and controller remain unchanged. Domain refusal returns SUCCESS with
 * an explicit driven status and invalid movement. Caller initializes outer output headers. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_driven_step(const RgnDrivenInput*,
                                                                   float,
                                                                   RgnDrivenMovement*);
/** Pure preview. Insufficient capacity returns BUDGET_EXCEEDED, with required point_count in info.
 * Failed preview never copies partial points. Uses the same fixed step as execution. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_driven_schedule(const RgnDrivenInput*,
                    const RgnMotionScheduleSettings*,
                    RgnTimedPoint*,
                    uint64_t capacity,
                    RgnDrivenScheduleInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_driven_reserved_step(const RgnDrivenInput*,
                         const RgnReservations*,
                         const RgnDrivenReservationBody*,
                         float,
                         RgnReservedDrivenMovement*);
/** Shared atomic group recovery. Null controller means a stationary hold. Models and full state
 * are required for each input. All output storage is checked before publishing; controller braking
 * mode changes only after successful admission. Other owners remain reserved. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_driven_recover(RgnReservations*,
                   const RgnDrivenReservationAgent*,
                   uint64_t count,
                   const RgnReservationRecoverySettings*,
                   RgnReservationRecoveryBuffer*);
/** ABI 1.100: borrowed complete forecast. schedule->point_offset must be zero and its
 * point_count must equal point_count below. The terminal state must be at rest. */
typedef struct RgnPreparedReservation {
    RgnDrivenReservationBody body;
    const RgnMovementState* observed;
    const RgnReservationRecoverySchedule* schedule;
    const RgnTimedPoint* points;
    uint64_t point_count;
    uint32_t can_wait, reserved;
} RgnPreparedReservation;
/** Atomic admission of pure forecasts. No body or executor is advanced. All buffers are
 * validated before publication; rejection preserves the table. Shares recovery policy. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_publish_prepared(RgnReservations*,
                                  const RgnPreparedReservation*,
                                  uint64_t count,
                                  const RgnReservationRecoverySettings*,
                                  RgnReservationRecoveryBuffer*);
/** Read-only physical CBS preview. The configured CBS limits apply; no table publication. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_preview_cbs(const RgnReservations*,
                             const RgnPreparedReservation*,
                             uint64_t count,
                             const RgnReservationRecoverySettings*,
                             RgnReservationRecoveryBuffer*);
/** ABI 1.109: pure host-prepared comparison, no publication. Both forecasts have identical
 * owner/body/observation/destination. One stamp per original edge, including final hold.
 * Terrain and action physics remain the caller's responsibility. */
typedef struct RgnPreparedTrafficAgent {
    const RgnPreparedReservation* current;
    const RgnPreparedReservation* candidate;
    const RgnTrajectoryConstraintStamp* current_stamps;
    uint64_t current_stamp_count;
    const RgnTrajectoryConstraintStamp* candidate_stamps;
    uint64_t candidate_stamp_count;
    float maximum_speed;
    uint32_t reserved;
    RgnVec3 current_destination;
    RgnVec3 candidate_destination;
} RgnPreparedTrafficAgent;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_compare_prepared(const RgnReservations*,
                                  const RgnPreparedTrafficAgent*,
                                  uint64_t,
                                  const RgnNavigationQueryPolicy*,
                                  const RgnTrafficSettings*,
                                  const RgnReservationRecoverySettings*,
                                  RgnReservationRecoveryBuffer*,
                                  RgnReservationRecoveryBuffer*,
                                  RgnTrafficInfo*);
/** ABI 1.94: optional pure model forecast; null dynamics keeps the kinematic observation. */
typedef struct RgnReservationModelObservation {
    RgnReservationRecoveryObservation base;
    const RgnDrivenInput* dynamics;
} RgnReservationModelObservation;

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_recover_reservations(RgnNavigationEngine* engine,
                                                 RgnReservations* table,
                                                 const RgnReservationModelObservation* observations,
                                                 uint64_t count,
                                                 const RgnReservationRecoverySettings* settings,
                                                 RgnReservationRecoverySchedule* schedules,
                                                 uint64_t scheduleCapacity,
                                                 RgnTimedPoint* points,
                                                 uint64_t pointCapacity,
                                                 RgnReservationRecoveryInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_replan_reservations(RgnNavigationEngine* engine,
                                                RgnReservations* table,
                                                const RgnReservationModelObservation* observations,
                                                uint64_t count,
                                                const RgnReservationRecoverySettings* settings,
                                                RgnReservationRecoverySchedule* schedules,
                                                uint64_t scheduleCapacity,
                                                RgnTimedPoint* points,
                                                uint64_t pointCapacity,
                                                RgnReservationRecoveryInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_navigate_reservations(
    RgnNavigationEngine* engine,
    RgnReservations* table,
    const RgnReservationModelObservation* observations,
    uint64_t count,
    const RgnVec3* destinations,
    const RgnReservationRecoverySettings* settings,
    RgnReservationRecoverySchedule* schedules,
    uint64_t scheduleCapacity,
    RgnTimedPoint* points,
    uint64_t pointCapacity,
    RgnReservationRecoveryInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_navigate_formation(RgnNavigationEngine* engine,
                                               RgnReservations* table,
                                               const RgnReservationModelObservation* observations,
                                               uint64_t count,
                                               const RgnPluginTransform* frame,
                                               const RgnFormationSettings* formation,
                                               const RgnFormationSlot* slots,
                                               uint64_t slotCount,
                                               const RgnReservationRecoverySettings* recovery,
                                               RgnFormationInfo* placement,
                                               RgnFormationAssignment* assignments,
                                               uint64_t assignmentCapacity,
                                               RgnReservationRecoverySchedule* schedules,
                                               uint64_t scheduleCapacity,
                                               RgnTimedPoint* points,
                                               uint64_t pointCapacity,
                                               RgnReservationRecoveryInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_model_reconsider_reservations(
    RgnNavigationEngine* engine,
    RgnReservations* table,
    const RgnReservationModelObservation* observations,
    uint64_t count,
    const RgnTrafficSettings* traffic,
    const RgnReservationRecoverySettings* recovery,
    RgnReservationRecoveryBuffer* current,
    RgnReservationRecoveryBuffer* candidate,
    RgnTrafficInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_driven_step(RgnNavigationEngine* engine,
                                  const RgnNavigationEngineHandle* agent,
                                  const RgnDrivenInput* input,
                                  float dt,
                                  RgnNavigationEngineFrame* frame,
                                  RgnDrivenMovement* movement);
/** ABI 1.96: pure thread-safe continuous action evaluator. No live body or action callbacks.
 * Paired retain/release hooks are required for non-null user_data; hooks must not throw.
 * Sampling returns a complete valid movement state. */
typedef struct RgnActionTrajectoryCallbacks {
    uint32_t struct_size;
    uint32_t struct_version;
    float duration;
    uint32_t reserved;
    void* user_data;
    RgnNavigationStatus(RGN_NATIVE_CALL* sample)(void* user_data,
                                                 float seconds,
                                                 RgnMovementState* output);
    void(RGN_NATIVE_CALL* retain)(void* user_data);
    void(RGN_NATIVE_CALL* release)(void* user_data);
} RgnActionTrajectoryCallbacks;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_action_trajectory_custom(
    const RgnActionTrajectoryCallbacks* callbacks, RgnActionTrajectory** output);

/** ABI 1.95: immutable ballistic/guided curve; no live callback or collision certificate.
 * Duration and handle publish only on success. The input guide storage is copied, bounded first. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_create(const RgnMotionPlanActionInfo* action,
                             const RgnVec3* guide,
                             uint64_t maximum_guide_points,
                             RgnActionTrajectory** output,
                             float* duration);
/** ABI 1.99: isolated external-only agent playback; no live callbacks or replanning. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_capture_playback(
    const RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnNavigationPlayback**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_playback_destroy(RgnNavigationPlayback*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_playback_update(
    RgnNavigationPlayback*, const RgnMovementState*, float, RgnNavigationEngineFrame*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_status(const RgnNavigationPlayback*, RgnNavigationEngineFrame*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_capture_action(const RgnNavigationPlayback*, RgnNavigationAction**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_playback_complete_action(
    RgnNavigationPlayback*, uint64_t, uint64_t, RgnNavigationActionOutcome);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_motion_plan(const RgnNavigationPlayback*, RgnMotionPlan**);

/** ABI 1.104: synchronous pure prediction. action is borrowed for this callback only:
 * do not destroy/retain the handle. Return success with proposed and complete=0/1, or refuse.
 * Contact/collision policy belongs to the predictor. Never mutate a live body here. */
typedef RgnNavigationStatus(RGN_NATIVE_CALL* RgnActionPredictionCallback)(
    void* user_data,
    const RgnNavigationAction* action,
    const RgnMovementState* observed,
    float delta_time,
    RgnMovementState* proposed,
    uint32_t* complete);
/** Borrowed complete route options for one unchanged physical agent. */
typedef struct RgnReservationCatalogDestination {
    RgnVec3 position;
    float tolerance;
} RgnReservationCatalogDestination;
typedef struct RgnPreparedReservationCatalog {
    const RgnPreparedReservation* routes;
    uint64_t route_count;
    const RgnReservationCatalogDestination* destination;
} RgnPreparedReservationCatalog;
/** Allocation-free planar arrival proposals; no route or physical state is published. */
typedef enum RgnArrivalLayoutAlgorithm {
    RGN_ARRIVAL_LAYOUT_TANGENT_GRID = 0
} RgnArrivalLayoutAlgorithm;
typedef enum RgnArrivalLayoutStatus {
    RGN_ARRIVAL_LAYOUT_SUCCESS = 0,
    RGN_ARRIVAL_LAYOUT_UNAVAILABLE = 1,
    RGN_ARRIVAL_LAYOUT_INVALID_INPUT = 2,
    RGN_ARRIVAL_LAYOUT_UNSUPPORTED_ALGORITHM = 3
} RgnArrivalLayoutStatus;
typedef struct RgnArrivalLayoutParticipant {
    uint32_t struct_size, struct_version;
    RgnVec3 start, goal, center_offset;
    float radius;
    RgnVec3 up;
    float arrival_tolerance, waypoint_tolerance;
} RgnArrivalLayoutParticipant;
/** Mechanical ABI initialization only; no behavioral setting is supplied. */
static inline RgnArrivalLayoutParticipant
rgn_arrival_layout_participant_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnArrivalLayoutParticipant result{};
#else
    RgnArrivalLayoutParticipant result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    return result;
}
#define RGN_ARRIVAL_LAYOUT_PARTICIPANT_INIT rgn_arrival_layout_participant_init()
typedef struct RgnArrivalLayoutResult {
    uint32_t struct_size, struct_version;
    uint32_t status, has_subset;
    RgnVec3 position;
    float tolerance;
} RgnArrivalLayoutResult;
/** Mechanical ABI initialization only; no behavioral setting is supplied. */
static inline RgnArrivalLayoutResult
rgn_arrival_layout_result_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnArrivalLayoutResult result{};
#else
    RgnArrivalLayoutResult result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    result.status = RGN_ARRIVAL_LAYOUT_INVALID_INPUT;
    return result;
}
#define RGN_ARRIVAL_LAYOUT_RESULT_INIT rgn_arrival_layout_result_init()
/** ABI 1.127. Borrow immutable records for this call; stride permits extended records.
 * No input is copied or retained. Every control is required. Geometry results are reported
 * in output.status; transport errors use the returned RgnNavigationStatus. Success is a
 * contained geometric subset only: routing and physical certification remain with the owner. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_arrival_layout_propose(const RgnArrivalLayoutParticipant* participants,
                                      uint64_t count,
                                      uint64_t stride,
                                      uint64_t self,
                                      uint32_t algorithm,
                                      uint64_t option,
                                      uint64_t maximum_options,
                                      float margin,
                                      RgnArrivalLayoutResult* output);

/** ABI 1.128: complete cohort geometry/assignment, independent of route execution. */
typedef enum RgnArrivalPlacementAlgorithm {
    RGN_ARRIVAL_PLACEMENT_TANGENT_GRID,
    RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER
} RgnArrivalPlacementAlgorithm;
typedef struct RgnArrivalPlacementInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t peak_bytes;
} RgnArrivalPlacementInfo;
/** Mechanical ABI initialization only; no behavioral setting is supplied. */
static inline RgnArrivalPlacementInfo
rgn_arrival_placement_info_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnArrivalPlacementInfo result{};
#else
    RgnArrivalPlacementInfo result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    result.status = RGN_PATH_INVALID_REQUEST;
    return result;
}
#define RGN_ARRIVAL_PLACEMENT_INFO_INIT rgn_arrival_placement_info_init()
/** Immutable strided inputs; contiguous initialized output records with capacity >= count.
 * info.status uses RGN_PATH_* values. On refusal, subset records remain unchanged. Scratch
 * is admitted to maximum_bytes and the optional execution ledger; all scratch is released.
 * Publication follows the final cooperative check; callbacks/data are never retained.
 * Success certifies geometric subsets only, not terrain, collision-free routes or arrival. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_arrival_placement_prepare(const RgnArrivalLayoutParticipant* participants,
                                         uint64_t count,
                                         uint64_t stride,
                                         uint32_t algorithm,
                                         uint64_t option,
                                         uint64_t maximum_options,
                                         float margin,
                                         uint64_t maximum_bytes,
                                         const RgnExecutionControl* control,
                                         RgnArrivalLayoutResult* subsets,
                                         uint64_t capacity,
                                         RgnArrivalPlacementInfo* info);

/** ABI 1.129: explicit own-endpoint proposal for a complete rested cohort. */
typedef enum RgnRestedArrivalStatus {
    RGN_RESTED_ARRIVAL_NOT_REQUESTED,
    RGN_RESTED_ARRIVAL_SUCCESS,
    RGN_RESTED_ARRIVAL_UNAVAILABLE,
    RGN_RESTED_ARRIVAL_INVALID_INPUT,
    RGN_RESTED_ARRIVAL_DENIED,
    RGN_RESTED_ARRIVAL_BUDGET_EXCEEDED,
    RGN_RESTED_ARRIVAL_CANCELLED,
    RGN_RESTED_ARRIVAL_TIMED_OUT
} RgnRestedArrivalStatus;
typedef struct RgnRestedArrivalParticipant {
    uint32_t struct_size, struct_version;
    RgnVec3 position, velocity, acceleration, requested_goal;
    float requested_tolerance, execution_tolerance;
    uint32_t pending, allow_retarget;
} RgnRestedArrivalParticipant;
typedef struct RgnRestedArrivalInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t proposed, peak_bytes;
} RgnRestedArrivalInfo;
/** Mechanical initialization only. All geometric settings and authority are required. */
static inline RgnRestedArrivalParticipant
rgn_rested_arrival_participant_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnRestedArrivalParticipant result{};
#else
    RgnRestedArrivalParticipant result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    return result;
}
static inline RgnRestedArrivalInfo
rgn_rested_arrival_info_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnRestedArrivalInfo result{};
#else
    RgnRestedArrivalInfo result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    result.status = RGN_RESTED_ARRIVAL_INVALID_INPUT;
    return result;
}
#define RGN_RESTED_ARRIVAL_PARTICIPANT_INIT rgn_rested_arrival_participant_init()
#define RGN_RESTED_ARRIVAL_INFO_INIT rgn_rested_arrival_info_init()
/** Borrowed immutable strided inputs, contiguous initialized subset output (capacity>=count).
 * Include every request member, even completed members. pending/allow_retarget are 0 or 1.
 * requested_* are the original user regions; execution_tolerance is unchanged precision.
 * allow_retarget is an explicit owner grant to replace a generated endpoint; obligatory
 * routes/actions must be denied. No parked-peer movement or arrival declaration is implied.
 * Only pending output indices are written on success; refusal leaves every subset untouched.
 * All members must be at exact rest in their original regions, and proposed full subsets
 * must fit. The owner still validates revisions, motion/support and atomic installation.
 * Scratch is charged to maximum_bytes and optional execution ledger; peak excludes transport
 * storage. All data/controls are borrowed synchronously and must remain immutable/alive.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_rested_arrivals_propose(const RgnRestedArrivalParticipant* participants,
                                       uint64_t count,
                                       uint64_t stride,
                                       uint64_t maximum_participants,
                                       uint64_t maximum_bytes,
                                       const RgnExecutionControl* control,
                                       RgnArrivalLayoutResult* subsets,
                                       uint64_t capacity,
                                       RgnRestedArrivalInfo* info);

/** ABI 1.130: bounded route proposals around immutable stationary body observations.
 * No movement, controller replacement, external-body authority or arrival is implied. */
typedef struct RgnStationaryGroundBody {
    uint32_t struct_size, struct_version;
    RgnVec3 position, velocity, acceleration, center_offset;
    float radius;
} RgnStationaryGroundBody;
typedef enum RgnStationaryVisibilityPolicy {
    RGN_STATIONARY_VISIBILITY_MATERIALIZED = 0,
    RGN_STATIONARY_VISIBILITY_DEFERRED = 1
} RgnStationaryVisibilityPolicy;
typedef struct RgnStationaryGroundQuery {
    uint32_t struct_size, struct_version;
    /** Borrowed separately: extending a body never shifts this query’s ABI fields. */
    const RgnStationaryGroundBody* mover;
    RgnVec3 target;
    float clearance_radius, seed_deviation;
    uint64_t maximum_bodies, maximum_pair_checks;
    /** ABI 1.135 optional tail. Omitted retains materialized visibility.
     * Deferred supports CPU reverse LPA/D* only; no backend fallback. */
    uint32_t visibility_policy;
} RgnStationaryGroundQuery;
typedef struct RgnStationaryGroundWork {
    uint32_t struct_size, struct_version;
    uint64_t broad_visits, pair_checks, terrain_checks;
} RgnStationaryGroundWork;
typedef struct RgnStationaryGroundInfo {
    uint32_t struct_size, struct_version, status, reserved;
    uint64_t written, expanded_nodes;
} RgnStationaryGroundInfo;
static inline RgnStationaryGroundBody
rgn_stationary_ground_body_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnStationaryGroundBody result{};
#else
    RgnStationaryGroundBody result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    return result;
}
#define RGN_STATIONARY_GROUND_BODY_INIT rgn_stationary_ground_body_init()
static inline RgnStationaryGroundQuery
rgn_stationary_ground_query_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnStationaryGroundQuery result{};
#else
    RgnStationaryGroundQuery result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    result.visibility_policy = RGN_CONFIG_PATHFINDING_STATIONARY_GROUND_VISIBILITY_POLICY;
    return result;
}
#define RGN_STATIONARY_GROUND_QUERY_INIT rgn_stationary_ground_query_init()
static inline RgnStationaryGroundWork
rgn_stationary_ground_work_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnStationaryGroundWork result{};
#else
    RgnStationaryGroundWork result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    return result;
}
#define RGN_STATIONARY_GROUND_WORK_INIT rgn_stationary_ground_work_init()
static inline RgnStationaryGroundInfo
rgn_stationary_ground_info_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnStationaryGroundInfo result{};
#else
    RgnStationaryGroundInfo result = {0};
#endif
    result.struct_size = sizeof(result);
    result.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    result.status = RGN_PATH_INVALID_REQUEST;
    return result;
}
#define RGN_STATIONARY_GROUND_INFO_INIT rgn_stationary_ground_info_init()
/** ABI 1.137 explicitly granted stationary Ground cohort preparation.
 * No publication/movement authority. Sources and arrays are borrowed until return;
 * ALL native capture is admitted on control.memory_budget before world callbacks.
 * Callers revalidate host intentions/observations and source_status before atomic
 * publication and reserved execution. Transport handles/caller buffers are separate.
 * Required nonzero ceilings never follow individual guidance permission. */
typedef struct RgnPreparedStationaryCohort RgnPreparedStationaryCohort;
typedef struct RgnStationaryCohortMember {
    uint32_t struct_size, struct_version;
    uint64_t identity, intention_revision;
    const RgnMovementController* configuration;
    const RgnRetainedConstraint* terrain;
    RgnTrajectoryConstraintStamp expected_source;
    RgnMovementState initial;
    RgnVec3 center_offset, target;
    /** clearance_radius is nonnegative EXTRA clearance of the compatible oracle;
     * baked Ground may use zero. body_radius independently encloses the profile. */
    float body_radius, clearance_radius, arrival_precision;
    uint32_t visibility_policy;
    uint64_t maximum_pair_checks;
    const RgnIncrementalSettings* routing;
    const RgnMovementPredictionMode* modes;
    uint64_t mode_count;
    const struct RgnExecutionControl* control;
} RgnStationaryCohortMember;
static inline RgnStationaryCohortMember
rgn_stationary_cohort_member_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
    RgnStationaryCohortMember value;
    const RgnMovementState initial = RGN_MOVEMENT_STATE_INIT;
    // Exactly one live local ABI object; the extent is sizeof that same object.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memset(&value, 0, sizeof(value));
    value.struct_size = sizeof(value);
    value.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    value.initial = initial;
    value.visibility_policy = RGN_CONFIG_PATHFINDING_STATIONARY_GROUND_VISIBILITY_POLICY;
    return value;
}
#define RGN_STATIONARY_COHORT_MEMBER_INIT rgn_stationary_cohort_member_init()
typedef struct RgnStationaryCohortGrant {
    uint32_t struct_size, struct_version;
    uint64_t maximum_bodies, maximum_orders, maximum_certificate_checks;
    float tracking_margin;
    uint32_t reserved;
    const RgnMotionScheduleSettings* forecast;
} RgnStationaryCohortGrant;
static inline RgnStationaryCohortGrant
rgn_stationary_cohort_grant_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
    RgnStationaryCohortGrant value;
    // Exactly one live local ABI object; the extent is sizeof that same object.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memset(&value, 0, sizeof(value));
    value.struct_size = sizeof(value);
    value.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    value.tracking_margin = RGN_CONFIG_RUNTIME_RESERVATION_RECOVERY_TRACKING_MARGIN;
    return value;
}
#define RGN_STATIONARY_COHORT_GRANT_INIT rgn_stationary_cohort_grant_init()
typedef struct RgnStationaryCohortInfo {
    uint32_t struct_size, struct_version;
    RgnMovementPreparationStatus status;
    uint32_t exhausted_order_space;
    uint64_t members, orders, candidates, certificates, physical_steps, certificate_checks,
        observed_admitted_bytes;
    double begin_seconds, end_seconds;
    uint32_t has_grant, reserved;
    uint64_t maximum_bodies, maximum_orders, maximum_certificate_checks;
    float tracking_margin;
    uint32_t reserved2;
    RgnMotionScheduleSettings forecast;
    /** ABI 1.138 tail. Each index refers to the frozen member input when its
     * fixed flag is zero, or the fixed-body input otherwise. A witnessed tube
     * conflict does not imply physical penetration or general infeasibility.
     * The full tail is required for has_initial_conflict to become nonzero;
     * the ABI 1.137 prefix remains accepted and bounded by its struct_size. */
    uint32_t has_initial_conflict, first_fixed;
    uint64_t first_index;
    uint32_t second_fixed, reserved3;
    uint64_t second_index;
} RgnStationaryCohortInfo;
static inline RgnStationaryCohortInfo
rgn_stationary_cohort_info_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
    RgnStationaryCohortInfo value;
    const RgnMotionScheduleSettings forecast = RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    // Exactly one live local ABI object; the extent is sizeof that same object.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memset(&value, 0, sizeof(value));
    value.struct_size = sizeof(value);
    value.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    value.status = RGN_MOVEMENT_PREPARATION_INVALID_REQUEST;
    value.forecast = forecast;
    return value;
}
#define RGN_STATIONARY_COHORT_INFO_INIT rgn_stationary_cohort_info_init()
typedef struct RgnStationaryCohortReceipt {
    uint32_t struct_size, struct_version;
    uint64_t identity, intention_revision;
    RgnMovementState initial;
    RgnVec3 center_offset;
    float body_radius;
    RgnTrajectoryConstraintStamp source;
    uint64_t pair_checks, expanded_nodes;
} RgnStationaryCohortReceipt;
static inline RgnStationaryCohortReceipt
rgn_stationary_cohort_receipt_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
    RgnStationaryCohortReceipt value;
    const RgnMovementState initial = RGN_MOVEMENT_STATE_INIT;
    // Exactly one live local ABI object; the extent is sizeof that same object.
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    memset(&value, 0, sizeof(value));
    value.struct_size = sizeof(value);
    value.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    value.initial = initial;
    return value;
}
#define RGN_STATIONARY_COHORT_RECEIPT_INIT rgn_stationary_cohort_receipt_init()
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_prepare(const RgnStationaryCohortMember*,
                              uint64_t count,
                              uint64_t stride,
                              const RgnStationaryGroundBody*,
                              uint64_t fixed_count,
                              uint64_t fixed_stride,
                              const RgnStationaryCohortGrant*,
                              const struct RgnExecutionControl*,
                              RgnPreparedStationaryCohort**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_stationary_cohort_destroy(RgnPreparedStationaryCohort*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_info(const RgnPreparedStationaryCohort*, RgnStationaryCohortInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_member(
    const RgnPreparedStationaryCohort*, uint64_t, RgnStationaryCohortReceipt*);
/** Full occupied traces include initial waits/common-horizon terminal holds.
 * Copies are all-or-none; insufficient capacity writes the required count only. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_stationary_cohort_order(const RgnPreparedStationaryCohort*, uint64_t*, uint64_t, uint64_t*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_points(
    const RgnPreparedStationaryCohort*, uint64_t, RgnTimedPoint*, uint64_t, uint64_t*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_candidate(
    const RgnPreparedStationaryCohort*, uint64_t, RgnPreparedMovement**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_stationary_cohort_source_status(
    const RgnPreparedStationaryCohort*, RgnMovementPreparationStatus*);

/** All records, arrays and controls are borrowed synchronously; no callbacks are retained.
 * All geometric settings/quotas are required. Include every fixed occupation except the
 * mover; all velocity/acceleration must be exactly zero. Radius bounds every orientation.
 * routing must supply a shared memory ledger; execution may use the same ledger only.
 * Work counters are cumulative input/output, including work consumed before refusal.
 * Output must not alias any input/work/info. Refusal leaves every output point untouched;
 * success writes only info.written points. Body and output staging is also ledger-admitted.
 * The caller owns immutable observations, revision checks, fitting, swept-body/dynamics
 * certification and atomic installation. Terrain callbacks certify whole swept spheres.
 * Corner seeds are augmented by pair-neck exits only on NO_PATH, under cumulative
 * pair/expansion quotas and unchanged peak node/arc/memory limits. Both graphs are
 * incomplete: NO_PATH means no proposal in those graphs, not geometric impossibility.
 * Unsupported mode/backend combinations return NOT_SUPPORTED; no CPU fallback.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_stationary_ground_propose(const RgnStationaryGroundQuery*,
                                         const RgnStationaryGroundBody*,
                                         uint64_t count,
                                         uint64_t stride,
                                         const RgnTrajectoryConstraint*,
                                         const RgnIncrementalSettings*,
                                         const RgnExecutionControl*,
                                         RgnStationaryGroundWork*,
                                         RgnVec3* output,
                                         uint64_t capacity,
                                         RgnStationaryGroundInfo*);

/** ABI 1.131: native structural upper bound for stationary route output capacity.
 * Pure metadata, no allocation, callbacks or quota consumption; output receives a
 * bound capped by maximum_nodes. No route existence/validity guarantee. On platforms
 * where an input exceeds size_t, or on null output, returns INVALID_ARGUMENT and
 * leaves output untouched. Existing proposal calls may still use smaller buffers.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_stationary_ground_capacity(
    uint64_t bodies, uint64_t maximum_nodes, uint64_t* output);

typedef enum RgnReservationRouteAlgorithm {
    RGN_RESERVATION_ROUTE_SPATIAL_EXCLUSION = 0,
    /** Shared fixed-world Ground goals: subset placement using user waypoint precision.
     * Unsupported compound/action/moving-frame plans return invalid request. */
    RGN_RESERVATION_ROUTE_ARRIVAL_SUBREGIONS = 1
} RgnReservationRouteAlgorithm;
typedef struct RgnReservationRouteCatalogSettings {
    uint32_t struct_size, struct_version;
    uint32_t algorithm;
    float exclusion_radius;
    uint64_t maximum_routes, maximum_bytes;
} RgnReservationRouteCatalogSettings;
#define RGN_RESERVATION_ROUTE_CATALOG_SETTINGS_INIT                                                \
    {sizeof(RgnReservationRouteCatalogSettings),                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_ALGORITHM,                                       \
     RGN_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_EXCLUSION_RADIUS,                                \
     RGN_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_MAXIMUM_ROUTES,                                  \
     RGN_CONFIG_RUNTIME_RESERVATION_ROUTE_CATALOG_MAXIMUM_BYTES}
/** Output buffers are admitted before any publication. selected_routes holds zero-based
 * per-agent input/generated route indices. Failed domain results return selected_count=0.
 * Metrics measure bounded native work; generation retained bytes exclude backend scratch
 * governed by the Engine ledger, conversion storage and reservation-table transaction storage. */
typedef struct RgnReservationCatalogBuffer {
    uint32_t struct_size, struct_version;
    RgnReservationRecoveryBuffer* recovery;
    uint64_t* selected_routes;
    uint64_t selected_capacity, selected_count;
    uint64_t high_level_admissions, expansions, conflict_witnesses, peak_admitted_bytes;
    double total_arrival_seconds;
    uint64_t fine_queries, prepared_routes, peak_retained_preparation_bytes;
    /** ABI 1.139 optional output group; written only when all three fields fit.
     * Original 104-byte prefix remains accepted. point_limited is 0 or 1; a value
     * of 1 reports stopped optional acquisition, not search/publication success. */
    uint64_t prepared_agents, supplied_points, point_limited;
} RgnReservationCatalogBuffer;
#define RGN_RESERVATION_CATALOG_BUFFER_INIT                                                        \
    {sizeof(RgnReservationCatalogBuffer),                                                          \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     NULL,                                                                                         \
     NULL,                                                                                         \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0.0,                                                                                          \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_preview_catalog(const RgnReservations*,
                                 const RgnPreparedReservationCatalog*,
                                 uint64_t,
                                 const RgnReservationRecoverySettings*,
                                 RgnReservationCatalogBuffer*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_reservations_publish_catalog(RgnReservations*,
                                 const RgnPreparedReservationCatalog*,
                                 uint64_t,
                                 const RgnReservationRecoverySettings*,
                                 RgnReservationCatalogBuffer*);
/** Model observations accept null dynamics for kinematic observations. Optional parallel
 * callback/context arrays supply pure action predictions. No Java-side routing algorithm. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replan_catalog(RgnNavigationEngine*,
                                     RgnReservations*,
                                     const RgnReservationModelObservation*,
                                     uint64_t,
                                     const RgnReservationRouteCatalogSettings*,
                                     const RgnReservationRecoverySettings*,
                                     RgnReservationCatalogBuffer*,
                                     const RgnActionPredictionCallback*,
                                     void* const*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_catalog(RgnNavigationEngine*,
                                       RgnReservations*,
                                       const RgnReservationModelObservation*,
                                       uint64_t,
                                       const RgnVec3*,
                                       const RgnReservationRouteCatalogSettings*,
                                       const RgnReservationRecoverySettings*,
                                       RgnReservationCatalogBuffer*,
                                       const RgnActionPredictionCallback*,
                                       void* const*);

/** Complete isolated playback forecast; source cursor unchanged. Callback/data are borrowed
 * synchronously. Null callback refuses encountered actions. Capacity >= maximum_steps + 2 is
 * required before calling the host. No partial points are returned on refusal. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_playback_schedule(const RgnNavigationPlayback*,
                                 const RgnMovementState*,
                                 const RgnMotionScheduleSettings*,
                                 RgnActionPredictionCallback,
                                 void*,
                                 RgnTimedPoint*,
                                 uint64_t,
                                 uint64_t*,
                                 RgnMovementState*,
                                 uint64_t*,
                                 uint32_t*);

/** ABI 1.105: atomic recovery of a mixed group of continuous models and externally
 * predicted action routes. One optional predictor/context per observation. Arrays and callbacks
 * are synchronous borrows. Full-body predictors belong to each driven observation; do not also
 * supply a MovementState predictor for that agent. Failure preserves all
 * live cursors and reservations. The caller serializes terrain, table and observations. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_recover_playback(RgnNavigationEngine*,
                                       RgnReservations*,
                                       const RgnReservationModelObservation*,
                                       uint64_t,
                                       const RgnActionPredictionCallback*,
                                       void* const*,
                                       const RgnReservationRecoverySettings*,
                                       RgnReservationRecoveryBuffer*);

/** ABI 1.106: atomically replan unengaged routes, including predicted external actions.
 * Optional destinations replace each goal; null retains goals. Actions already running are
 * refused. Driven observations may carry full-body action predictors. Same synchronous
 * borrowed callback contract as recover_playback; no Engine reentry or world/table mutation. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replan_playback(RgnNavigationEngine*,
                                      RgnReservations*,
                                      const RgnReservationModelObservation*,
                                      uint64_t,
                                      const RgnActionPredictionCallback*,
                                      void* const*,
                                      const RgnVec3*,
                                      const RgnReservationRecoverySettings*,
                                      RgnReservationRecoveryBuffer*);

/** ABI 1.107: assign reachable formation targets and atomically reserve composite routes.
 * Pure borrowed predictors may be called concurrently by formation workers. No Engine
 * reentry, live movement or world/table mutation. Engaged actions cannot be replaced. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_formation_playback(RgnNavigationEngine* engine,
                                         RgnReservations* table,
                                         const RgnReservationModelObservation* observations,
                                         uint64_t count,
                                         const RgnActionPredictionCallback* predictors,
                                         void* const* contexts,
                                         const RgnPluginTransform* frame,
                                         const RgnFormationSettings* formation,
                                         const RgnFormationSlot* slots,
                                         uint64_t slotCount,
                                         const RgnReservationRecoverySettings* recovery,
                                         RgnFormationInfo* placement,
                                         RgnFormationAssignment* assignments,
                                         uint64_t assignmentCapacity,
                                         RgnReservationRecoveryBuffer* output);

/** ABI 1.108: compare and atomically replace reserved routes with pure action prediction.
 * Same borrowed callback rules as recover_playback. Both candidates preserve their per-edge
 * provider provenance. Engaged actions cannot be replaced; unsupported mixed models refuse. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_traffic_playback(RgnNavigationEngine* engine,
                                       RgnReservations* table,
                                       const RgnReservationModelObservation* observations,
                                       uint64_t count,
                                       const RgnActionPredictionCallback* predictors,
                                       void* const* contexts,
                                       const RgnTrafficSettings* traffic,
                                       const RgnReservationRecoverySettings* recovery,
                                       RgnReservationRecoveryBuffer* current,
                                       RgnReservationRecoveryBuffer* candidate,
                                       RgnTrafficInfo* info);

/** ABI 1.98: reserved action tick. On reservation refusal only conflict is written;
 * state and next_elapsed remain untouched. Does not mutate playback or action lifecycle. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_reserved_step(const RgnActionTrajectory*,
                                    float elapsed,
                                    const RgnReservations*,
                                    uint64_t revision,
                                    uint64_t identity,
                                    float radius,
                                    const RgnVec3* offset,
                                    const RgnMovementState* observed,
                                    float dt,
                                    RgnMovementState* state,
                                    float* next_elapsed,
                                    RgnReservationConflict* conflict);

/** ABI 1.97: pure action playback and bounded fixed-tick preview.
 * Schedule capacity must be at least maximum_steps + 2 before any host sample is called.
 * Zero goal dwell composes a moving endpoint; positive dwell requires a resting endpoint.
 * Neither operation executes action handlers or certifies swept collision. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_advance(const RgnActionTrajectory*,
                              float elapsed_seconds,
                              float delta_time,
                              RgnMovementState* output,
                              float* next_elapsed_seconds);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_schedule(const RgnActionTrajectory*,
                               float elapsed_seconds,
                               const RgnMotionScheduleSettings*,
                               RgnTimedPoint*,
                               uint64_t capacity,
                               uint64_t* count,
                               RgnMovementState* terminal,
                               uint64_t* steps,
                               uint32_t* path_status);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_action_trajectory_destroy(RgnActionTrajectory* trajectory);
/** Endpoint velocity is pre-contact. Rejects non-finite/out-of-range time without writing output.
 */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_action_trajectory_sample(
    const RgnActionTrajectory* trajectory, float seconds, RgnMovementState* output);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_driven_schedule(const RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* agent,
                                      const RgnDrivenInput* input,
                                      const RgnMotionScheduleSettings* settings,
                                      RgnTimedPoint* points,
                                      uint64_t capacity,
                                      RgnDrivenScheduleInfo* output);

typedef struct RgnMovingFormation RgnMovingFormation;
enum {
    RGN_MOVING_FORMATION_MODE_RIGID = 0,
    RGN_MOVING_FORMATION_MODE_ADAPTIVE = 1
};
enum {
    RGN_MOVING_FORMATION_FAILURE_NONE = 0,
    RGN_MOVING_FORMATION_FAILURE_INVALID_INPUT = 1,
    RGN_MOVING_FORMATION_FAILURE_UNSUPPORTED_CAPABILITY = 2,
    RGN_MOVING_FORMATION_FAILURE_TERRAIN = 3,
    RGN_MOVING_FORMATION_FAILURE_SEPARATION = 4,
    RGN_MOVING_FORMATION_FAILURE_DYNAMICS = 5,
    RGN_MOVING_FORMATION_FAILURE_RESERVATION = 6,
    RGN_MOVING_FORMATION_FAILURE_INTERRUPTED = 7
};
enum {
    RGN_MOVING_FORMATION_EXECUTION_REST_AT_KNOTS = 0,
    RGN_MOVING_FORMATION_EXECUTION_CONTINUOUS = 1
};

typedef struct RgnMovingFormationStepInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t status;
    uint32_t failure;
    uint64_t next_point;
    double seconds;
    uint32_t completed;
    uint32_t reserved;
    uint64_t output_count;
} RgnMovingFormationStepInfo;
#define RGN_MOVING_FORMATION_STEP_INFO_INIT                                                        \
    {sizeof(RgnMovingFormationStepInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0, 0.0, 0, 0, 0}

enum {
    RGN_AVOIDANCE_MOTION_ORCA = 0,
    RGN_AVOIDANCE_MOTION_RECIPROCAL_BRAKING = 1
};
enum {
    RGN_AVOIDANCE_STEP_SUCCESS = 0,
    RGN_AVOIDANCE_STEP_INVALID_INPUT = 1,
    RGN_AVOIDANCE_STEP_UNSUPPORTED_CAPABILITY = 2,
    RGN_AVOIDANCE_STEP_BUDGET_EXHAUSTED = 3,
    RGN_AVOIDANCE_STEP_TERRAIN_REJECTED = 4,
    RGN_AVOIDANCE_STEP_COLLISION_REJECTED = 5
};
/* Size48. callback constraint retained through RgnRetainedConstraint, not borrowed callbacks. */
typedef struct RgnAvoidanceMotionSettings {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t algorithm;
    uint32_t reserved;
    uint64_t maximum_iterations;
    const RgnRetainedConstraint* terrain;
    float clearance_radius;
    RgnVec3 center_offset;
} RgnAvoidanceMotionSettings;
#define RGN_AVOIDANCE_MOTION_SETTINGS_INIT                                                         \
    {sizeof(RgnAvoidanceMotionSettings),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_AVOIDANCE_MOTION_ALGORITHM,                                                        \
     0u,                                                                                           \
     RGN_CONFIG_AVOIDANCE_MOTION_MAXIMUM_ITERATIONS,                                               \
     NULL,                                                                                         \
     0.0f,                                                                                         \
     {0.0f, 0.0f, 0.0f}}
/* Size32. iterations sums projection sweeps, diagnostic only. */
typedef struct RgnAvoidanceStepInfo {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t status;
    uint32_t reserved;
    uint64_t agent;
    uint64_t iterations;
} RgnAvoidanceStepInfo;
#define RGN_AVOIDANCE_STEP_INFO_INIT                                                               \
    {sizeof(RgnAvoidanceStepInfo),                                                                 \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_AVOIDANCE_STEP_SUCCESS,                                                                   \
     0u,                                                                                           \
     0u,                                                                                           \
     0u}

typedef struct RgnMovingFormationSettings {
    uint32_t struct_size, struct_version, mode, reserved;
    const RgnFormationSettings* formation;
    const RgnMotionScheduleSettings* schedule;
    float maximum_probe_distance, probe_resolution, look_ahead_distance;
    uint32_t reserved2;
    uint64_t maximum_frames, maximum_checks;
    /** ABI 1.116: continuous execution; the legacy 64-byte prefix keeps rest-at-knots. */
    uint32_t execution_mode, reserved3;
    const RgnNavigationTrajectorySettings* fitting;
    const RgnSmoothingSettings* smoothing;
    uint64_t maximum_retiming_passes;
    float retiming_scale;
    uint32_t reserved4;
    /** ABI 1.116: agent_count body-center offsets; NULL selects zero offsets. */
    const RgnVec3* reservation_offsets;
    const RgnExecutionControl* execution;
} RgnMovingFormationSettings;
#define RGN_MOVING_FORMATION_SETTINGS_INIT                                                         \
    {sizeof(RgnMovingFormationSettings),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_MOTION_MOVING_FORMATION_MODE,                                                      \
     0,                                                                                            \
     NULL,                                                                                         \
     NULL,                                                                                         \
     RGN_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_PROBE_DISTANCE,                                    \
     RGN_CONFIG_MOTION_MOVING_FORMATION_PROBE_RESOLUTION,                                          \
     RGN_CONFIG_MOTION_MOVING_FORMATION_LOOK_AHEAD_DISTANCE,                                       \
     0,                                                                                            \
     RGN_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_FRAMES,                                            \
     RGN_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_CHECKS,                                            \
     RGN_CONFIG_MOTION_MOVING_FORMATION_EXECUTION_MODE,                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     NULL,                                                                                         \
     RGN_CONFIG_MOTION_MOVING_FORMATION_MAXIMUM_RETIMING_PASSES,                                   \
     RGN_CONFIG_MOTION_MOVING_FORMATION_RETIMING_SCALE,                                            \
     0,                                                                                            \
     NULL,                                                                                         \
     NULL}
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_moving_formation_copy_offsets(
    const RgnMovingFormation*, uint64_t first, uint64_t count, RgnVec3*);

typedef struct RgnMovingFormationAgent {
    uint64_t id;
    const RgnNavigationAgentProfile* profile;
    const RgnMovementState* observed;
    const RgnRetainedConstraint* terrain;
    float clearance_radius, reservation_radius;
} RgnMovingFormationAgent;
typedef struct RgnMovingFormationInfo {
    uint32_t struct_size, struct_version, status, failure;
    uint64_t checks, steps, legs, failed_agent, failed_frame, frame_count, track_count;
    RgnReservationConflict admission;
    /** ABI 1.118: optional terminal restoration, independent of primary success.
     * Legacy 104-byte outputs remain accepted; partial 105..119-byte tails are refused. */
    uint32_t restoration_attempted, restoration_status, restoration_failure, reserved;
} RgnMovingFormationInfo;
#define RGN_MOVING_FORMATION_INFO_INIT                                                             \
    {sizeof(RgnMovingFormationInfo),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     RGN_RESERVATION_CONFLICT_INIT,                                                                \
     0,                                                                                            \
     0,                                                                                            \
     0,                                                                                            \
     0}
typedef struct RgnMovingFormationFrame {
    RgnPluginTransform frame;
    float measured_width, selected_width;
    uint32_t shape, narrowed, reserved;
    uint64_t columns;
    double seconds;
} RgnMovingFormationFrame;
typedef struct RgnMovingFormationTrack {
    uint64_t agent, point_count;
    float radius;
    uint32_t reserved;
} RgnMovingFormationTrack;
/** Synchronous preparation from individually retained terrain constraints. A nonnull table
 * additionally admits all tracks atomically; callers serialize terrain edits/table-clock changes.
 * Profiles start at rest and must permit lateral motion. No driven/action executor is inferred.
 * The returned result is immutable and must be destroyed even when its path status is a refusal.
 * The handle is allocated before admission, so output allocation cannot fail after publication. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_moving_formation_build(const RgnMovingFormationSettings*,
                                      const RgnMovingFormationAgent*,
                                      uint64_t,
                                      const RgnPluginTransform*,
                                      uint64_t,
                                      RgnReservations*,
                                      uint64_t,
                                      RgnMovingFormation**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_moving_formation_destroy(RgnMovingFormation*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_moving_formation_info(const RgnMovingFormation*, RgnMovingFormationInfo*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_moving_formation_copy_frames(
    const RgnMovingFormation*, uint64_t first, uint64_t count, RgnMovingFormationFrame*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_moving_formation_copy_tracks(
    const RgnMovingFormation*, uint64_t first, uint64_t count, RgnMovingFormationTrack*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_moving_formation_copy_points(
    const RgnMovingFormation*, uint64_t track, uint64_t first, uint64_t count, RgnTimedPoint*);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_cancellation_create(RgnCancellationToken** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_cancellation_cancel(RgnCancellationToken* value);
RGN_NATIVE_API void RGN_NATIVE_CALL
rgn_navigation_cancellation_destroy(RgnCancellationToken* value);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_moving_formation_step(const RgnMovingFormation* value,
                                     uint64_t point,
                                     const RgnMovementState* const* observations,
                                     uint64_t count,
                                     RgnReservations* table,
                                     uint64_t revision,
                                     const RgnExecutionControl* execution,
                                     RgnMovingFormationStepInfo* info,
                                     RgnMovementState* const* next_states,
                                     RgnMovementCommand* const* next_commands);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_sample_span(const RgnNavigationTrajectory* trajectory,
                                      uint64_t span,
                                      float parameter,
                                      RgnNavigationTrajectorySample* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_prepare_moving_formation(
    RgnNavigationEngine* engine,
    RgnReservations* table,
    const RgnReservationRecoveryObservation* observations,
    uint64_t count,
    const RgnPluginTransform* frames,
    uint64_t frameCount,
    const RgnMovingFormationSettings* settings,
    RgnMovingFormation** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_update_moving_formation(RgnNavigationEngine* engine,
                                              RgnMovingFormation* program,
                                              const RgnReservationRecoveryObservation* observations,
                                              uint64_t count,
                                              const RgnExecutionControl* execution,
                                              RgnMovingFormationStepInfo* info,
                                              RgnMovementState* const* next_states,
                                              RgnMovementCommand* const* next_commands);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_observe_motion(RgnAvoidanceSystem* value,
                             uint64_t agent,
                             const RgnNavigationAgentProfile* profile,
                             const RgnMovementState* state,
                             const RgnAvoidanceMotionSettings* settings);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_update_motion(
    RgnAvoidanceSystem* value, uint64_t agent, const RgnMovementState* state);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_clear_motion(RgnAvoidanceSystem* value, uint64_t agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_last_step(const RgnAvoidanceSystem* value, RgnAvoidanceStepInfo* output);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_motion_state(
    const RgnAvoidanceSystem* value, uint64_t agent, RgnMovementState* output);

/// Caller-owned, physically certified forecast and its captured constraint generations.
/// A successful forecast has one stamp per chord and a final stationary hold.
typedef struct RgnTrafficForecast {
    uint32_t struct_size, struct_version;
    uint32_t path_status, reserved;
    const RgnReservationRecoverySchedule* schedule;
    const RgnTimedPoint* points;
    uint64_t point_count;
    const RgnTrajectoryConstraintStamp* stamps;
    uint64_t stamp_count;
    float maximum_speed;
    RgnVec3 destination;
} RgnTrafficForecast;
#define RGN_TRAFFIC_FORECAST_INIT                                                                  \
    {sizeof(RgnTrafficForecast),                                                                   \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_PATH_SUCCESS,                                                                             \
     0u,                                                                                           \
     NULL,                                                                                         \
     NULL,                                                                                         \
     0u,                                                                                           \
     NULL,                                                                                         \
     0u,                                                                                           \
     0.0f,                                                                                         \
     {0.0f, 0.0f, 0.0f}}
/// Compare complete forecasts through the retained traffic policy without publishing reservations.
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_traffic_compare_forecasts(const RgnTrafficForecast* current,
                              const RgnTrafficForecast* candidate,
                              const RgnNavigationQueryPolicy* traffic,
                              const RgnTrafficSettings* settings,
                              const RgnExecutionControl* execution,
                              RgnTrafficInfo* output);

typedef struct RgnAvoidanceMotionIntent {
    uint32_t struct_size, struct_version;
    uint64_t agent;
    const RgnMovementController* controller;
    uint64_t revision;
} RgnAvoidanceMotionIntent;
typedef enum RgnAvoidanceForecastAlgorithm {
    RGN_AVOIDANCE_FORECAST_DESTINATION = 0,
    RGN_AVOIDANCE_FORECAST_STOPPING = 1
} RgnAvoidanceForecastAlgorithm;
typedef struct RgnAvoidanceIntentSettings {
    uint32_t struct_size, struct_version;
    uint64_t maximum_agents, maximum_forecast_steps, maximum_pair_checks, maximum_bytes;
    uint64_t retry_steps;
    const RgnExecutionControl* execution;
    /* ABI 1.121; omitted by an older 56-byte caller: destination. */
    uint32_t forecast_algorithm;
} RgnAvoidanceIntentSettings;
#define RGN_AVOIDANCE_MOTION_INTENT_INIT                                                           \
    {sizeof(RgnAvoidanceMotionIntent), RGN_NATIVE_STRUCT_VERSION_1, 0, NULL, 0}
#define RGN_AVOIDANCE_INTENT_SETTINGS_INIT                                                         \
    {sizeof(RgnAvoidanceIntentSettings),                                                           \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
     RGN_CONFIG_AVOIDANCE_INTENT_MAXIMUM_AGENTS,                                                   \
     RGN_CONFIG_AVOIDANCE_INTENT_MAXIMUM_FORECAST_STEPS,                                           \
     RGN_CONFIG_AVOIDANCE_INTENT_MAXIMUM_PAIR_CHECKS,                                              \
     RGN_CONFIG_AVOIDANCE_INTENT_MAXIMUM_BYTES,                                                    \
     RGN_CONFIG_AVOIDANCE_INTENT_RETRY_STEPS,                                                      \
     NULL,                                                                                         \
     RGN_AVOIDANCE_FORECAST_DESTINATION}
typedef enum RgnAvoidanceIntentStatus {
    RGN_AVOIDANCE_INTENT_NOT_REQUESTED = 0,
    RGN_AVOIDANCE_INTENT_SUCCESS = 1,
    RGN_AVOIDANCE_INTENT_INVALID_INPUT = 2,
    RGN_AVOIDANCE_INTENT_UNSUPPORTED_CAPABILITY = 3,
    RGN_AVOIDANCE_INTENT_STALE = 4,
    RGN_AVOIDANCE_INTENT_FORECAST_REJECTED = 5,
    RGN_AVOIDANCE_INTENT_CONFLICT = 6,
    RGN_AVOIDANCE_INTENT_BUDGET_EXHAUSTED = 7,
    RGN_AVOIDANCE_INTENT_INTERRUPTED = 8,
    RGN_AVOIDANCE_INTENT_PHYSICAL_REJECTED = 9
} RgnAvoidanceIntentStatus;
typedef enum RgnAvoidanceAdmission {
    RGN_AVOIDANCE_ADMISSION_NONE = 0,
    RGN_AVOIDANCE_ADMISSION_REACTIVE = 1,
    RGN_AVOIDANCE_ADMISSION_FORECAST = 2,
    RGN_AVOIDANCE_ADMISSION_RETAINED_FORECAST = 3
} RgnAvoidanceAdmission;
typedef struct RgnAvoidanceIntentInfo {
    uint32_t struct_size, struct_version;
    uint32_t admission, status, forecast_status, reactive_status;
    uint64_t agent, other_agent, reactive_agent;
    uint64_t forecast_steps, pair_checks, retained_bytes;
    double conflict_seconds;
    uint64_t reactive_iterations;
    uint32_t reused_refusal, reserved;
} RgnAvoidanceIntentInfo;
#define RGN_AVOIDANCE_INTENT_INFO_INIT                                                             \
    {sizeof(RgnAvoidanceIntentInfo),                                                               \
     RGN_NATIVE_STRUCT_VERSION_1,                                                                  \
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
     0.0,                                                                                          \
     0,                                                                                            \
     0,                                                                                            \
     0}
// Inputs/controllers are borrowed synchronously. A null controller explicitly denotes
// stationary occupation, requiring zero observed velocity/acceleration and preference.
// Every solver participant appears exactly once. The returned typed diagnostic describes
// admission/refusal; a valid request returns SUCCESS even when no state was published.
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_step_intents(RgnAvoidanceSystem* system,
                           const RgnAvoidanceMotionIntent* intents,
                           uint64_t count,
                           const RgnAvoidanceIntentSettings* settings,
                           RgnAvoidanceIntentInfo* output);

/** ABI 1.119: owner-thread preparation with optional borrowed worker execution.
 * Capture owns immutable inputs. Execute creates no thread and may run once.
 * The owner must withdraw/join queued execution before destroying the handle.
 * Destroy refuses another thread or active execution and leaves the handle valid.
 * Retain publishes only a candidate; its preparation control ends on success.
 * Admission checks both preparation and live control through physical publication. */
typedef struct RgnPreparedAvoidanceIntents RgnPreparedAvoidanceIntents;
typedef enum RgnAvoidanceIntentCaptureStart {
    RGN_AVOIDANCE_INTENT_CAPTURE_PREPARED_COMMAND = 0,
    RGN_AVOIDANCE_INTENT_CAPTURE_CONTROLLER_OBSERVATION = 1
} RgnAvoidanceIntentCaptureStart;
typedef enum RgnAvoidanceIntentExecutionThread {
    RGN_AVOIDANCE_INTENT_EXECUTION_OWNER = 0,
    RGN_AVOIDANCE_INTENT_EXECUTION_WORKER = 1
} RgnAvoidanceIntentExecutionThread;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_capture_intents(RgnAvoidanceSystem* system,
                              const RgnAvoidanceMotionIntent* sources,
                              uint64_t count,
                              const RgnAvoidanceIntentSettings* settings,
                              uint32_t capture_start,
                              uint32_t execution_thread,
                              RgnPreparedAvoidanceIntents** work,
                              RgnAvoidanceIntentInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_prepared_avoidance_intents_execute(RgnPreparedAvoidanceIntents* work);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_prepared_avoidance_intents_info(
    const RgnPreparedAvoidanceIntents* work, uint32_t* ready, RgnAvoidanceIntentInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_prepared_avoidance_intents_destroy(RgnPreparedAvoidanceIntents* work);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_retain_prepared_intents(
    RgnAvoidanceSystem* system, RgnPreparedAvoidanceIntents* work, uint32_t* retained);
/* At elapsed zero validate captured input preferences, allowing certified output
 * corrections. CONTROLLER_OBSERVATION derives the expected first source command.
 * Later suffixes still require exact next-command alignment. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_admit_prepared_intents(RgnAvoidanceSystem* system,
                                     RgnPreparedAvoidanceIntents* work,
                                     const RgnAvoidanceMotionIntent* sources,
                                     uint64_t count,
                                     const RgnAvoidanceIntentSettings* settings,
                                     uint64_t elapsed,
                                     RgnAvoidanceIntentInfo* info);
/* ABI 1.120: fast steps apply immediately; cold forecasts return owned pending work.
 * Execute then finish once on the same owner. Mutation/new steps invalidate pending work.
 * Both preparation and live controls apply; source revisions must track intent changes. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_begin_intent_step(RgnAvoidanceSystem* system,
                                const RgnAvoidanceMotionIntent* sources,
                                uint64_t count,
                                const RgnAvoidanceIntentSettings* settings,
                                uint32_t execution_thread,
                                RgnPreparedAvoidanceIntents** work,
                                RgnAvoidanceIntentInfo* info);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_finish_intent_step(RgnAvoidanceSystem* system,
                                 RgnPreparedAvoidanceIntents* work,
                                 const RgnAvoidanceMotionIntent* sources,
                                 uint64_t count,
                                 const RgnAvoidanceIntentSettings* settings,
                                 RgnAvoidanceIntentInfo* info);

typedef struct RgnNativeApi {
    uint32_t struct_size;
    uint32_t struct_version;
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t abi_patch;
    RgnNativeCapabilityFlags capabilities;
    // NOLINTNEXTLINE(modernize-redundant-void-arg): the function table is consumed directly from C.
    uint32_t(RGN_NATIVE_CALL* api_version)(void);
    RgnNavigationStatus(RGN_NATIVE_CALL* get_version)(RgnNativeVersionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* get_last_error)(RgnErrorInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_create)(const RgnNavigationVolumeCreateInfo*,
                                                        RgnNavigationVolume**);
    void(RGN_NATIVE_CALL* volume_destroy)(RgnNavigationVolume*);
    uint64_t(RGN_NATIVE_CALL* volume_id)(const RgnNavigationVolume*);
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_set_occupied)(
        RgnNavigationVolume*, int32_t, int32_t, int32_t, int);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_find)(const RgnNavigationVolume*,
                                                    const RgnNavigationPathQuery*,
                                                    RgnNavigationPath**);
    void(RGN_NATIVE_CALL* path_destroy)(RgnNavigationPath*);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_get_count)(const RgnNavigationPath*, uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_get_point)(const RgnNavigationPath*,
                                                         uint64_t,
                                                         RgnNavigationPathPointInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_get_info)(const RgnNavigationPath*,
                                                        RgnNavigationPathInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_create)(const RgnNavigationWorldCreateInfo*,
                                                       RgnNavigationWorld**);
    void(RGN_NATIVE_CALL* world_destroy)(RgnNavigationWorld*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_add_volume)(RgnNavigationWorld*,
                                                           const RgnNavigationVolume*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_remove_volume)(RgnNavigationWorld*, uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_capture_snapshot)(const RgnNavigationWorld*,
                                                                 RgnNavigationSnapshot**);
    void(RGN_NATIVE_CALL* snapshot_destroy)(RgnNavigationSnapshot*);
    RgnNavigationStatus(RGN_NATIVE_CALL* snapshot_get_info)(const RgnNavigationSnapshot*,
                                                            RgnNavigationSnapshotInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* snapshot_find_path)(const RgnNavigationSnapshot*,
                                                             const RgnNavigationPathQuery*,
                                                             RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* scheduler_create)(const RgnNavigationSchedulerCreateInfo*,
                                                           RgnNavigationScheduler**);
    void(RGN_NATIVE_CALL* scheduler_destroy)(RgnNavigationScheduler*);
    RgnNavigationStatus(RGN_NATIVE_CALL* scheduler_submit)(RgnNavigationScheduler*,
                                                           const RgnNavigationSnapshot*,
                                                           const RgnNavigationAsyncQuery*,
                                                           RgnNavigationQuery**);
    RgnNavigationStatus(RGN_NATIVE_CALL* scheduler_get_stats)(const RgnNavigationScheduler*,
                                                              RgnNavigationSchedulerStats*);
    void(RGN_NATIVE_CALL* query_destroy)(RgnNavigationQuery*);
    uint64_t(RGN_NATIVE_CALL* query_id)(const RgnNavigationQuery*);
    RgnNavigationQueryState(RGN_NATIVE_CALL* query_state)(const RgnNavigationQuery*);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_cancel)(RgnNavigationQuery*);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_wait)(RgnNavigationQuery*, uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_get_result)(const RgnNavigationQuery*,
                                                           RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* trajectory_create)(const RgnNavigationPath*,
                                                            const RgnNavigationVolume*,
                                                            const RgnNavigationTrajectorySettings*,
                                                            RgnNavigationTrajectory**);
    void(RGN_NATIVE_CALL* trajectory_destroy)(RgnNavigationTrajectory*);
    RgnNavigationStatus(RGN_NATIVE_CALL* trajectory_get_info)(const RgnNavigationTrajectory*,
                                                              RgnNavigationTrajectoryInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* trajectory_sample)(const RgnNavigationTrajectory*,
                                                            float,
                                                            RgnNavigationTrajectorySample*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_create)(const RgnNavigationAgentProfile*,
                                                          const RgnMovementControllerSettings*,
                                                          RgnMovementController**);
    void(RGN_NATIVE_CALL* movement_destroy)(RgnMovementController*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_set_path)(RgnMovementController*,
                                                            const RgnNavigationPath*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_set_trajectory)(
        RgnMovementController*,
        const RgnNavigationPath*,
        const RgnNavigationVolume*,
        const RgnNavigationTrajectorySettings*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_update)(RgnMovementController*,
                                                          const RgnMovementState*,
                                                          float,
                                                          RgnMovementCommand*);
    void(RGN_NATIVE_CALL* movement_clear)(RgnMovementController*);
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_replace_occupied)(
        RgnNavigationVolume*, const RgnAabb*, const RgnInt3*, uint64_t, uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_create)(const RgnTriangle*,
                                                        uint64_t,
                                                        const RgnAabb*,
                                                        const RgnGroundNavigationSettings*,
                                                        RgnGroundNavigation**);
    void(RGN_NATIVE_CALL* ground_destroy)(RgnGroundNavigation*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_get_info)(const RgnGroundNavigation*,
                                                          RgnGroundNavigationInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_find_path)(const RgnGroundNavigation*,
                                                           const RgnNavigationPathQuery*,
                                                           RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_capture_debug)(const RgnGroundNavigation*,
                                                               RgnGroundDebugSnapshot**);
    void(RGN_NATIVE_CALL* ground_debug_destroy)(RgnGroundDebugSnapshot*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_debug_get_info)(const RgnGroundDebugSnapshot*,
                                                                RgnGroundDebugSnapshotInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_debug_get_tile)(const RgnGroundDebugSnapshot*,
                                                                uint64_t,
                                                                RgnGroundDebugTile*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_debug_get_polygon)(const RgnGroundDebugSnapshot*,
                                                                   uint64_t,
                                                                   RgnGroundDebugPolygon*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_debug_get_link)(const RgnGroundDebugSnapshot*,
                                                                uint64_t,
                                                                RgnGroundDebugLink*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_create)(const RgnNavigationEngineCreateInfo*,
                                                        RgnNavigationEngine**);
    void(RGN_NATIVE_CALL* engine_destroy)(RgnNavigationEngine*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_add_volume)(RgnNavigationEngine*,
                                                            const RgnNavigationVolume*,
                                                            RgnNavigationEngineRegionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_build_surface)(RgnNavigationEngine*,
                                                               const RgnTriangle*,
                                                               uint64_t,
                                                               const RgnSurfaceNavigationSettings*,
                                                               RgnNavigationEngineRegionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_build_ground)(RgnNavigationEngine*,
                                                              const RgnTriangle*,
                                                              uint64_t,
                                                              const RgnAabb*,
                                                              const RgnGroundNavigationSettings*,
                                                              RgnNavigationEngineRegionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_remove_region)(RgnNavigationEngine*,
                                                               const RgnNavigationEngineHandle*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_agent_create)(RgnNavigationEngine*,
                                                              const RgnNavigationAgentProfile*,
                                                              const RgnMovementControllerSettings*,
                                                              RgnNavigationEngineHandle*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_agent_destroy)(RgnNavigationEngine*,
                                                               const RgnNavigationEngineHandle*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate)(RgnNavigationEngine*,
                                                          const RgnNavigationEngineHandle*,
                                                          const RgnVec3*,
                                                          const RgnVec3*,
                                                          RgnNavigationEngineStartInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_cancel)(RgnNavigationEngine*,
                                                        const RgnNavigationEngineHandle*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_update)(RgnNavigationEngine*,
                                                        const RgnNavigationEngineHandle*,
                                                        const RgnMovementState*,
                                                        float,
                                                        RgnNavigationEngineFrame*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_status)(const RgnNavigationEngine*,
                                                            const RgnNavigationEngineHandle*,
                                                            RgnNavigationEngineFrame*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_route)(const RgnNavigationEngine*,
                                                           const RgnNavigationEngineHandle*,
                                                           RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_capture_ground_debug)(
        RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnGroundDebugSnapshot**);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_ground_info)(const RgnNavigationEngine*,
                                                                 const RgnNavigationEngineHandle*,
                                                                 RgnGroundNavigationInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate_query)(RgnNavigationEngine*,
                                                                const RgnNavigationEngineHandle*,
                                                                const RgnNavigationPathQuery*,
                                                                RgnNavigationEngineStartInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_build_volume)(RgnNavigationEngine*,
                                                              const RgnTriangle*,
                                                              uint64_t,
                                                              const RgnNavigationVolumeCreateInfo*,
                                                              RgnNavigationEngineRegionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_connect_regions)(RgnNavigationEngine*,
                                                                 const RgnNavigationConnection*,
                                                                 uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_build_ground_stream)(
        RgnNavigationEngine*,
        const RgnTriangle*,
        uint64_t,
        const RgnAabb*,
        const RgnGroundNavigationSettings*,
        const RgnGroundStreamingSettings*,
        RgnNavigationEngineRegionInfo*,
        RgnGroundStreamingUpdate*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_synchronize_ground_stream)(
        RgnNavigationEngine*,
        const RgnNavigationEngineHandle*,
        const RgnTriangle*,
        uint64_t,
        const RgnAabb*,
        const RgnGroundNavigationSettings*,
        const RgnGroundStreamingSettings*,
        RgnGroundStreamingUpdate*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_get_progress)(const RgnMovementController*,
                                                                RgnMovementProgress*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate_async)(RgnNavigationEngine*,
                                                                const RgnNavigationEngineHandle*,
                                                                const RgnVec3*,
                                                                const RgnVec3*,
                                                                RgnNavigationEngineRequest**);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate_through)(RgnNavigationEngine*,
                                                                  const RgnNavigationEngineHandle*,
                                                                  const RgnVec3*,
                                                                  const RgnVec3*,
                                                                  uint64_t,
                                                                  RgnNavigationEngineStartInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_append_destination)(
        RgnNavigationEngine*, const RgnNavigationEngineHandle*, const RgnVec3*);
    void(RGN_NATIVE_CALL* engine_request_destroy)(RgnNavigationEngineRequest*);
    uint64_t(RGN_NATIVE_CALL* engine_request_id)(const RgnNavigationEngineRequest*);
    RgnNavigationEngineRequestState(RGN_NATIVE_CALL* engine_request_state)(
        const RgnNavigationEngineRequest*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_request_cancel)(RgnNavigationEngineRequest*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_request_wait)(const RgnNavigationEngineRequest*,
                                                              uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_request_get_result)(
        const RgnNavigationEngineRequest*, RgnNavigationEngineStartInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_notify_changed)(RgnNavigationEngine*,
                                                                const RgnAabb*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_runtime_stats)(
        const RgnNavigationEngine*, RgnNavigationEngineRuntimeStats*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_observe_temporary_obstacle)(
        RgnNavigationEngine*,
        const RgnNavigationTemporaryObstacleObservation*,
        RgnNavigationTemporaryObstacleState*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_remove_temporary_obstacle)(RgnNavigationEngine*,
                                                                           uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_motion_plan)(const RgnNavigationEngine*,
                                                                 const RgnNavigationEngineHandle*,
                                                                 RgnMotionPlan**);
    void(RGN_NATIVE_CALL* motion_plan_destroy)(RgnMotionPlan*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_info)(const RgnMotionPlan*,
                                                               uint32_t*,
                                                               RgnNavigationTrajectoryInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_sample)(const RgnMotionPlan*,
                                                             float,
                                                             RgnNavigationTrajectorySample*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_path)(const RgnMotionPlan*,
                                                               RgnNavigationPath**);
    /** ABI 1.19 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_diagnostics)(const RgnMotionPlan*,
                                                                      RgnMotionPlanDiagnostics*);
    /** ABI 1.20 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_segment_count)(const RgnMotionPlan*,
                                                                        uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_segment)(const RgnMotionPlan*,
                                                                  uint64_t,
                                                                  RgnMotionPlanSegmentInfo*,
                                                                  RgnMotionPlan**);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_departure)(const RgnMotionPlan*,
                                                                    uint64_t,
                                                                    RgnMotionPlanActionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_plan_get_departure_guide_point)(
        const RgnMotionPlan*, uint64_t, uint64_t, RgnVec3*);
    /** ABI 1.21 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* path_get_corridor_count)(const RgnNavigationPath*,
                                                                  uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_capture_corridor)(const RgnNavigationPath*,
                                                                uint64_t,
                                                                RgnNavigationCorridor**);
    void(RGN_NATIVE_CALL* corridor_destroy)(RgnNavigationCorridor*);
    RgnNavigationStatus(RGN_NATIVE_CALL* corridor_get_info)(const RgnNavigationCorridor*,
                                                            RgnNavigationCorridorInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* corridor_copy_vertices)(const RgnNavigationCorridor*,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 RgnVec3*);
    RgnNavigationStatus(RGN_NATIVE_CALL* corridor_copy_triangles)(const RgnNavigationCorridor*,
                                                                  uint64_t,
                                                                  uint64_t,
                                                                  RgnNavigationCorridorTriangle*);
    RgnNavigationStatus(RGN_NATIVE_CALL* corridor_copy_cells)(const RgnNavigationCorridor*,
                                                              uint64_t,
                                                              uint64_t,
                                                              RgnNavigationCorridorCell*);
    /** ABI 1.23 tail: external action protocol. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_register_external_action)(
        RgnNavigationEngine*,
        RgnNavigationActionTarget,
        uint64_t,
        const RgnNavigationActionPolicy*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_unregister_external_action)(
        RgnNavigationEngine*, RgnNavigationActionTarget, uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_capture_pending_action)(
        const RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnNavigationAction**);
    void(RGN_NATIVE_CALL* action_destroy)(RgnNavigationAction*);
    RgnNavigationStatus(RGN_NATIVE_CALL* action_get_info)(const RgnNavigationAction*,
                                                          RgnNavigationActionInfo*,
                                                          RgnMotionPlanActionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* action_copy_guide_points)(const RgnNavigationAction*,
                                                                   uint64_t,
                                                                   uint64_t,
                                                                   RgnVec3*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_complete_action)(RgnNavigationEngine*,
                                                                 const RgnNavigationEngineHandle*,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 RgnNavigationActionOutcome);
    /** ABI 1.26 tail: background Ground stream diagnostics. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_ground_stream_state)(
        const RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnGroundStreamingState*);
    /** ABI 1.27 tail: synchronous host collision validation for authored guided rails. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_connect_guided_regions)(
        RgnNavigationEngine*,
        const RgnNavigationConnection*,
        const RgnTrajectoryConstraint*,
        float,
        uint64_t*);
    /** ABI 1.29 tail: atomic Ground LOD publication and per-level diagnostics. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_build_ground_lod)(
        RgnNavigationEngine*,
        const RgnTriangle*,
        uint64_t,
        const RgnAabb*,
        const RgnGroundLodLevelRequest* const*,
        uint64_t,
        RgnGroundLodResultInfo*);
    /** ABI 1.30 tail: configured standalone smoothing. */
    RgnNavigationStatus(RGN_NATIVE_CALL* trajectory_create_configured)(
        const RgnNavigationPath*,
        const RgnNavigationVolume*,
        const RgnNavigationTrajectorySettings*,
        const RgnSmoothingSettings*,
        RgnNavigationTrajectory**);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_set_trajectory_configured)(
        RgnMovementController*,
        const RgnNavigationPath*,
        const RgnNavigationVolume*,
        const RgnNavigationTrajectorySettings*,
        const RgnSmoothingSettings*);
    /** ABI 1.31 tail. Output is cleared on invalid input. No collision/physics claim. */
    RgnNavigationStatus(RGN_NATIVE_CALL* steering_evaluate)(const RgnSteeringObservation*,
                                                            const RgnSteeringIntent*,
                                                            RgnVec3*);
    RgnNavigationStatus(RGN_NATIVE_CALL* orca_create)(const RgnOrcaSettings* settings,
                                                      RgnAvoidanceSystem** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* context_steering_create)(
        const RgnContextSteeringSettings* settings, RgnAvoidanceSystem** output);
    void(RGN_NATIVE_CALL* avoidance_destroy)(RgnAvoidanceSystem* system);
    RgnNavigationStatus(RGN_NATIVE_CALL* orca_add_agent)(RgnAvoidanceSystem* system,
                                                         const RgnVec3* position,
                                                         const RgnOrcaAgentSettings* settings,
                                                         uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* context_steering_add_agent)(
        RgnAvoidanceSystem* system,
        const RgnVec3* position,
        const RgnContextAgentSettings* settings,
        uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* context_steering_add_obstacle)(
        RgnAvoidanceSystem* system,
        const RgnVec3* position,
        const RgnAvoidanceShape* shape,
        const RgnVec3* velocity,
        uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_remove_agent)(RgnAvoidanceSystem* system,
                                                                 uint64_t agent);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_get_agent_count)(RgnAvoidanceSystem* system,
                                                                    uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_set_position)(RgnAvoidanceSystem* system,
                                                                 uint64_t agent,
                                                                 const RgnVec3* position);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_set_preferred_velocity)(
        RgnAvoidanceSystem* system, uint64_t agent, const RgnVec3* velocity);
    RgnNavigationStatus(RGN_NATIVE_CALL* context_steering_set_velocity)(RgnAvoidanceSystem* system,
                                                                        uint64_t agent,
                                                                        const RgnVec3* velocity);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_set_shape)(RgnAvoidanceSystem* system,
                                                              uint64_t agent,
                                                              const RgnAvoidanceShape* shape);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_get_agent_state)(RgnAvoidanceSystem* system,
                                                                    uint64_t agent,
                                                                    RgnAvoidanceAgentState* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_step)(RgnAvoidanceSystem* system,
                                                         const RgnNavigationVolume* volume,
                                                         float boundary_padding);
    RgnNavigationStatus(RGN_NATIVE_CALL* context_steering_set_pair)(
        RgnAvoidanceSystem* system,
        uint64_t observer,
        uint64_t neighbour,
        const RgnContextPairParameters* parameters);
    RgnNavigationStatus(RGN_NATIVE_CALL* context_steering_clear_pair)(RgnAvoidanceSystem* system,
                                                                      uint64_t observer,
                                                                      uint64_t neighbour);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_set_intent)(RgnAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               const RgnSteeringIntent* intent,
                                                               const RgnVec3* forward);
    /** ABI 1.33 tail: shared inspection for all region domains. */
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_inspect)(const RgnNavigationVolume*,
                                                         const RgnInspectionSettings*,
                                                         RgnNavigationInspection**);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_inspect)(const RgnGroundNavigation*,
                                                         const RgnInspectionSettings*,
                                                         RgnNavigationInspection**);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_inspect)(const RgnNavigationEngine*,
                                                         const RgnNavigationEngineHandle*,
                                                         const RgnInspectionSettings*,
                                                         RgnNavigationInspection**);
    void(RGN_NATIVE_CALL* inspection_destroy)(RgnNavigationInspection*);
    RgnNavigationStatus(RGN_NATIVE_CALL* inspection_get_info)(const RgnNavigationInspection*,
                                                              RgnInspectionInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* inspection_get_primitive)(const RgnNavigationInspection*,
                                                                   uint64_t,
                                                                   RgnInspectionPrimitive*);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_capabilities)(uint64_t, RgnQueryCapabilities*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_query_capabilities)(
        const RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnQueryCapabilities*);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_policy_create)(const RgnQueryPolicySettings*,
                                                              RgnNavigationQueryPolicy**);
    void(RGN_NATIVE_CALL* query_policy_destroy)(RgnNavigationQueryPolicy*);
    /** ABI 1.38 tail: retained smoothing proposals. */
    RgnNavigationStatus(RGN_NATIVE_CALL* smoothing_strategy_create)(
        const RgnSmoothingStrategySettings*, RgnSmoothingStrategy**);
    void(RGN_NATIVE_CALL* smoothing_strategy_destroy)(RgnSmoothingStrategy*);
    RgnNavigationStatus(RGN_NATIVE_CALL* trajectory_create_custom)(
        const RgnNavigationPath*,
        const RgnNavigationVolume*,
        const RgnNavigationTrajectorySettings*,
        const RgnSmoothingSettings*,
        const RgnSmoothingStrategy*,
        RgnNavigationTrajectory**);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_set_trajectory_custom)(
        RgnMovementController*,
        const RgnNavigationPath*,
        const RgnNavigationVolume*,
        const RgnNavigationTrajectorySettings*,
        const RgnSmoothingSettings*,
        const RgnSmoothingStrategy*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_ground_vehicle)(
        const RgnGroundVehicleMotionSettings*, RgnMotionModel**);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_six_dof)(const RgnSixDofMotionSettings*,
                                                               RgnMotionModel**);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_custom)(const RgnMotionModelSettings*,
                                                              RgnMotionModel**);
    void(RGN_NATIVE_CALL* motion_model_destroy)(RgnMotionModel*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_step)(const RgnMotionModel*,
                                                            const RgnMotionState*,
                                                            const RgnMotionControl*,
                                                            const RgnMotionEnvironment*,
                                                            float,
                                                            RgnMotionStep*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_registry_create)(RgnMotionModelRegistry**);
    void(RGN_NATIVE_CALL* motion_model_registry_destroy)(RgnMotionModelRegistry*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_registry_register)(RgnMotionModelRegistry*,
                                                                         uint64_t,
                                                                         const RgnMotionModel*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_registry_unregister)(RgnMotionModelRegistry*,
                                                                           uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_registry_resolve)(
        const RgnMotionModelRegistry*, uint64_t, RgnMotionModel**);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_registry_copy_ids)(
        const RgnMotionModelRegistry*, uint64_t*, size_t, size_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_registry_clear)(RgnMotionModelRegistry*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_copy_name)(const RgnMotionModel*,
                                                                 char*,
                                                                 size_t,
                                                                 size_t*);
    /** ABI 1.40: retained host providers. */
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_create)(const RgnNavigationProviderSettings*,
                                                          RgnNavigationProvider**);
    void(RGN_NATIVE_CALL* provider_destroy)(RgnNavigationProvider*);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_find_path)(const RgnNavigationProvider*,
                                                             const RgnNavigationPathQuery*,
                                                             RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_add_provider)(RgnNavigationEngine*,
                                                              const RgnNavigationProvider*,
                                                              RgnNavigationEngineRegionInfo*);
    /** ABI 1.41 tail: retained planners and generational registries. */
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_builtin)(RgnNavigationSearchAlgorithm algorithm,
                                                          RgnNavigationPlanner** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_create)(
        const RgnNavigationPlannerSettings* settings, RgnNavigationPlanner** output);
    void(RGN_NATIVE_CALL* planner_destroy)(RgnNavigationPlanner* planner);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_find_path)(const RgnNavigationPlanner* planner,
                                                            const RgnNavigationVolume* volume,
                                                            const RgnNavigationPathQuery* query,
                                                            RgnNavigationPath** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_get_algorithm)(
        const RgnNavigationPlanner* planner, RgnNavigationSearchAlgorithm* algorithm);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_copy_name)(const RgnNavigationPlanner* planner,
                                                            char* output,
                                                            size_t capacity,
                                                            size_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_create)(
        RgnNavigationPlannerRegistry** output);
    void(RGN_NATIVE_CALL* planner_registry_destroy)(RgnNavigationPlannerRegistry* registry);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_register)(
        RgnNavigationPlannerRegistry* registry,
        const RgnNavigationPlanner* planner,
        uint64_t* handle);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_unregister)(
        RgnNavigationPlannerRegistry* registry, uint64_t handle);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_resolve)(
        const RgnNavigationPlannerRegistry* registry,
        uint64_t handle,
        RgnNavigationPlanner** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_contains)(
        const RgnNavigationPlannerRegistry* registry, uint64_t handle, uint32_t* found);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_get_count)(
        const RgnNavigationPlannerRegistry* registry, uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_clear)(
        RgnNavigationPlannerRegistry* registry);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_write_result)(const RgnNavigationPath*,
                                                            const struct RgnPluginPathRequest*);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_observer_create)(const RgnQueryObserverSettings*,
                                                                RgnNavigationQueryObserver**);
    void(RGN_NATIVE_CALL* query_observer_destroy)(RgnNavigationQueryObserver*);
    RgnNavigationStatus(RGN_NATIVE_CALL* pipeline_create)(const RgnNavigationPlanner*,
                                                          const RgnNavigationPathQuery*,
                                                          RgnNavigationQueryPipeline**);
    void(RGN_NATIVE_CALL* pipeline_destroy)(RgnNavigationQueryPipeline*);
    RgnNavigationStatus(RGN_NATIVE_CALL* pipeline_find_path)(const RgnNavigationQueryPipeline*,
                                                             const RgnNavigationVolume*,
                                                             const RgnVec3*,
                                                             const RgnVec3*,
                                                             RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* events_create)(uint64_t, RgnNavigationEventStream**);
    void(RGN_NATIVE_CALL* events_destroy)(RgnNavigationEventStream*);
    RgnNavigationStatus(RGN_NATIVE_CALL* events_drain)(RgnNavigationEventStream*,
                                                       RgnNavigationEvent*,
                                                       uint64_t,
                                                       uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* events_get_stats)(const RgnNavigationEventStream*,
                                                           RgnNavigationEventStats*);
    RgnNavigationStatus(RGN_NATIVE_CALL* planner_registry_create_with_events)(
        const RgnNavigationEventStream*, RgnNavigationPlannerRegistry**);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_create_data)(const RgnNavigationPathData*,
                                                           RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_capture_data)(const RgnNavigationPath*,
                                                            RgnNavigationPathData*,
                                                            RgnNavigationPathDataOwner**);
    void(RGN_NATIVE_CALL* path_data_destroy)(RgnNavigationPathDataOwner*);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_create)(const RgnNavigationVolume* const*,
                                                       uint64_t count,
                                                       RgnNavigationChunk**);
    void(RGN_NATIVE_CALL* chunk_destroy)(RgnNavigationChunk*);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_load_complete)(RgnNavigationChunkLoadRequest*,
                                                              const RgnNavigationChunk*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_create)(const RgnNavigationStreamingSettings*,
                                                           RgnNavigationStreaming**);
    void(RGN_NATIVE_CALL* streaming_destroy)(RgnNavigationStreaming*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_register_chunk)(
        RgnNavigationStreaming*, const RgnNavigationChunkLoaderSettings*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_unregister_chunk)(RgnNavigationStreaming*,
                                                                     uint64_t id);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_add_invoker)(
        RgnNavigationStreaming*, const RgnNavigationStreamingInvoker*, uint64_t* output_id);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_update_invoker)(
        RgnNavigationStreaming*, const RgnNavigationStreamingInvoker*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_remove_invoker)(RgnNavigationStreaming*,
                                                                   uint64_t id);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_update)(RgnNavigationStreaming*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_clear)(RgnNavigationStreaming*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_get_stats)(const RgnNavigationStreaming*,
                                                              RgnNavigationStreamingStats*);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_loaded_chunks)(const RgnNavigationStreaming*,
                                                                  uint64_t* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_capture_snapshot)(const RgnNavigationStreaming*,
                                                                     RgnNavigationSnapshot**);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_read)(const RgnNavigationReadStream*,
                                                     const RgnNavigationChunkLimits*,
                                                     RgnNavigationChunk**);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_write)(const RgnNavigationChunk*,
                                                      const RgnNavigationWriteStream*);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_get_info)(const RgnNavigationChunk*,
                                                         RgnNavigationChunkInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_get_volume)(const RgnNavigationChunk*,
                                                           uint64_t index,
                                                           RgnNavigationVolume**);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_add_volume)(RgnNavigationChunk*,
                                                           const RgnNavigationVolume*);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_clear_volumes)(RgnNavigationChunk*);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_set_boundaries)(
        RgnNavigationChunk*, const RgnNavigationChunkBoundaryVoxel*, uint64_t count);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_get_boundary)(
        const RgnNavigationChunk*,
        uint64_t index,
        RgnNavigationChunkBoundaryVoxel*,
        RgnNavigationChunkAdjacentVoxel* adjacency,
        uint64_t capacity);
    RgnNavigationStatus(RGN_NATIVE_CALL* chunk_replace_occupied)(RgnNavigationChunk*,
                                                                 const RgnAabb*,
                                                                 const RgnInt3*,
                                                                 uint64_t count,
                                                                 RgnNavigationChunkUpdateStats*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_create)(RgnNavigationWorldArchive**);
    void(RGN_NATIVE_CALL* world_archive_destroy)(RgnNavigationWorldArchive*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_read)(const RgnNavigationReadStream*,
                                                             const RgnNavigationWorldArchiveLimits*,
                                                             RgnNavigationWorldArchive**);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_write)(const RgnNavigationWorldArchive*,
                                                              const RgnNavigationWriteStream*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_add_chunk)(
        RgnNavigationWorldArchive*, const RgnNavigationWorldChunkRecord*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_prepare)(
        RgnNavigationWorldArchive*,
        const RgnNavigationWorldChunkRecord*,
        uint64_t count,
        const RgnNavigationChunkBuildSettings*,
        uint32_t rebuild,
        RgnNavigationChunkBuildStats*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_add_delta)(RgnNavigationWorldArchive*,
                                                                  const RgnNavigationWorldDelta*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_apply_deltas)(RgnNavigationWorldArchive*,
                                                                     RgnNavigationWorldDeltaStats*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_install)(const RgnNavigationWorldArchive*,
                                                                RgnNavigationStreaming*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_clear)(RgnNavigationWorldArchive*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_get_info)(const RgnNavigationWorldArchive*,
                                                                 RgnNavigationWorldArchiveInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_get_chunk)(const RgnNavigationWorldArchive*,
                                                                  uint64_t index,
                                                                  RgnNavigationWorldChunkRecord*);
    RgnNavigationStatus(RGN_NATIVE_CALL* world_archive_get_delta)(const RgnNavigationWorldArchive*,
                                                                  uint64_t index,
                                                                  RgnNavigationWorldDelta*,
                                                                  RgnInt3* coordinates,
                                                                  uint64_t capacity);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_route)(const RgnNavigationStreaming*,
                                                          const RgnVec3*,
                                                          const RgnVec3*,
                                                          RgnNavigationCoarseRoute**);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_create)(RgnNavigationConnectivityGraph**);
    void(RGN_NATIVE_CALL* connectivity_destroy)(RgnNavigationConnectivityGraph*);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_rebuild)(
        RgnNavigationConnectivityGraph*, const RgnNavigationConnectivityInput*);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_clear)(RgnNavigationConnectivityGraph*);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_get_info)(
        const RgnNavigationConnectivityGraph*, RgnNavigationTopologyInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_copy_nodes)(
        const RgnNavigationConnectivityGraph*,
        uint64_t first,
        uint64_t count,
        RgnNavigationTopologyNode*);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_copy_portals)(
        const RgnNavigationConnectivityGraph*,
        uint64_t first,
        uint64_t count,
        RgnNavigationTopologyPortal*);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_route_nodes)(
        const RgnNavigationConnectivityGraph*,
        uint64_t start,
        uint64_t goal,
        RgnNavigationCoarseRoute**);
    RgnNavigationStatus(RGN_NATIVE_CALL* connectivity_route_points)(
        const RgnNavigationConnectivityGraph*,
        const RgnVec3*,
        const RgnVec3*,
        RgnNavigationCoarseRoute**);
    void(RGN_NATIVE_CALL* coarse_route_destroy)(RgnNavigationCoarseRoute*);
    RgnNavigationStatus(RGN_NATIVE_CALL* coarse_route_get_info)(const RgnNavigationCoarseRoute*,
                                                                RgnNavigationCoarseRouteInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* coarse_route_copy_nodes)(const RgnNavigationCoarseRoute*,
                                                                  uint64_t first,
                                                                  uint64_t count,
                                                                  uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* coarse_route_copy_portals)(const RgnNavigationCoarseRoute*,
                                                                    uint64_t first,
                                                                    uint64_t count,
                                                                    RgnNavigationTopologyPortal*);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_create)(
        const RgnSurfaceStreamingSettings* settings, RgnSurfaceStreaming** output);
    void(RGN_NATIVE_CALL* surface_streaming_destroy)(RgnSurfaceStreaming* stream);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_register)(
        RgnSurfaceStreaming* stream, const RgnSurfaceTileSettings* settings);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_unregister)(RgnSurfaceStreaming* stream,
                                                                       uint64_t id);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_add_invoker)(
        RgnSurfaceStreaming* stream,
        const RgnNavigationStreamingInvoker* invoker,
        uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_update_invoker)(
        RgnSurfaceStreaming* stream, const RgnNavigationStreamingInvoker* invoker);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_remove_invoker)(
        RgnSurfaceStreaming* stream, uint64_t id);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_update)(RgnSurfaceStreaming* stream);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_clear)(RgnSurfaceStreaming* stream);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_rebuild)(RgnSurfaceStreaming* stream,
                                                                    uint64_t id,
                                                                    const RgnTriangle* triangles,
                                                                    uint64_t count);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_find_path)(
        const RgnSurfaceStreaming* stream,
        const RgnNavigationPathQuery* query,
        RgnNavigationPath** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_project)(
        const RgnSurfaceStreaming* stream, const RgnVec3* point, RgnSurfaceProjection* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_tile)(const RgnSurfaceStreaming* stream,
                                                                 uint64_t id,
                                                                 RgnNavigationProvider** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_stats)(const RgnSurfaceStreaming* stream,
                                                                  RgnSurfaceStreamingStats* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_load_complete)(RgnSurfaceLoadRequest* request,
                                                                const RgnTriangle* triangles,
                                                                uint64_t count);
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_capture_provider)(const RgnNavigationVolume* volume,
                                                                  RgnNavigationProvider** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_volume_view)(
        const RgnNavigationProvider* provider, RgnPluginVolumeView* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_create)(RgnNavigationResolution** output);
    void(RGN_NATIVE_CALL* resolution_destroy)(RgnNavigationResolution* resolution);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_build)(RgnNavigationResolution* resolution,
                                                           const RgnTriangle* triangles,
                                                           uint64_t triangle_count,
                                                           const RgnResolutionRegion* regions,
                                                           uint64_t region_count,
                                                           const RgnResolutionSettings* settings,
                                                           RgnResolutionBuildResult* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_find_path)(
        const RgnNavigationResolution* resolution,
        const RgnNavigationPathQuery* query,
        RgnNavigationPath** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_clear)(RgnNavigationResolution* resolution);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_info)(const RgnNavigationResolution* resolution,
                                                          RgnResolutionInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_region)(
        const RgnNavigationResolution* resolution,
        uint64_t index,
        RgnResolutionRegion* output,
        char* name,
        uint64_t capacity);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_provider)(
        const RgnNavigationResolution* resolution, uint64_t index, RgnNavigationProvider** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* resolution_provider_at)(
        const RgnNavigationResolution* resolution,
        const RgnVec3* point,
        RgnNavigationProvider** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_create)(uint64_t maximum_history,
                                                           RgnNavigationModifiers** output);
    void(RGN_NATIVE_CALL* modifiers_destroy)(RgnNavigationModifiers* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_add)(RgnNavigationModifiers* value,
                                                        const RgnModifierVolume* modifier,
                                                        uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_update)(RgnNavigationModifiers* value,
                                                           const RgnModifierVolume* modifier);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_remove)(RgnNavigationModifiers* value,
                                                           uint64_t id);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_clear)(RgnNavigationModifiers* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_revision)(const RgnNavigationModifiers* value,
                                                             uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_path_affected)(
        const RgnNavigationModifiers* value,
        const RgnNavigationPath* path,
        uint64_t since_revision,
        uint32_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifiers_snapshot)(const RgnNavigationModifiers* value,
                                                             RgnModifierSnapshot** output);
    void(RGN_NATIVE_CALL* modifier_snapshot_destroy)(RgnModifierSnapshot* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifier_snapshot_info)(const RgnModifierSnapshot* value,
                                                                 RgnModifierSnapshotInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifier_snapshot_volume)(const RgnModifierSnapshot* value,
                                                                   uint64_t index,
                                                                   RgnModifierVolume* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifier_snapshot_sample)(const RgnModifierSnapshot* value,
                                                                   const RgnVec3* point,
                                                                   uint32_t* usage,
                                                                   float* cost);
    RgnNavigationStatus(RGN_NATIVE_CALL* modifier_snapshot_policy)(
        const RgnModifierSnapshot* value,
        const RgnUsagePolicy* policy,
        RgnNavigationQueryPolicy** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_policy_retain)(const RgnNavigationQueryPolicy* value,
                                                              RgnNavigationQueryPolicy** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* query_policy_evaluate)(
        const RgnNavigationQueryPolicy* value, const RgnQueryPolicyContext* context, float* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* retained_budget_create)(uint64_t maximum_bytes,
                                                                 RgnRetainedBudget** output);
    void(RGN_NATIVE_CALL* retained_budget_destroy)(RgnRetainedBudget* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* retained_budget_info)(const RgnRetainedBudget* value,
                                                               RgnRetainedBudgetInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* occlusion_create)(const RgnNavigationVolume* volume,
                                                           const RgnRetainedBudget* budget,
                                                           RgnNavigationOcclusion** output);
    void(RGN_NATIVE_CALL* occlusion_destroy)(RgnNavigationOcclusion* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* occlusion_update)(RgnNavigationOcclusion* value,
                                                           const RgnInt3* voxels,
                                                           uint64_t count);
    RgnNavigationStatus(RGN_NATIVE_CALL* occlusion_update_shape)(
        RgnNavigationOcclusion* value,
        const RgnNavigationShape* shape,
        const RgnMotionTransform* transform,
        uint64_t maximum_voxel_tests);
    RgnNavigationStatus(RGN_NATIVE_CALL* occlusion_clear)(RgnNavigationOcclusion* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* occlusion_info)(const RgnNavigationOcclusion* value,
                                                         RgnOcclusionInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* occlusion_copy_voxels)(const RgnNavigationOcclusion* value,
                                                                RgnInt3* output,
                                                                uint64_t capacity,
                                                                uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_info)(const RgnNavigationProvider* value,
                                                        RgnProviderInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_query_capabilities)(
        const RgnNavigationProvider* value, RgnQueryCapabilities* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_inspect)(const RgnNavigationProvider* value,
                                                           const RgnInspectionSettings* settings,
                                                           RgnNavigationInspection** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_capture_constraint)(
        const RgnNavigationProvider* value,
        const RgnNavigationPath* path,
        RgnRetainedConstraint** output);
    void(RGN_NATIVE_CALL* constraint_destroy)(RgnRetainedConstraint* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_stamp)(const RgnRetainedConstraint* value,
                                                           RgnTrajectoryConstraintStamp* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_contains)(const RgnRetainedConstraint* value,
                                                              const RgnVec3* point,
                                                              uint32_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_permits_segment)(
        const RgnRetainedConstraint* value,
        const RgnVec3* start,
        const RgnVec3* end,
        float radius,
        uint32_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_preferred_room)(
        const RgnRetainedConstraint* value,
        const RgnVec3* point,
        float radius,
        float horizon,
        float* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_estimate)(const RgnNavigationProvider* value,
                                                            const RgnNavigationPathQuery* query,
                                                            RgnNavigationEstimate** output);
    void(RGN_NATIVE_CALL* estimate_destroy)(RgnNavigationEstimate* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* estimate_info)(const RgnNavigationEstimate* value,
                                                        RgnEstimateInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* estimate_path)(const RgnNavigationEstimate* value,
                                                        RgnNavigationPath** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* estimate_message)(const RgnNavigationEstimate* value,
                                                           char* output,
                                                           uint64_t capacity,
                                                           uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_callbacks)(const RgnRetainedConstraint*,
                                                               RgnTrajectoryConstraint*);
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_repair)(const RgnNavigationVolume* volume,
                                                        const RgnNavigationPath* path,
                                                        const RgnNavigationPathQuery* query,
                                                        const RgnReplanSettings* settings,
                                                        RgnNavigationReplan** output);
    void(RGN_NATIVE_CALL* replan_destroy)(RgnNavigationReplan* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* replan_info)(const RgnNavigationReplan* value,
                                                      RgnReplanInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* replan_path)(const RgnNavigationReplan* value,
                                                      RgnNavigationPath** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* replan_message)(const RgnNavigationReplan* value,
                                                         char* output,
                                                         uint64_t capacity,
                                                         uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_create)(RgnSemanticLayer** output);
    void(RGN_NATIVE_CALL* semantic_destroy)(RgnSemanticLayer* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_put)(RgnSemanticLayer* value,
                                                       const RgnSemanticArea* area,
                                                       uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_remove)(RgnSemanticLayer* value, uint64_t id);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_clear)(RgnSemanticLayer* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_revision)(const RgnSemanticLayer* value,
                                                            uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot)(const RgnSemanticLayer* value,
                                                            RgnSemanticSnapshot** output);
    void(RGN_NATIVE_CALL* semantic_snapshot_destroy)(RgnSemanticSnapshot* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot_info)(const RgnSemanticSnapshot* value,
                                                                 uint64_t* revision,
                                                                 uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot_area)(const RgnSemanticSnapshot* value,
                                                                 uint64_t index,
                                                                 RgnSemanticArea* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot_find)(const RgnSemanticSnapshot* value,
                                                                 uint64_t id,
                                                                 RgnSemanticArea* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot_resolve)(
        const RgnSemanticSnapshot* value, const RgnVec3* point, RgnSemanticArea* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot_annotate)(
        const RgnSemanticSnapshot* value,
        const RgnNavigationPath* path,
        RgnSemanticAnnotation* output,
        uint64_t capacity,
        uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* semantic_snapshot_policy)(
        const RgnSemanticSnapshot* value,
        const RgnSemanticPolicySettings* settings,
        RgnNavigationQueryPolicy** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* volume_spatial_queries)(const RgnNavigationVolume* volume,
                                                                 RgnSpatialQueries** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_spatial_queries)(
        const RgnNavigationProvider* provider, RgnSpatialQueries** output);
    void(RGN_NATIVE_CALL* spatial_destroy)(RgnSpatialQueries* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_navigable)(const RgnSpatialQueries* value,
                                                            const RgnVec3* point,
                                                            float radius,
                                                            uint32_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_navigable_batch)(const RgnSpatialQueries* value,
                                                                  const RgnVec3* points,
                                                                  uint64_t count,
                                                                  float radius,
                                                                  uint32_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_project)(const RgnSpatialQueries* value,
                                                          const RgnVec3* point,
                                                          const RgnSpatialQuerySettings* settings,
                                                          RgnSpatialProjection* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_project_batch)(
        const RgnSpatialQueries* value,
        const RgnVec3* points,
        uint64_t count,
        const RgnSpatialQuerySettings* settings,
        RgnSpatialProjection* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_random)(const RgnSpatialQueries* value,
                                                         const RgnAabb* region,
                                                         uint64_t requested_count,
                                                         const RgnSpatialQuerySettings* settings,
                                                         RgnVec3* output,
                                                         uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_trace)(const RgnSpatialQueries* source,
                                                        const RgnRaycastQuery* query,
                                                        RgnRaycastResult** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_trace_many)(
        const RgnSpatialQueries* const* sources,
        uint64_t count,
        const RgnRaycastQuery* query,
        RgnRaycastResult** output);
    void(RGN_NATIVE_CALL* raycast_destroy)(RgnRaycastResult* result);
    RgnNavigationStatus(RGN_NATIVE_CALL* raycast_info)(const RgnRaycastResult* result,
                                                       RgnRaycastInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* raycast_traversal)(const RgnRaycastResult* result,
                                                            uint32_t hit_only,
                                                            uint64_t first,
                                                            uint64_t count,
                                                            RgnVolumeVoxel* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_cone)(const RgnSpatialQueries* source,
                                                       const RgnConeCastQuery* query,
                                                       RgnConeCastResult** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_cone_many)(const RgnSpatialQueries* const* sources,
                                                            uint64_t count,
                                                            const RgnConeCastQuery* query,
                                                            RgnConeCastResult** output);
    void(RGN_NATIVE_CALL* cone_destroy)(RgnConeCastResult* result);
    RgnNavigationStatus(RGN_NATIVE_CALL* cone_info)(const RgnConeCastResult* result,
                                                    RgnConeCastInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* cone_voxels)(const RgnConeCastResult* result,
                                                      uint64_t first,
                                                      uint64_t count,
                                                      RgnVolumeVoxel* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_path_length)(const RgnSpatialQueries* source,
                                                              const RgnNavigationPathQuery* query,
                                                              RgnReachabilityDistance* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_path_lengths)(const RgnSpatialQueries* source,
                                                               const RgnNavigationPathQuery* query,
                                                               const RgnVec3* goals,
                                                               uint64_t count,
                                                               RgnReachabilityDistance* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_random_reachable)(
        const RgnSpatialQueries* source,
        const RgnNavigationPathQuery* query,
        const RgnAabb* region,
        uint64_t requested_count,
        const RgnSpatialQuerySettings* settings,
        RgnReachablePoint* output,
        uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_sample)(const RgnNavigationPath* path,
                                                      float spacing,
                                                      uint64_t maximum_samples,
                                                      RgnPathSamples** output);
    void(RGN_NATIVE_CALL* path_samples_destroy)(RgnPathSamples* samples);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_samples_count)(const RgnPathSamples* samples,
                                                             uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* path_samples_copy)(const RgnPathSamples* samples,
                                                            uint64_t first,
                                                            uint64_t count,
                                                            RgnVec3* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* tactical_create)(const RgnSpatialQueries* source,
                                                          const RgnTacticalSettings* settings,
                                                          RgnTacticalResult** output);
    void(RGN_NATIVE_CALL* tactical_destroy)(RgnTacticalResult* result);
    RgnNavigationStatus(RGN_NATIVE_CALL* tactical_info)(const RgnTacticalResult* result,
                                                        RgnTacticalInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* tactical_message)(const RgnTacticalResult* result,
                                                           char* output,
                                                           uint64_t capacity,
                                                           uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* tactical_region)(const RgnTacticalResult* result,
                                                          uint64_t index,
                                                          RgnTacticalRegion* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* tactical_region_indices)(const RgnTacticalResult* result,
                                                                  uint64_t index,
                                                                  uint32_t visible,
                                                                  uint64_t first,
                                                                  uint64_t count,
                                                                  uint32_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* tactical_find_best)(const RgnTacticalResult* result,
                                                             const RgnTacticalQuery* query,
                                                             RgnTacticalCandidate* output,
                                                             uint64_t capacity,
                                                             uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* tracker_create)(
        const RgnSpatialQueries* source,
        const RgnTrajectoryTrackingSettings* settings,
        RgnTrajectoryTracker** output);
    void(RGN_NATIVE_CALL* tracker_destroy)(RgnTrajectoryTracker* tracker);
    RgnNavigationStatus(RGN_NATIVE_CALL* tracker_update)(RgnTrajectoryTracker* tracker,
                                                         RgnNavigationTrajectory* trajectory,
                                                         const RgnVec3* agent,
                                                         const RgnVec3* target,
                                                         RgnTrajectoryTrackingInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* tracker_info)(const RgnTrajectoryTracker* tracker,
                                                       RgnTrajectoryTrackingInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* tracker_reset)(RgnTrajectoryTracker* tracker);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_create)(
        const RgnNavigationWorld* world,
        const RgnNavigationScheduler* scheduler,
        const RgnNavigationModifiers* modifiers,
        const RgnNavigationAgentProfile* agent,
        const RgnMovementControllerSettings* controller,
        RgnNavigator** output);
    void(RGN_NATIVE_CALL* navigator_destroy)(RgnNavigator* navigator);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_request)(
        RgnNavigator* navigator,
        uint32_t kind,
        const RgnVec3* position,
        const RgnVec3* destinations,
        uint64_t count,
        const RgnNavigationMoveSettings* settings,
        uint64_t* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_update_target)(RgnNavigator* navigator,
                                                                  const RgnVec3* target,
                                                                  uint32_t* accepted);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_append_destination)(RgnNavigator* navigator,
                                                                       const RgnVec3* destination,
                                                                       uint32_t* accepted);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_look_target)(RgnNavigator* navigator,
                                                                const RgnVec3* target,
                                                                uint32_t* accepted);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_stop)(RgnNavigator* navigator,
                                                         uint32_t* accepted);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_cancel)(RgnNavigator* navigator,
                                                           uint32_t* accepted);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_reset)(RgnNavigator* navigator);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_update)(RgnNavigator* navigator,
                                                           const RgnMovementState* state,
                                                           float delta_time,
                                                           RgnNavigatorOutput* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_info)(const RgnNavigator* navigator,
                                                         RgnNavigatorInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_drain_events)(RgnNavigator* navigator,
                                                                 RgnNavigatorEvents** output);
    void(RGN_NATIVE_CALL* navigator_events_destroy)(RgnNavigatorEvents* events);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_events_count)(const RgnNavigatorEvents* events,
                                                                 uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_event)(const RgnNavigatorEvents* events,
                                                          uint64_t index,
                                                          RgnNavigationMoveEvent* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* navigator_event_message)(const RgnNavigatorEvents* events,
                                                                  uint64_t index,
                                                                  char* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* inspection_create)(
        const RgnInspectionInfo* info,
        const RgnInspectionPrimitive* primitives,
        uint64_t count,
        RgnNavigationInspection** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_create)(
        const RgnRetainedConstraintSettings* settings, RgnRetainedConstraint** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_retain)(const RgnRetainedConstraint* source,
                                                            RgnRetainedConstraint** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_evaluate_segment)(
        const RgnSpatialQueries* source,
        const RgnNavigationPathQuery* query,
        RgnSegmentEvaluation* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_validate_path)(const RgnSpatialQueries* source,
                                                                const RgnNavigationPath* path,
                                                                const RgnNavigationPathQuery* query,
                                                                RgnPathValidation* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* spatial_process_path)(const RgnSpatialQueries* source,
                                                               const RgnNavigationPath* path,
                                                               const RgnNavigationPathQuery* query,
                                                               RgnNavigationPath** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* batch_create)(const RgnNavigationProvider*,
                                                       const RgnPathBatchSettings*,
                                                       RgnPathBatch**);
    RgnNavigationStatus(RGN_NATIVE_CALL* batch_add)(RgnPathBatch*, const RgnNavigationPathQuery*);
    RgnNavigationStatus(RGN_NATIVE_CALL* batch_execute)(RgnPathBatch*);
    void(RGN_NATIVE_CALL* batch_cancel)(RgnPathBatch*);
    RgnNavigationStatus(RGN_NATIVE_CALL* batch_count)(const RgnPathBatch*, uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* batch_result)(const RgnPathBatch*,
                                                       uint64_t,
                                                       uint32_t*,
                                                       RgnNavigationPath**);
    void(RGN_NATIVE_CALL* batch_destroy)(RgnPathBatch*);
    RgnNavigationStatus(RGN_NATIVE_CALL* ground_capture_provider)(const RgnGroundNavigation*,
                                                                  RgnNavigationProvider**);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_residency)(
        RgnNavigationStreaming* stream, const RgnNavigationResidencySettings* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_residency_hint)(
        RgnNavigationStreaming* stream, uint64_t id, const RgnNavigationResidencyHint* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* streaming_invoker_velocity)(RgnNavigationStreaming* stream,
                                                                     uint64_t id,
                                                                     const RgnVec3* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_residency)(
        RgnSurfaceStreaming* stream, const RgnNavigationResidencySettings* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_residency_hint)(
        RgnSurfaceStreaming* stream, uint64_t id, const RgnNavigationResidencyHint* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* surface_streaming_invoker_velocity)(
        RgnSurfaceStreaming* stream, uint64_t id, const RgnVec3* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* congestion_create)(const RgnCongestionSettings* settings,
                                                            RgnCongestion** output);
    void(RGN_NATIVE_CALL* congestion_destroy)(RgnCongestion* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* congestion_advance)(
        RgnCongestion* value, uint64_t domain, uint64_t source, uint64_t revision, double seconds);
    RgnNavigationStatus(RGN_NATIVE_CALL* congestion_observe)(RgnCongestion* value,
                                                             uint64_t id,
                                                             const RgnAabb* bounds,
                                                             float pressure);
    RgnNavigationStatus(RGN_NATIVE_CALL* congestion_capture)(const RgnCongestion* value,
                                                             const RgnNavigationQueryPolicy* base,
                                                             RgnNavigationQueryPolicy** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* congestion_observations)(const RgnCongestion* value,
                                                                  RgnCongestionObservation* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_create)(
        const RgnReservationSettings* settings, RgnReservations** output);
    void(RGN_NATIVE_CALL* reservations_destroy)(RgnReservations* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_advance)(RgnReservations* value,
                                                               uint64_t revision,
                                                               double seconds,
                                                               uint32_t* status);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_release)(RgnReservations* value,
                                                               uint64_t revision,
                                                               uint64_t agent,
                                                               uint32_t* status);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_check)(RgnReservations* value,
                                                             uint64_t revision,
                                                             uint64_t agent,
                                                             float radius,
                                                             const RgnTimedPoint* points,
                                                             uint64_t count,
                                                             RgnReservationConflict* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_reserve)(RgnReservations* value,
                                                               uint64_t revision,
                                                               uint64_t agent,
                                                               float radius,
                                                               const RgnTimedPoint* points,
                                                               uint64_t count,
                                                               RgnReservationConflict* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_info)(const RgnReservations* value,
                                                            RgnReservationInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_schedule)(RgnReservations* value,
                                                                uint64_t revision,
                                                                uint64_t agent,
                                                                float radius,
                                                                const RgnTimedPoint* points,
                                                                uint64_t count,
                                                                RgnTimedPoint* scheduled,
                                                                uint64_t capacity,
                                                                uint64_t* scheduled_count,
                                                                double* delay_seconds,
                                                                uint64_t* attempts,
                                                                RgnReservationConflict* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* incremental_create)(
        const RgnNavigationConnectivityGraph* graph,
        const RgnIncrementalSettings* settings,
        RgnNavigationIncremental** output);
    void(RGN_NATIVE_CALL* incremental_destroy)(RgnNavigationIncremental* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* incremental_refresh)(RgnNavigationIncremental* value,
                                                              uint64_t goal,
                                                              RgnIncrementalInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* incremental_find)(RgnNavigationIncremental* value,
                                                           uint64_t start,
                                                           RgnNavigationCoarseRoute** route,
                                                           RgnIncrementalInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* incremental_flow)(RgnNavigationIncremental* value,
                                                           RgnNavigationFlowField** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* incremental_info)(const RgnNavigationIncremental* value,
                                                           RgnIncrementalInfo* info);
    void(RGN_NATIVE_CALL* flow_destroy)(RgnNavigationFlowField* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* flow_info)(const RgnNavigationFlowField* value,
                                                    RgnIncrementalInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* flow_copy_entries)(const RgnNavigationFlowField* value,
                                                            uint64_t first,
                                                            uint64_t count,
                                                            RgnFlowEntry* output);

    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_create)(const RgnNavigationConnectivityGraph* graph,
                                                      const RgnMapfSettings* settings,
                                                      RgnNavigationMapf** output);
    void(RGN_NATIVE_CALL* mapf_destroy)(RgnNavigationMapf* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_add)(RgnNavigationMapf* value,
                                                   const RgnMapfAgent* agent);
    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_execute)(RgnNavigationMapf* value,
                                                       double timeout_seconds);
    void(RGN_NATIVE_CALL* mapf_cancel)(RgnNavigationMapf* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_info)(const RgnNavigationMapf* value,
                                                    RgnMapfInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_route_info)(const RgnNavigationMapf* value,
                                                          uint64_t route,
                                                          RgnMapfRouteInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_copy_points)(const RgnNavigationMapf* value,
                                                           uint64_t route,
                                                           uint64_t first,
                                                           uint64_t count,
                                                           RgnTimedPoint* output);

    RgnNavigationStatus(RGN_NATIVE_CALL* mapf_copy_steps)(const RgnNavigationMapf* value,
                                                          uint64_t route,
                                                          uint64_t first,
                                                          uint64_t count,
                                                          RgnMapfStep* output);

    RgnNavigationStatus(RGN_NATIVE_CALL* formation_create)(const RgnFormationSettings* settings,
                                                           RgnNavigationFormation** output);
    void(RGN_NATIVE_CALL* formation_destroy)(RgnNavigationFormation* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_frame)(RgnNavigationFormation* value,
                                                          const RgnPluginTransform* frame);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_add)(RgnNavigationFormation* value,
                                                        const RgnFormationAgent* agent);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_slots)(RgnNavigationFormation* value,
                                                          const RgnFormationSlot* slots,
                                                          uint64_t count);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_costs)(RgnNavigationFormation* value,
                                                          const double* costs,
                                                          uint64_t count);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_execute)(RgnNavigationFormation* value,
                                                            double timeout_seconds);
    void(RGN_NATIVE_CALL* formation_cancel)(RgnNavigationFormation* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_info)(const RgnNavigationFormation* value,
                                                         RgnFormationInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_copy_assignments)(
        const RgnNavigationFormation* value,
        uint64_t first,
        uint64_t count,
        RgnFormationAssignment* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_set_congestion)(RgnNavigationEngine* engine,
                                                                const RgnCongestion* congestion);
    /** ABI 1.76: configured observation agents. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_agent_create_configured)(
        RgnNavigationEngine*,
        const RgnNavigationAgentProfile*,
        const RgnMovementControllerSettings*,
        const RgnNavigationObservationSettings*,
        RgnNavigationEngineHandle*);
    RgnNavigationStatus(RGN_NATIVE_CALL* congestion_collect)(RgnCongestion*,
                                                             uint64_t,
                                                             uint64_t,
                                                             uint64_t,
                                                             double,
                                                             const RgnCongestionObservation*,
                                                             uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_collect_congestion)(
        RgnNavigationEngine*, RgnCongestion*, uint64_t, uint64_t, uint64_t, double, float, float);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_reserve_all)(RgnReservations*,
                                                                   uint64_t,
                                                                   const RgnReservationRequest*,
                                                                   uint64_t,
                                                                   RgnReservationConflict*);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_sample)(
        const RgnReservations*, uint64_t, uint64_t, double, RgnReservationSample*);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_check_step)(const RgnReservations*,
                                                                  uint64_t,
                                                                  uint64_t,
                                                                  float,
                                                                  const RgnTimedPoint*,
                                                                  const RgnTimedPoint*,
                                                                  RgnReservationConflict*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_set_reservation_execution)(
        RgnNavigationEngine*,
        const RgnNavigationEngineHandle*,
        const RgnReservations*,
        uint64_t,
        uint64_t,
        float,
        const RgnVec3*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_reservation_execution_status)(
        const RgnNavigationEngine*, const RgnNavigationEngineHandle*, RgnReservationConflict*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_reservation_trajectory)(
        const RgnNavigationEngine*,
        const RgnNavigationEngineHandle*,
        const RgnMovementState*,
        const RgnMotionScheduleSettings*,
        RgnTimedPoint*,
        uint64_t,
        uint64_t*,
        RgnMovementState*,
        uint64_t*,
        uint32_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_recover_reservations)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationRecoveryObservation*,
        uint64_t,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoverySchedule*,
        uint64_t,
        RgnTimedPoint*,
        uint64_t,
        RgnReservationRecoveryInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_set_braking)(RgnMovementController*, uint32_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_get_braking)(const RgnMovementController*,
                                                               uint32_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_replan_reservations)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationRecoveryObservation*,
        uint64_t,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoverySchedule*,
        uint64_t,
        RgnTimedPoint*,
        uint64_t,
        RgnReservationRecoveryInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate_reservations)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationRecoveryObservation*,
        uint64_t,
        const RgnVec3*,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoverySchedule*,
        uint64_t,
        RgnTimedPoint*,
        uint64_t,
        RgnReservationRecoveryInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate_formation)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationRecoveryObservation*,
        uint64_t agent_count,
        const RgnPluginTransform*,
        const RgnFormationSettings*,
        const RgnFormationSlot*,
        uint64_t slot_count,
        const RgnReservationRecoverySettings*,
        RgnFormationInfo*,
        RgnFormationAssignment*,
        uint64_t assignment_capacity,
        RgnReservationRecoverySchedule*,
        uint64_t schedule_capacity,
        RgnTimedPoint*,
        uint64_t point_capacity,
        RgnReservationRecoveryInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_set_traffic)(RgnNavigationEngine*,
                                                             const RgnNavigationEngineHandle*,
                                                             const RgnTrafficSettings*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_get_traffic)(const RgnNavigationEngine*,
                                                             const RgnNavigationEngineHandle*,
                                                             RgnTrafficInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_layout)(const RgnFormationSettings*,
                                                           const RgnPluginTransform*,
                                                           uint64_t,
                                                           float,
                                                           RgnFormationLayoutInfo*,
                                                           RgnFormationSlot*,
                                                           uint64_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_reconsider_reservations)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationRecoveryObservation*,
        uint64_t,
        const RgnTrafficSettings*,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoveryBuffer*,
        RgnReservationRecoveryBuffer*,
        RgnTrafficInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_snapshot)(const RgnMovementController*,
                                                            RgnMovementController**);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_set_motion_plan)(RgnMovementController*,
                                                                   const RgnMotionPlan*);
    RgnNavigationStatus(RGN_NATIVE_CALL* motion_model_drive)(const RgnMotionModel*,
                                                             const RgnMotionDriverSettings*,
                                                             const RgnMotionEnvironment*,
                                                             const RgnMotionState*,
                                                             const RgnMotionControl*,
                                                             const RgnVec3*,
                                                             float,
                                                             RgnMotionDriverResult*);
    RgnNavigationStatus(RGN_NATIVE_CALL* driven_step)(const RgnDrivenInput*,
                                                      float,
                                                      RgnDrivenMovement*);
    RgnNavigationStatus(RGN_NATIVE_CALL* driven_schedule)(const RgnDrivenInput*,
                                                          const RgnMotionScheduleSettings*,
                                                          RgnTimedPoint*,
                                                          uint64_t,
                                                          RgnDrivenScheduleInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* driven_reserved_step)(const RgnDrivenInput*,
                                                               const RgnReservations*,
                                                               const RgnDrivenReservationBody*,
                                                               float,
                                                               RgnReservedDrivenMovement*);
    RgnNavigationStatus(RGN_NATIVE_CALL* driven_recover)(RgnReservations*,
                                                         const RgnDrivenReservationAgent*,
                                                         uint64_t,
                                                         const RgnReservationRecoverySettings*,
                                                         RgnReservationRecoveryBuffer*);
    /* ABI 1.94: model-driven Engine and mixed reservation groups. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_model_recover_reservations)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnReservationRecoverySettings* settings,
        RgnReservationRecoverySchedule* schedules,
        uint64_t scheduleCapacity,
        RgnTimedPoint* points,
        uint64_t pointCapacity,
        RgnReservationRecoveryInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_model_replan_reservations)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnReservationRecoverySettings* settings,
        RgnReservationRecoverySchedule* schedules,
        uint64_t scheduleCapacity,
        RgnTimedPoint* points,
        uint64_t pointCapacity,
        RgnReservationRecoveryInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_model_navigate_reservations)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnVec3* destinations,
        const RgnReservationRecoverySettings* settings,
        RgnReservationRecoverySchedule* schedules,
        uint64_t scheduleCapacity,
        RgnTimedPoint* points,
        uint64_t pointCapacity,
        RgnReservationRecoveryInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_model_navigate_formation)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnPluginTransform* frame,
        const RgnFormationSettings* formation,
        const RgnFormationSlot* slots,
        uint64_t slotCount,
        const RgnReservationRecoverySettings* recovery,
        RgnFormationInfo* placement,
        RgnFormationAssignment* assignments,
        uint64_t assignmentCapacity,
        RgnReservationRecoverySchedule* schedules,
        uint64_t scheduleCapacity,
        RgnTimedPoint* points,
        uint64_t pointCapacity,
        RgnReservationRecoveryInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_model_reconsider_reservations)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnTrafficSettings* traffic,
        const RgnReservationRecoverySettings* recovery,
        RgnReservationRecoveryBuffer* current,
        RgnReservationRecoveryBuffer* candidate,
        RgnTrafficInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_driven_step)(RgnNavigationEngine* engine,
                                                             const RgnNavigationEngineHandle* agent,
                                                             const RgnDrivenInput* input,
                                                             float dt,
                                                             RgnNavigationEngineFrame* frame,
                                                             RgnDrivenMovement* movement);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_driven_schedule)(
        const RgnNavigationEngine* engine,
        const RgnNavigationEngineHandle* agent,
        const RgnDrivenInput* input,
        const RgnMotionScheduleSettings* settings,
        RgnTimedPoint* points,
        uint64_t capacity,
        RgnDrivenScheduleInfo* output);
    /* ABI 1.95 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* action_trajectory_create)(
        const RgnMotionPlanActionInfo*, const RgnVec3*, uint64_t, RgnActionTrajectory**, float*);
    void(RGN_NATIVE_CALL* action_trajectory_destroy)(RgnActionTrajectory*);
    RgnNavigationStatus(RGN_NATIVE_CALL* action_trajectory_sample)(const RgnActionTrajectory*,
                                                                   float,
                                                                   RgnMovementState*);
    /* ABI 1.96 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* action_trajectory_custom)(
        const RgnActionTrajectoryCallbacks*, RgnActionTrajectory**);
    /* ABI 1.97 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* action_trajectory_advance)(
        const RgnActionTrajectory*, float, float, RgnMovementState*, float*);
    RgnNavigationStatus(RGN_NATIVE_CALL* action_trajectory_schedule)(
        const RgnActionTrajectory*,
        float,
        const RgnMotionScheduleSettings*,
        RgnTimedPoint*,
        uint64_t,
        uint64_t*,
        RgnMovementState*,
        uint64_t*,
        uint32_t*);
    /* ABI 1.98 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* action_trajectory_reserved_step)(
        const RgnActionTrajectory*,
        float,
        const RgnReservations*,
        uint64_t,
        uint64_t,
        float,
        const RgnVec3*,
        const RgnMovementState*,
        float,
        RgnMovementState*,
        float*,
        RgnReservationConflict*);
    /* ABI 1.99 tail. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_capture_playback)(const RgnNavigationEngine*,
                                                                  const RgnNavigationEngineHandle*,
                                                                  RgnNavigationPlayback**);
    void(RGN_NATIVE_CALL* playback_destroy)(RgnNavigationPlayback*);
    RgnNavigationStatus(RGN_NATIVE_CALL* playback_update)(RgnNavigationPlayback*,
                                                          const RgnMovementState*,
                                                          float,
                                                          RgnNavigationEngineFrame*);
    RgnNavigationStatus(RGN_NATIVE_CALL* playback_status)(const RgnNavigationPlayback*,
                                                          RgnNavigationEngineFrame*);
    RgnNavigationStatus(RGN_NATIVE_CALL* playback_capture_action)(const RgnNavigationPlayback*,
                                                                  RgnNavigationAction**);
    RgnNavigationStatus(RGN_NATIVE_CALL* playback_complete_action)(RgnNavigationPlayback*,
                                                                   uint64_t,
                                                                   uint64_t,
                                                                   RgnNavigationActionOutcome);
    RgnNavigationStatus(RGN_NATIVE_CALL* playback_motion_plan)(const RgnNavigationPlayback*,
                                                               RgnMotionPlan**);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_publish_prepared)(
        RgnReservations*,
        const RgnPreparedReservation*,
        uint64_t,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoveryBuffer*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_update_action)(RgnNavigationEngine*,
                                                               const RgnNavigationEngineHandle*,
                                                               uint64_t,
                                                               uint64_t,
                                                               const RgnMovementState*,
                                                               const RgnMovementState*,
                                                               float,
                                                               RgnNavigationEngineFrame*);
    RgnNavigationStatus(RGN_NATIVE_CALL* domain_routes_create)(
        const RgnIncrementalSettings* settings, uint32_t flow, RgnDomainRoutes** output);
    void(RGN_NATIVE_CALL* domain_routes_destroy)(RgnDomainRoutes* routes);
    RgnNavigationStatus(RGN_NATIVE_CALL* domain_routes_clear)(RgnDomainRoutes* routes);
    RgnNavigationStatus(RGN_NATIVE_CALL* domain_routes_info)(const RgnDomainRoutes* routes,
                                                             RgnIncrementalInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_set_domain_routes)(
        RgnNavigationEngine* engine,
        const RgnNavigationEngineHandle* agent,
        const RgnDomainRoutes* routes);
    RgnNavigationStatus(RGN_NATIVE_CALL* playback_schedule)(const RgnNavigationPlayback*,
                                                            const RgnMovementState*,
                                                            const RgnMotionScheduleSettings*,
                                                            RgnActionPredictionCallback,
                                                            void*,
                                                            RgnTimedPoint*,
                                                            uint64_t,
                                                            uint64_t*,
                                                            RgnMovementState*,
                                                            uint64_t*,
                                                            uint32_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_recover_playback)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationModelObservation*,
        uint64_t,
        const RgnActionPredictionCallback*,
        void* const*,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoveryBuffer*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_replan_playback)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationModelObservation*,
        uint64_t,
        const RgnActionPredictionCallback*,
        void* const*,
        const RgnVec3*,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoveryBuffer*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_formation_playback)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnActionPredictionCallback* predictors,
        void* const* contexts,
        const RgnPluginTransform* frame,
        const RgnFormationSettings* formation,
        const RgnFormationSlot* slots,
        uint64_t slotCount,
        const RgnReservationRecoverySettings* recovery,
        RgnFormationInfo* placement,
        RgnFormationAssignment* assignments,
        uint64_t assignmentCapacity,
        RgnReservationRecoveryBuffer* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_traffic_playback)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationModelObservation* observations,
        uint64_t count,
        const RgnActionPredictionCallback* predictors,
        void* const* contexts,
        const RgnTrafficSettings* traffic,
        const RgnReservationRecoverySettings* recovery,
        RgnReservationRecoveryBuffer* current,
        RgnReservationRecoveryBuffer* candidate,
        RgnTrafficInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_compare_prepared)(
        const RgnReservations*,
        const RgnPreparedTrafficAgent*,
        uint64_t,
        const RgnNavigationQueryPolicy*,
        const RgnTrafficSettings*,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoveryBuffer*,
        RgnReservationRecoveryBuffer*,
        RgnTrafficInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_set_braking)(RgnNavigationEngine*,
                                                             const RgnNavigationEngineHandle*,
                                                             uint32_t);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_create)(const RgnNavigationProvider*,
                                                                 const RgnIncrementalSettings*,
                                                                 uint32_t,
                                                                 RgnProviderRoutes**);
    void(RGN_NATIVE_CALL* provider_routes_destroy)(RgnProviderRoutes*);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_find)(RgnProviderRoutes*,
                                                               const RgnNavigationPathQuery*,
                                                               RgnNavigationPath**);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_field)(RgnProviderRoutes*,
                                                                const RgnNavigationPathQuery*,
                                                                RgnNavigationFlowField**);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_info)(const RgnProviderRoutes*,
                                                               RgnIncrementalInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_clear)(RgnProviderRoutes*);
    RgnNavigationStatus(RGN_NATIVE_CALL* domain_routes_provider_info)(const RgnDomainRoutes*,
                                                                      uint64_t,
                                                                      RgnIncrementalInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_source)(RgnProviderRoutes*,
                                                                 const RgnNavigationProvider*);
    RgnNavigationStatus(RGN_NATIVE_CALL* provider_routes_copy)(const RgnProviderRoutes*,
                                                               RgnProviderRoutes**);
    RgnNavigationStatus(RGN_NATIVE_CALL* flow_copy_positions)(const RgnNavigationFlowField*,
                                                              uint64_t,
                                                              uint64_t,
                                                              RgnVec3*);
    RgnNavigationStatus(RGN_NATIVE_CALL* formation_next)(RgnNavigationFormation*);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_build)(const RgnMovingFormationSettings*,
                                                                 const RgnMovingFormationAgent*,
                                                                 uint64_t,
                                                                 const RgnPluginTransform*,
                                                                 uint64_t,
                                                                 RgnReservations*,
                                                                 uint64_t,
                                                                 RgnMovingFormation**);
    void(RGN_NATIVE_CALL* moving_formation_destroy)(RgnMovingFormation*);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_info)(const RgnMovingFormation*,
                                                                RgnMovingFormationInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_copy_frames)(const RgnMovingFormation*,
                                                                       uint64_t first,
                                                                       uint64_t count,
                                                                       RgnMovingFormationFrame*);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_copy_tracks)(const RgnMovingFormation*,
                                                                       uint64_t first,
                                                                       uint64_t count,
                                                                       RgnMovingFormationTrack*);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_copy_points)(
        const RgnMovingFormation*, uint64_t track, uint64_t first, uint64_t count, RgnTimedPoint*);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_preview_cbs)(
        const RgnReservations*,
        const RgnPreparedReservation*,
        uint64_t,
        const RgnReservationRecoverySettings*,
        RgnReservationRecoveryBuffer*);
    RgnNavigationStatus(RGN_NATIVE_CALL* compute_capabilities)(uint32_t,
                                                               uint32_t,
                                                               RgnComputeCapabilities*);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_copy_offsets)(const RgnMovingFormation*,
                                                                        uint64_t,
                                                                        uint64_t,
                                                                        RgnVec3*);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_preview_catalog)(
        const RgnReservations*,
        const RgnPreparedReservationCatalog*,
        uint64_t,
        const RgnReservationRecoverySettings*,
        RgnReservationCatalogBuffer*);
    RgnNavigationStatus(RGN_NATIVE_CALL* reservations_publish_catalog)(
        RgnReservations*,
        const RgnPreparedReservationCatalog*,
        uint64_t,
        const RgnReservationRecoverySettings*,
        RgnReservationCatalogBuffer*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_replan_catalog)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationModelObservation*,
        uint64_t,
        const RgnReservationRouteCatalogSettings*,
        const RgnReservationRecoverySettings*,
        RgnReservationCatalogBuffer*,
        const RgnActionPredictionCallback*,
        void* const*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_navigate_catalog)(
        RgnNavigationEngine*,
        RgnReservations*,
        const RgnReservationModelObservation*,
        uint64_t,
        const RgnVec3*,
        const RgnReservationRouteCatalogSettings*,
        const RgnReservationRecoverySettings*,
        RgnReservationCatalogBuffer*,
        const RgnActionPredictionCallback*,
        void* const*);
    RgnNavigationStatus(RGN_NATIVE_CALL* cancellation_create)(RgnCancellationToken** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* cancellation_cancel)(RgnCancellationToken* value);
    void(RGN_NATIVE_CALL* cancellation_destroy)(RgnCancellationToken* value);
    RgnNavigationStatus(RGN_NATIVE_CALL* moving_formation_step)(
        const RgnMovingFormation* value,
        uint64_t point,
        const RgnMovementState* const* observations,
        uint64_t count,
        RgnReservations* table,
        uint64_t revision,
        const RgnExecutionControl* execution,
        RgnMovingFormationStepInfo* info,
        RgnMovementState* const* next_states,
        RgnMovementCommand* const* next_commands);
    RgnNavigationStatus(RGN_NATIVE_CALL* trajectory_sample_span)(
        const RgnNavigationTrajectory* trajectory,
        uint64_t span,
        float parameter,
        RgnNavigationTrajectorySample* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_prepare_moving_formation)(
        RgnNavigationEngine* engine,
        RgnReservations* table,
        const RgnReservationRecoveryObservation* observations,
        uint64_t count,
        const RgnPluginTransform* frames,
        uint64_t frameCount,
        const RgnMovingFormationSettings* settings,
        RgnMovingFormation** output);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_update_moving_formation)(
        RgnNavigationEngine* engine,
        RgnMovingFormation* program,
        const RgnReservationRecoveryObservation* observations,
        uint64_t count,
        const RgnExecutionControl* execution,
        RgnMovingFormationStepInfo* info,
        RgnMovementState* const* next_states,
        RgnMovementCommand* const* next_commands);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_observe_motion)(
        RgnAvoidanceSystem* value,
        uint64_t agent,
        const RgnNavigationAgentProfile* profile,
        const RgnMovementState* state,
        const RgnAvoidanceMotionSettings* settings);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_update_motion)(RgnAvoidanceSystem* value,
                                                                  uint64_t agent,
                                                                  const RgnMovementState* state);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_clear_motion)(RgnAvoidanceSystem* value,
                                                                 uint64_t agent);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_last_step)(const RgnAvoidanceSystem* value,
                                                              RgnAvoidanceStepInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_motion_state)(const RgnAvoidanceSystem* value,
                                                                 uint64_t agent,
                                                                 RgnMovementState* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* traffic_compare_forecasts)(
        const RgnTrafficForecast* current,
        const RgnTrafficForecast* candidate,
        const RgnNavigationQueryPolicy* traffic,
        const RgnTrafficSettings* settings,
        const RgnExecutionControl* execution,
        RgnTrafficInfo* output);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_step_intents)(RgnAvoidanceSystem*,
                                                                 const RgnAvoidanceMotionIntent*,
                                                                 uint64_t,
                                                                 const RgnAvoidanceIntentSettings*,
                                                                 RgnAvoidanceIntentInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_capture_intents)(
        RgnAvoidanceSystem* system,
        const RgnAvoidanceMotionIntent* sources,
        uint64_t count,
        const RgnAvoidanceIntentSettings* settings,
        uint32_t capture_start,
        uint32_t execution_thread,
        RgnPreparedAvoidanceIntents** work,
        RgnAvoidanceIntentInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* prepared_avoidance_intents_execute)(
        RgnPreparedAvoidanceIntents* work);
    RgnNavigationStatus(RGN_NATIVE_CALL* prepared_avoidance_intents_info)(
        const RgnPreparedAvoidanceIntents* work, uint32_t* ready, RgnAvoidanceIntentInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* prepared_avoidance_intents_destroy)(
        RgnPreparedAvoidanceIntents* work);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_retain_prepared_intents)(
        RgnAvoidanceSystem* system, RgnPreparedAvoidanceIntents* work, uint32_t* retained);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_admit_prepared_intents)(
        RgnAvoidanceSystem* system,
        RgnPreparedAvoidanceIntents* work,
        const RgnAvoidanceMotionIntent* sources,
        uint64_t count,
        const RgnAvoidanceIntentSettings* settings,
        uint64_t elapsed,
        RgnAvoidanceIntentInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_begin_intent_step)(
        RgnAvoidanceSystem* system,
        const RgnAvoidanceMotionIntent* sources,
        uint64_t count,
        const RgnAvoidanceIntentSettings* settings,
        uint32_t execution_thread,
        RgnPreparedAvoidanceIntents** work,
        RgnAvoidanceIntentInfo* info);
    RgnNavigationStatus(RGN_NATIVE_CALL* avoidance_finish_intent_step)(
        RgnAvoidanceSystem* system,
        RgnPreparedAvoidanceIntents* work,
        const RgnAvoidanceMotionIntent* sources,
        uint64_t count,
        const RgnAvoidanceIntentSettings* settings,
        RgnAvoidanceIntentInfo* info);
    /** ABI 1.127: geometric arrival proposals, independent of reservation execution. */
    RgnNavigationStatus(RGN_NATIVE_CALL* arrival_layout_propose)(const RgnArrivalLayoutParticipant*,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 uint32_t,
                                                                 uint64_t,
                                                                 uint64_t,
                                                                 float,
                                                                 RgnArrivalLayoutResult*);
    /** ABI 1.128: admitted transactional arrival placement and assignment. */
    RgnNavigationStatus(RGN_NATIVE_CALL* arrival_placement_prepare)(
        const RgnArrivalLayoutParticipant*,
        uint64_t,
        uint64_t,
        uint32_t,
        uint64_t,
        uint64_t,
        float,
        uint64_t,
        const RgnExecutionControl*,
        RgnArrivalLayoutResult*,
        uint64_t,
        RgnArrivalPlacementInfo*);
    /** ABI 1.129: complete rested-cohort geometric proposal; no motion publication. */
    RgnNavigationStatus(RGN_NATIVE_CALL* rested_arrivals_propose)(
        const RgnRestedArrivalParticipant*,
        uint64_t,
        uint64_t,
        uint64_t,
        uint64_t,
        const RgnExecutionControl*,
        RgnArrivalLayoutResult*,
        uint64_t,
        RgnRestedArrivalInfo*);
    /** ABI 1.130: stationary Ground candidate route; no movement publication. */
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_ground_propose)(const RgnStationaryGroundQuery*,
                                                                    const RgnStationaryGroundBody*,
                                                                    uint64_t,
                                                                    uint64_t,
                                                                    const RgnTrajectoryConstraint*,
                                                                    const RgnIncrementalSettings*,
                                                                    const RgnExecutionControl*,
                                                                    RgnStationaryGroundWork*,
                                                                    RgnVec3*,
                                                                    uint64_t,
                                                                    RgnStationaryGroundInfo*);
    /** ABI 1.131: structural output capacity, computed by the native seed registry. */
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_ground_capacity)(uint64_t, uint64_t, uint64_t*);
    /** ABI 1.133: synchronous typed swept-segment diagnostics. */
    RgnNavigationStatus(RGN_NATIVE_CALL* constraint_classify_segment)(const RgnRetainedConstraint*,
                                                                      const RgnVec3*,
                                                                      const RgnVec3*,
                                                                      float,
                                                                      RgnTrajectorySegmentStatus*);
    /** ABI 1.134 ordered preparation and initial-controller ownership. */
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_prepare)(const RgnMovementController*,
                                                           const RgnMovementState*,
                                                           const RgnMovementPreparationSettings*,
                                                           RgnPreparedMovement**);
    void(RGN_NATIVE_CALL* movement_preparation_destroy)(RgnPreparedMovement*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_preparation_info)(const RgnPreparedMovement*,
                                                                    RgnMovementPreparationInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_preparation_points)(const RgnPreparedMovement*,
                                                                      RgnTimedPoint*,
                                                                      uint64_t,
                                                                      uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_preparation_controller)(
        const RgnPreparedMovement*, RgnMovementController**);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_continuation_capture)(const RgnReservations*, uint64_t,
        const RgnMovementContinuationMember*, uint64_t, float, const struct RgnExecutionControl*, RgnMovementContinuation**);
    void(RGN_NATIVE_CALL* movement_continuation_destroy)(RgnMovementContinuation*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_continuation_info)(const RgnMovementContinuation*, RgnMovementContinuationInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* movement_continuation_step)(RgnMovementContinuation*, const RgnMovementContinuationObservation*,
        uint64_t, RgnMovementContinuationStep*, uint64_t, RgnMovementContinuationInfo*);
    void(RGN_NATIVE_CALL* movement_continuation_revoke)(RgnMovementContinuation*);
    /** ABI 1.137: owned explicitly granted stationary Ground preparation. */
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_prepare)(const RgnStationaryCohortMember*, uint64_t, uint64_t,
        const RgnStationaryGroundBody*, uint64_t, uint64_t, const RgnStationaryCohortGrant*,
        const struct RgnExecutionControl*, RgnPreparedStationaryCohort**);
    void(RGN_NATIVE_CALL* stationary_cohort_destroy)(RgnPreparedStationaryCohort*);
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_info)(const RgnPreparedStationaryCohort*, RgnStationaryCohortInfo*);
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_member)(const RgnPreparedStationaryCohort*, uint64_t, RgnStationaryCohortReceipt*);
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_order)(const RgnPreparedStationaryCohort*, uint64_t*, uint64_t, uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_points)(const RgnPreparedStationaryCohort*, uint64_t, RgnTimedPoint*, uint64_t, uint64_t*);
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_candidate)(const RgnPreparedStationaryCohort*, uint64_t, RgnPreparedMovement**);
    RgnNavigationStatus(RGN_NATIVE_CALL* stationary_cohort_source_status)(const RgnPreparedStationaryCohort*, RgnMovementPreparationStatus*);
    /** ABI 1.140: monolithic Ground replacement; earlier dispatch prefixes are unchanged. */
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_replace_ground)(RgnNavigationEngine*,
                                                                const RgnNavigationEngineHandle*,
                                                                const RgnTriangle*,
                                                                uint64_t,
                                                                const RgnAabb*,
                                                                const RgnGroundNavigationSettings*,
                                                                RgnNavigationEngineRegionInfo*);
    /** ABI 1.141: separate per-call metadata; existing dispatch prefixes stay unchanged. */
    RgnNavigationStatus(RGN_NATIVE_CALL* driven_step_with_receipt)(const RgnDrivenInput*,
                                                                   float,
                                                                   RgnDrivenMovement*,
                                                                   RgnDrivenStepReceipt*);
    RgnNavigationStatus(RGN_NATIVE_CALL* driven_reserved_step_with_receipt)(
        const RgnDrivenInput*,
        const RgnReservations*,
        const RgnDrivenReservationBody*,
        float,
        RgnReservedDrivenMovement*,
        RgnDrivenStepReceipt*);
    RgnNavigationStatus(RGN_NATIVE_CALL* engine_driven_step_with_receipt)(
        RgnNavigationEngine*,
        const RgnNavigationEngineHandle*,
        const RgnDrivenInput*,
        float,
        RgnNavigationEngineFrame*,
        RgnDrivenMovement*,
        RgnDrivenStepReceipt*);
} RgnNativeApi;

/** Bounded event stream. kind: 1 query, 2 chunk, 3 registry.
 * identity: query/chunk/registration ID. phase: corresponding native enum, zero-based.
 * detail: query PathStatus+1 (0 absent), chunk volume count, or registry kind (zero-based).
 * timestamp_nanoseconds is monotonic process time, never a wall clock.
 * PathStatus: success, partial, noPath, invalidRequest, budgetExceeded, staleVolume,
 * cancelled, timedOut. Registry kind: planner, cost, constraint, heuristic, provider. */
typedef uint32_t RgnNavigationEventKind;
enum {
    RGN_EVENT_QUERY = 1,
    RGN_EVENT_CHUNK = 2,
    RGN_EVENT_REGISTRY = 3
};
enum {
    RGN_QUERY_EVENT_SUBMITTED = 0,
    RGN_QUERY_EVENT_STARTED = 1,
    RGN_QUERY_EVENT_FINISHED = 2,
    RGN_QUERY_EVENT_REJECTED = 3
};
enum {
    RGN_CHUNK_EVENT_REGISTERED = 0,
    RGN_CHUNK_EVENT_UNREGISTERED = 1,
    RGN_CHUNK_EVENT_LOADED = 2,
    RGN_CHUNK_EVENT_UNLOADED = 3,
    RGN_CHUNK_EVENT_LOAD_FAILED = 4
};
enum {
    RGN_REGISTRY_EVENT_REGISTERED = 0,
    RGN_REGISTRY_EVENT_UNREGISTERED = 1,
    RGN_REGISTRY_EVENT_CLEARED = 2
};
enum {
    RGN_EVENT_REGISTRY_PLANNER = 0,
    RGN_EVENT_REGISTRY_COST = 1,
    RGN_EVENT_REGISTRY_CONSTRAINT = 2,
    RGN_EVENT_REGISTRY_HEURISTIC = 3,
    RGN_EVENT_REGISTRY_PROVIDER = 4
};
enum {
    RGN_EVENT_OUTCOME_ABSENT = 0,
    RGN_EVENT_OUTCOME_SUCCESS = 1,
    RGN_EVENT_OUTCOME_PARTIAL = 2,
    RGN_EVENT_OUTCOME_NO_PATH = 3,
    RGN_EVENT_OUTCOME_INVALID_REQUEST = 4,
    RGN_EVENT_OUTCOME_BUDGET_EXCEEDED = 5,
    RGN_EVENT_OUTCOME_STALE_VOLUME = 6,
    RGN_EVENT_OUTCOME_CANCELLED = 7,
    RGN_EVENT_OUTCOME_TIMED_OUT = 8
};
typedef struct RgnNavigationEvent {
    uint64_t sequence, timestamp_nanoseconds, identity;
    uint32_t kind, phase;
    uint64_t detail;
} RgnNavigationEvent;
typedef struct RgnNavigationEventStats {
    uint32_t struct_size, struct_version;
    uint64_t buffered, published, dropped;
} RgnNavigationEventStats;
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_events_create(uint64_t capacity, RgnNavigationEventStream**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_events_destroy(RgnNavigationEventStream*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_events_drain(
    RgnNavigationEventStream*, RgnNavigationEvent*, uint64_t capacity, uint64_t* count);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_events_get_stats(const RgnNavigationEventStream*, RgnNavigationEventStats*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_planner_registry_create_with_events(const RgnNavigationEventStream*,
                                                   RgnNavigationPlannerRegistry**);

/** ABI 1.45: compile once and retain the planner, policy and observer owners.
 * start/goal in settings are ignored after validation; execution supplies new endpoints.
 * Compilation does not snapshot a world. Each execution queries its supplied Volume. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_pipeline_create(
    const RgnNavigationPlanner*, const RgnNavigationPathQuery*, RgnNavigationQueryPipeline**);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_navigation_pipeline_destroy(RgnNavigationQueryPipeline*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_pipeline_find_path(const RgnNavigationQueryPipeline*,
                                  const RgnNavigationVolume*,
                                  const RgnVec3* start,
                                  const RgnVec3* goal,
                                  RgnNavigationPath**);

/** Returns a zeroed, correctly sized function table request. */
static inline RgnNativeApi
rgn_native_api_init(void) { // NOLINT(modernize-redundant-void-arg): C ABI.
#ifdef __cplusplus
    RgnNativeApi api{};
    api.struct_size = static_cast<uint32_t>(sizeof(RgnNativeApi));
#else
    RgnNativeApi api = {0};
    api.struct_size = (uint32_t)sizeof(RgnNativeApi);
#endif
    api.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    return api;
}

#define RGN_NATIVE_API_INIT rgn_native_api_init()

/** Resolves the function table for @p requested_abi_major into initialized @p output_api. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_create_custom(const RgnNavigationPath*,
                                        const RgnNavigationVolume*,
                                        const RgnNavigationTrajectorySettings*,
                                        const RgnSmoothingSettings*,
                                        const RgnSmoothingStrategy*,
                                        RgnNavigationTrajectory**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_trajectory_custom(RgnMovementController*,
                                              const RgnNavigationPath*,
                                              const RgnNavigationVolume*,
                                              const RgnNavigationTrajectorySettings*,
                                              const RgnSmoothingSettings*,
                                              const RgnSmoothingStrategy*);

/** ABI 1.30: standalone fitting with the same smoothing policy as Engine agents. */
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_trajectory_create_configured(const RgnNavigationPath*,
                                            const RgnNavigationVolume*,
                                            const RgnNavigationTrajectorySettings*,
                                            const RgnSmoothingSettings*,
                                            RgnNavigationTrajectory**);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_controller_set_trajectory_configured(RgnMovementController*,
                                                  const RgnNavigationPath*,
                                                  const RgnNavigationVolume*,
                                                  const RgnNavigationTrajectorySettings*,
                                                  const RgnSmoothingSettings*);

RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_native_get_api(uint32_t requested_abi_major,
                                                                      RgnNativeApi* output_api);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_steering_evaluate(const RgnSteeringObservation*, const RgnSteeringIntent*, RgnVec3*);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_orca_create(const RgnOrcaSettings* settings,
                                                                   RgnAvoidanceSystem** output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_context_steering_create(
    const RgnContextSteeringSettings* settings, RgnAvoidanceSystem** output);
RGN_NATIVE_API void RGN_NATIVE_CALL rgn_avoidance_destroy(RgnAvoidanceSystem* system);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_orca_add_agent(RgnAvoidanceSystem* system,
                   const RgnVec3* position,
                   const RgnOrcaAgentSettings* settings,
                   uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_add_agent(RgnAvoidanceSystem* system,
                               const RgnVec3* position,
                               const RgnContextAgentSettings* settings,
                               uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_add_obstacle(RgnAvoidanceSystem* system,
                                  const RgnVec3* position,
                                  const RgnAvoidanceShape* shape,
                                  const RgnVec3* velocity,
                                  uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_remove_agent(RgnAvoidanceSystem* system, uint64_t agent);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_get_agent_count(RgnAvoidanceSystem* system, uint64_t* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_set_position(RgnAvoidanceSystem* system, uint64_t agent, const RgnVec3* position);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_set_preferred_velocity(
    RgnAvoidanceSystem* system, uint64_t agent, const RgnVec3* velocity);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_context_steering_set_velocity(
    RgnAvoidanceSystem* system, uint64_t agent, const RgnVec3* velocity);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_set_shape(RgnAvoidanceSystem* system, uint64_t agent, const RgnAvoidanceShape* shape);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_get_agent_state(
    RgnAvoidanceSystem* system, uint64_t agent, RgnAvoidanceAgentState* output);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_step(
    RgnAvoidanceSystem* system, const RgnNavigationVolume* volume, float boundary_padding);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_set_pair(RgnAvoidanceSystem* system,
                              uint64_t observer,
                              uint64_t neighbour,
                              const RgnContextPairParameters* parameters);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_clear_pair(RgnAvoidanceSystem* system, uint64_t observer, uint64_t neighbour);
RGN_NATIVE_API RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_set_intent(RgnAvoidanceSystem* system,
                         uint64_t agent,
                         const RgnSteeringIntent* intent,
                         const RgnVec3* forward);

/** @} */

#ifdef __cplusplus
}
#endif
