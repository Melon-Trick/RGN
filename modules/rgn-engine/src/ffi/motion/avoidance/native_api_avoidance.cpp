#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/avoidance/native_api_avoidance_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/world/native_shape.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/avoidance_motion_algorithm.h>
#include <rgn/motion/avoidance/avoidance_settings.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdint.h>
#include <string_view>

#if defined(RGN_HAS_AVOIDANCE)
    #include <rgn/motion/avoidance/context_steering.h>

    #include <type_traits>
    #include <variant>
#endif

using namespace rgn;
using namespace rgn::ffi_detail;

namespace {
RgnNavigationStatus accepted(bool result) {
    return result ? RGN_NAVIGATION_SUCCESS
                  : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid avoidance agent or operation");
}

#if defined(RGN_HAS_AVOIDANCE)
template <class T, class F>
RgnNavigationStatus specific(RgnAvoidanceSystem* system, F&& operation) {
    return avoidanceAccess(system, [&](auto& solver) -> RgnNavigationStatus {
        if constexpr (std::is_same_v<std::decay_t<decltype(solver)>, T>)
            return operation(solver);
        else
            return fail(RGN_NAVIGATION_NOT_SUPPORTED,
                        "operation unavailable for this avoidance solver");
    });
}

// Dispatch on a capability contract, independently of the concrete solver variant.
template <class System, class F>
RgnNavigationStatus physical(System* system, F&& operation) {
    if (!system)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing avoidance system");
    return protect([&] {
        return std::visit(
            [&](auto& solver) -> RgnNavigationStatus {
                auto* capability = queryPhysicalAvoidance(solver);
                if (!capability)
                    return fail(RGN_NAVIGATION_NOT_SUPPORTED,
                                "physical observation unavailable for this avoidance solver");
                return operation(*capability);
            },
            system->value);
    });
}

std::optional<ContextPairParameters> pairOf(const RgnContextPairParameters* source) {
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
RgnNavigationStatus create(T settings, RgnAvoidanceSystem** output) {
    if (!settings.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid avoidance settings");
    return protect([&]() -> RgnNavigationStatus {
        using Solver = std::conditional_t<std::is_same_v<T, AvoidanceSettings>,
                                          LocalAvoidanceSystem,
                                          ContextSteeringSystem>;
        auto result = std::make_unique<RgnAvoidanceSystem>(Solver{settings});
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus publish(std::optional<AgentId> agent, uint64_t* output) {
    if (!agent)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "agent rejected by native avoidance");
    *output = *agent;
    return RGN_NAVIGATION_SUCCESS;
}
#endif
} // namespace

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_orca_create(const RgnOrcaSettings* settings,
                                                    RgnAvoidanceSystem** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing avoidance output");
    *output = nullptr;
#if defined(RGN_HAS_AVOIDANCE)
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
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_context_steering_create(
    const RgnContextSteeringSettings* settings, RgnAvoidanceSystem** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing avoidance output");
    *output = nullptr;
#if defined(RGN_HAS_AVOIDANCE)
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
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}

void RGN_NATIVE_CALL rgn_avoidance_destroy(RgnAvoidanceSystem* system) {
    delete system;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_orca_add_agent(RgnAvoidanceSystem* system,
                                                       const RgnVec3* position,
                                                       const RgnOrcaAgentSettings* settings,
                                                       uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    if (!position)
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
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

RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_add_agent(RgnAvoidanceSystem* system,
                               const RgnVec3* position,
                               const RgnContextAgentSettings* settings,
                               uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    if (!position)
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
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

RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_add_obstacle(RgnAvoidanceSystem* system,
                                  const RgnVec3* position,
                                  const RgnAvoidanceShape* shape,
                                  const RgnVec3* velocity,
                                  uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    if (!position || !velocity)
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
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

RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_remove_agent(RgnAvoidanceSystem* system,
                                                               uint64_t agent) {
    return avoidanceAccess(system,
                           [&](auto& solver) { return accepted(solver.removeAgent(agent)); });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_get_agent_count(RgnAvoidanceSystem* system,
                                                                  uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    return avoidanceAccess(system, [&](auto& solver) -> RgnNavigationStatus {
        *output = static_cast<uint64_t>(solver.agentCount());
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_set_position(RgnAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               const RgnVec3* position) {
    if (!position)
        return accepted(false);
    return avoidanceAccess(system, [&](auto& solver) {
        return accepted(solver.setPosition(agent, convert(*position)));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_set_preferred_velocity(RgnAvoidanceSystem* system,
                                                                         uint64_t agent,
                                                                         const RgnVec3* velocity) {
    if (!velocity)
        return accepted(false);
    return avoidanceAccess(system, [&](auto& solver) {
        return accepted(solver.setPreferredVelocity(agent, convert(*velocity)));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_context_steering_set_velocity(RgnAvoidanceSystem* system,
                                                                      uint64_t agent,
                                                                      const RgnVec3* velocity) {
    if (!velocity)
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        return accepted(solver.setVelocity(agent, convert(*velocity)));
    });
#else
    (void)agent;
    return avoidanceAccess(system, [] {});
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_set_shape(RgnAvoidanceSystem* system,
                                                            uint64_t agent,
                                                            const RgnAvoidanceShape* shape) {
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_get_agent_state(RgnAvoidanceSystem* system,
                                                                  uint64_t agent,
                                                                  RgnAvoidanceAgentState* output) {
    if (!validStructure(output, sizeof(*output)))
        return accepted(false);
    output->position = {};
    output->velocity = {};
    output->preferred_velocity = {};
    output->stuck_time = 0;
    output->recovering = 0;
#if defined(RGN_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) -> RgnNavigationStatus {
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
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    (void)agent;
    return avoidanceAccess(system, [] {});
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_step(RgnAvoidanceSystem* system,
                                                       const RgnNavigationVolume* volume,
                                                       float boundary_padding) {
    if (!std::isfinite(boundary_padding) || boundary_padding < 0 || (volume && !volume->value))
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL
rgn_context_steering_set_pair(RgnAvoidanceSystem* system,
                              uint64_t observer,
                              uint64_t neighbour,
                              const RgnContextPairParameters* parameters) {
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_context_steering_clear_pair(RgnAvoidanceSystem* system,
                                                                    uint64_t observer,
                                                                    uint64_t neighbour) {
#if defined(RGN_HAS_AVOIDANCE)
    return specific<ContextSteeringSystem>(system, [&](auto& solver) {
        return accepted(solver.clearPairParameters(observer, neighbour));
    });
#else
    (void)observer;
    (void)neighbour;
    return avoidanceAccess(system, [] {});
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_set_intent(RgnAvoidanceSystem* system,
                                                             uint64_t agent,
                                                             const RgnSteeringIntent* intent,
                                                             const RgnVec3* forward) {
    if (!forward)
        return accepted(false);
    // Use the same ABI evaluator as standalone Java/C callers; no second steering implementation.
    return avoidanceAccess(system, [&](auto& solver) -> RgnNavigationStatus {
        const auto position = solver.position(agent);
        const auto velocity = solver.velocity(agent);
        if (!position || !velocity)
            return accepted(false);
        const RgnSteeringObservation observation{sizeof(RgnSteeringObservation),
                                                 RGN_NATIVE_STRUCT_VERSION_1,
                                                 convert(*position),
                                                 convert(*velocity),
                                                 *forward};
        RgnVec3 preferred{};
        const auto status = rgn_steering_evaluate(&observation, intent, &preferred);
        return status == RGN_NAVIGATION_SUCCESS
                   ? accepted(solver.setPreferredVelocity(agent, convert(preferred)))
                   : status;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_observe_motion(RgnAvoidanceSystem* system,
                             uint64_t agent,
                             const RgnNavigationAgentProfile* source,
                             const RgnMovementState* observed,
                             const RgnAvoidanceMotionSettings* settings) {
#if defined(RGN_HAS_AVOIDANCE)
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
            return fail(RGN_NAVIGATION_NOT_SUPPORTED,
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_update_motion(RgnAvoidanceSystem* system,
                                                                uint64_t agent,
                                                                const RgnMovementState* observed) {
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_clear_motion(RgnAvoidanceSystem* system,
                                                               uint64_t agent) {
#if defined(RGN_HAS_AVOIDANCE)
    return physical(system, [&](auto& solver) { return accepted(solver.clearMotion(agent)); });
#else
    (void)agent;
    return avoidanceAccess(system, [] {});
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_last_step(const RgnAvoidanceSystem* system,
                                                            RgnAvoidanceStepInfo* output) {
    if (!system || !validStructure(output, sizeof(*output)))
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
    return physical(system, [&](const IPhysicalAvoidance& solver) -> RgnNavigationStatus {
        const auto report = solver.lastStep();
        output->status = static_cast<uint32_t>(report.status);
        output->reserved = 0;
        output->agent = report.agent;
        output->iterations = report.iterations;
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_motion_state(const RgnAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               RgnMovementState* output) {
    if (!system || !validStructure(output, movementStateSize))
        return accepted(false);
#if defined(RGN_HAS_AVOIDANCE)
    return physical(system, [&](const IPhysicalAvoidance& solver) -> RgnNavigationStatus {
        const auto state = solver.motionState(agent);
        if (!state)
            return accepted(false);
        copyMovementState(*state, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    (void)agent;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
} // extern "C"
