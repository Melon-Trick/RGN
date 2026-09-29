#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/avoidance/native_api_avoidance_access.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/native_shape.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/avoidance/avoidance_settings.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance.h>
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdint.h>
#include <string_view>

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/context_steering.h>

    #include <type_traits>
    #include <variant>
#endif

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

namespace {
BtsNavigationStatus accepted(bool result) {
    return result ? BTS_NAVIGATION_SUCCESS
                  : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid avoidance agent or operation");
}

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
template <class T, class F>
BtsNavigationStatus specific(BtsAvoidanceSystem* system, F&& operation) {
    return avoidanceAccess(system, [&](auto& solver) -> BtsNavigationStatus {
        if constexpr (std::is_same_v<std::decay_t<decltype(solver)>, T>)
            return operation(solver);
        else
            return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                        "operation unavailable for this avoidance solver");
    });
}

// Dispatch on a capability contract, independently of the concrete solver variant.
template <class System, class F>
BtsNavigationStatus physical(System* system, F&& operation) {
    if (!system)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing avoidance system");
    return protect([&] {
        return std::visit(
            [&](auto& solver) -> BtsNavigationStatus {
                auto* capability = queryPhysicalAvoidance(solver);
                if (!capability)
                    return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                                "physical observation unavailable for this avoidance solver");
                return operation(*capability);
            },
            system->value);
    });
}

std::optional<ContextPairParameters> pairOf(const BtsContextPairParameters* source) {
    if (!validStructure(source, sizeof(*source)) || source->ignore > 1)
        return std::nullopt;
    ContextPairParameters pair{source->avoidance_weight,
                               source->repulsion_weight,
                               source->cohesion_weight,
                               source->repulsion_distance,
                               source->cohesion_distance,
                               source->ignore != 0};
    return pair.valid() ? std::optional{pair} : std::nullopt;
}

template <class T>
BtsNavigationStatus create(T settings, BtsAvoidanceSystem** output) {
    if (!settings.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid avoidance settings");
    return protect([&]() -> BtsNavigationStatus {
        using Solver = std::conditional_t<std::is_same_v<T, AvoidanceSettings>,
                                          LocalAvoidanceSystem,
                                          ContextSteeringSystem>;
        auto result = std::make_unique<BtsAvoidanceSystem>(Solver{settings});
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus publish(std::optional<AgentId> agent, uint64_t* output) {
    if (!agent)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "agent rejected by native avoidance");
    *output = *agent;
    return BTS_NAVIGATION_SUCCESS;
}
#endif
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_orca_create(const BtsOrcaSettings* settings,
                                                    BtsAvoidanceSystem** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing avoidance output");
    *output = nullptr;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    AvoidanceSettings config;
    if (settings) {
        if (!validStructure(settings, sizeof(*settings)))
            return accepted(false);
        config.timeStep = settings->time_step;
        config.neighbourDistance = settings->neighbour_distance;
        config.maximumNeighbours = static_cast<std::size_t>(settings->maximum_neighbours);
        config.timeHorizon = settings->time_horizon;
        config.defaultRadius = settings->default_radius;
        config.defaultMaximumSpeed = settings->default_maximum_speed;
    }
    return create(config, output);
#else
    (void)settings;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_context_steering_create(
    const BtsContextSteeringSettings* settings, BtsAvoidanceSystem** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing avoidance output");
    *output = nullptr;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    ContextSteeringSettings config;
    if (settings) {
        if (!validStructure(settings, sizeof(*settings)))
            return accepted(false);
        const auto pair = pairOf(&settings->default_pair);
        if (!pair)
            return accepted(false);
        config.timeStep = settings->time_step;
        config.predictionTime = settings->prediction_time;
        config.wallPadding = settings->wall_padding;
        config.pathWeight = settings->path_weight;
        config.velocityContinuityWeight = settings->velocity_continuity_weight;
        config.stuckSpeedThreshold = settings->stuck_speed_threshold;
        config.stuckDuration = settings->stuck_duration;
        config.recoveryDuration = settings->recovery_duration;
        config.maximumNeighbours = static_cast<std::size_t>(settings->maximum_neighbours);
        config.defaultPair = *pair;
    }
    return create(config, output);
#else
    (void)settings;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}

void BTS_NATIVE_CALL bts_avoidance_destroy(BtsAvoidanceSystem* system) {
    delete system;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_orca_add_agent(BtsAvoidanceSystem* system,
                                                       const BtsVec3* position,
                                                       const BtsOrcaAgentSettings* settings,
                                                       uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    if (!position)
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return specific<LocalAvoidanceSystem>(system, [&](auto& solver) {
        if (!settings)
            return publish(solver.addAgent(convert(*position)), output);
        if (!validStructure(settings, sizeof(*settings)))
            return accepted(false);
        const auto shape = shapeOf(&settings->shape);
        if (!shape)
            return accepted(false);
        AvoidanceAgentSettings config;
        config.shape = *shape;
        config.neighbourDistance = settings->neighbour_distance;
        config.maximumNeighbours = static_cast<std::size_t>(settings->maximum_neighbours);
        config.timeHorizon = settings->time_horizon;
        config.maximumSpeed = settings->maximum_speed;
        config.velocity = convert(settings->velocity);
        config.velocityPlaneNormal = convert(settings->velocity_plane_normal);
        return publish(solver.addAgent(convert(*position), config), output);
    });
#else
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_add_agent(BtsAvoidanceSystem* system,
                               const BtsVec3* position,
                               const BtsContextAgentSettings* settings,
                               uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    if (!position)
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        ContextSteeringAgentSettings config;
        if (settings) {
            if (!validStructure(settings, sizeof(*settings)) || settings->externally_controlled > 1)
                return accepted(false);
            const auto shape = shapeOf(&settings->shape);
            if (!shape)
                return accepted(false);
            config.shape = *shape;
            config.maximumSpeed = settings->maximum_speed;
            config.maximumAcceleration = settings->maximum_acceleration;
            config.priority = settings->priority;
            config.group = settings->group;
            config.externallyControlled = settings->externally_controlled != 0;
        }
        return publish(solver.addAgent(convert(*position), config), output);
    });
#else
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_add_obstacle(BtsAvoidanceSystem* system,
                                  const BtsVec3* position,
                                  const BtsAvoidanceShape* shape,
                                  const BtsVec3* velocity,
                                  uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    if (!position || !velocity)
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    const auto geometry = shapeOf(shape);
    if (!geometry)
        return accepted(false);
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        return publish(solver.addObstacle(convert(*position), *geometry, convert(*velocity)),
                       output);
    });
#else
    (void)shape;
    return avoidanceAccess(system, [] {});
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_remove_agent(BtsAvoidanceSystem* system,
                                                               uint64_t agent) {
    return avoidanceAccess(system,
                           [&](auto& solver) { return accepted(solver.removeAgent(agent)); });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_get_agent_count(BtsAvoidanceSystem* system,
                                                                  uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    return avoidanceAccess(system, [&](auto& solver) -> BtsNavigationStatus {
        *output = static_cast<uint64_t>(solver.agentCount());
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_position(BtsAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               const BtsVec3* position) {
    if (!position)
        return accepted(false);
    return avoidanceAccess(system, [&](auto& solver) {
        return accepted(solver.setPosition(agent, convert(*position)));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_preferred_velocity(BtsAvoidanceSystem* system,
                                                                         uint64_t agent,
                                                                         const BtsVec3* velocity) {
    if (!velocity)
        return accepted(false);
    return avoidanceAccess(system, [&](auto& solver) {
        return accepted(solver.setPreferredVelocity(agent, convert(*velocity)));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_context_steering_set_velocity(BtsAvoidanceSystem* system,
                                                                      uint64_t agent,
                                                                      const BtsVec3* velocity) {
    if (!velocity)
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        return accepted(solver.setVelocity(agent, convert(*velocity)));
    });
#else
    (void)agent;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_shape(BtsAvoidanceSystem* system,
                                                            uint64_t agent,
                                                            const BtsAvoidanceShape* shape) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    const auto geometry = shapeOf(shape);
    if (!geometry)
        return accepted(false);
    return avoidanceAccess(
        system, [&](auto& solver) { return accepted(solver.setShape(agent, *geometry)); });
#else
    (void)agent;
    (void)shape;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_get_agent_state(BtsAvoidanceSystem* system,
                                                                  uint64_t agent,
                                                                  BtsAvoidanceAgentState* output) {
    if (!validStructure(output, sizeof(*output)))
        return accepted(false);
    output->position = {};
    output->velocity = {};
    output->preferred_velocity = {};
    output->stuck_time = 0;
    output->recovering = 0;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) -> BtsNavigationStatus {
        if constexpr (std::is_same_v<std::decay_t<decltype(solver)>, ContextSteeringSystem>) {
            const auto state = solver.state(agent);
            if (!state)
                return accepted(false);
            output->position = convert(state->position);
            output->velocity = convert(state->velocity);
            output->preferred_velocity = convert(state->preferredVelocity);
            output->stuck_time = state->stuckTime;
            output->recovering = state->recovering ? 1U : 0U;
        } else {
            const auto position = solver.position(agent);
            if (!position)
                return accepted(false);
            output->position = convert(*position);
            output->velocity = convert(*solver.velocity(agent));
            output->preferred_velocity = convert(*solver.preferredVelocity(agent));
        }
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)agent;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_step(BtsAvoidanceSystem* system,
                                                       const BtsNavigationVolume* volume,
                                                       float boundary_padding) {
    if (!std::isfinite(boundary_padding) || boundary_padding < 0 || (volume && !volume->value))
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) {
        if constexpr (std::is_same_v<std::decay_t<decltype(solver)>, ContextSteeringSystem>) {
            return accepted(volume && boundary_padding == 0 && solver.step(*volume->value));
        } else
            return accepted(volume ? solver.step(*volume->value, boundary_padding) : solver.step());
    });
#else
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_context_steering_set_pair(BtsAvoidanceSystem* system,
                              uint64_t observer,
                              uint64_t neighbour,
                              const BtsContextPairParameters* parameters) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    const auto pair = pairOf(parameters);
    if (!pair)
        return accepted(false);
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        return accepted(solver.setPairParameters(observer, neighbour, *pair));
    });
#else
    (void)observer;
    (void)neighbour;
    (void)parameters;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_context_steering_clear_pair(BtsAvoidanceSystem* system,
                                                                    uint64_t observer,
                                                                    uint64_t neighbour) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        return accepted(solver.clearPairParameters(observer, neighbour));
    });
#else
    (void)observer;
    (void)neighbour;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_intent(BtsAvoidanceSystem* system,
                                                             uint64_t agent,
                                                             const BtsSteeringIntent* intent,
                                                             const BtsVec3* forward) {
    if (!forward)
        return accepted(false);
    // Use the same ABI evaluator as standalone Java/C callers; no second steering implementation.
    return avoidanceAccess(system, [&](auto& solver) -> BtsNavigationStatus {
        const auto position = solver.position(agent);
        const auto velocity = solver.velocity(agent);
        if (!position || !velocity)
            return accepted(false);
        const BtsSteeringObservation observation{sizeof(BtsSteeringObservation),
                                                 BTS_NATIVE_STRUCT_VERSION_1,
                                                 convert(*position),
                                                 convert(*velocity),
                                                 *forward};
        BtsVec3 preferred{};
        const auto status = bts_steering_evaluate(&observation, intent, &preferred);
        return status == BTS_NAVIGATION_SUCCESS
                   ? accepted(solver.setPreferredVelocity(agent, convert(preferred)))
                   : status;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_observe_motion(BtsAvoidanceSystem* system,
                             uint64_t agent,
                             const BtsNavigationAgentProfile* source,
                             const BtsMovementState* observed,
                             const BtsAvoidanceMotionSettings* settings) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    if (!validStructure(observed, movementStateSize) || !validStructure(settings, sizeof(*settings))
        || settings->reserved
        || settings->maximum_iterations > std::numeric_limits<std::size_t>::max())
        return accepted(false);
    return physical(system, [&](auto& solver) {
        const auto profile = convertAgentProfile(source);
        if (!profile)
            return accepted(false);
        AvoidanceMotionSettings policy;
        policy.algorithm = static_cast<AvoidanceMotionAlgorithm>(settings->algorithm);
        policy.maximumIterations = static_cast<std::size_t>(settings->maximum_iterations);
        if (settings->terrain) {
            if (!settings->terrain->value)
                return accepted(false);
            policy.terrain = settings->terrain->value;
        }
        policy.clearanceRadius = settings->clearance_radius;
        policy.centerOffset = convert(settings->center_offset);
        const bool result =
            solver.observeMotion(agent, *profile, convertMovementState(*observed), policy);
        if (!result && solver.lastStep().status == AvoidanceStepStatus::unsupportedCapability)
            return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                        "avoidance cannot certify this locomotion capability");
        return accepted(result);
    });
#else
    (void)agent;
    (void)source;
    (void)observed;
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_update_motion(BtsAvoidanceSystem* system,
                                                                uint64_t agent,
                                                                const BtsMovementState* observed) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    if (!validStructure(observed, movementStateSize))
        return accepted(false);
    return physical(system, [&](auto& solver) {
        return accepted(solver.observeMotion(agent, convertMovementState(*observed)));
    });
#else
    (void)agent;
    (void)observed;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_clear_motion(BtsAvoidanceSystem* system,
                                                               uint64_t agent) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return physical(system, [&](auto& solver) { return accepted(solver.clearMotion(agent)); });
#else
    (void)agent;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_last_step(const BtsAvoidanceSystem* system,
                                                            BtsAvoidanceStepInfo* output) {
    if (!system || !validStructure(output, sizeof(*output)))
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return physical(system, [&](const IPhysicalAvoidance& solver) -> BtsNavigationStatus {
        const auto report = solver.lastStep();
        output->status = static_cast<uint32_t>(report.status);
        output->reserved = 0;
        output->agent = report.agent;
        output->iterations = report.iterations;
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_motion_state(const BtsAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               BtsMovementState* output) {
    if (!system || !validStructure(output, movementStateSize))
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return physical(system, [&](const IPhysicalAvoidance& solver) -> BtsNavigationStatus {
        const auto state = solver.motionState(agent);
        if (!state)
            return accepted(false);
        copyMovementState(*state, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)agent;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
} // extern "C"
