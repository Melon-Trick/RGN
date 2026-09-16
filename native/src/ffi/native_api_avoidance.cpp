#include <beyond_the_stars/ffi/native_api_internal.h>

#include "beyond_the_stars/motion/avoidance/avoidance_settings.h"
#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/navigation/foundation/navigation_shape.h"

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/context_steering.h>

    #include <type_traits>
    #include <variant>
#endif

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsAvoidanceSystem {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    std::variant<LocalAvoidanceSystem, ContextSteeringSystem> value;
    template <class T>
    explicit BtsAvoidanceSystem(T settings) : value(std::move(settings)) {}
#endif
};

namespace {
// Validation and exception translation are shared by every solver operation.
template <class F>
BtsNavigationStatus access(BtsAvoidanceSystem* system, F&& operation) {
    if (!system)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing avoidance system");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return protect([&] { return std::visit(std::forward<F>(operation), system->value); });
#else
    (void)operation;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}

BtsNavigationStatus accepted(bool result) {
    return result ? BTS_NAVIGATION_SUCCESS
                  : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid avoidance agent or operation");
}

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
template <class T, class F>
BtsNavigationStatus specific(BtsAvoidanceSystem* system, F&& operation) {
    return access(system, [&](auto& solver) -> BtsNavigationStatus {
        if constexpr (std::is_same_v<std::decay_t<decltype(solver)>, T>)
            return operation(solver);
        else
            return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                        "operation unavailable for this avoidance solver");
    });
}

std::optional<NavigationShape> shapeOf(const BtsAvoidanceShape* source) {
    if (!validStructure(source, sizeof(*source)))
        return std::nullopt;
    NavigationShape shape;
    switch (source->type) {
        case BTS_AVOIDANCE_SPHERE:
            shape = NavigationShape::sphere(source->radius);
            break;
        case BTS_AVOIDANCE_CAPSULE:
            shape =
                NavigationShape::capsule(source->radius, source->half_height, convert(source->up));
            break;
        case BTS_AVOIDANCE_ORIENTED_BOX:
            shape = NavigationShape::orientedBox(
                convert(source->half_extents), convert(source->forward), convert(source->up));
            break;
        default:
            return std::nullopt;
    }
    return shape.valid() ? std::optional{shape} : std::nullopt;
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
    return access(system, [] {});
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
    return access(system, [] {});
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
    return access(system, [] {});
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_remove_agent(BtsAvoidanceSystem* system,
                                                               uint64_t agent) {
    return access(system, [&](auto& solver) { return accepted(solver.removeAgent(agent)); });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_get_agent_count(BtsAvoidanceSystem* system,
                                                                  uint64_t* output) {
    if (!output)
        return accepted(false);
    *output = 0;
    return access(system, [&](auto& solver) -> BtsNavigationStatus {
        *output = static_cast<uint64_t>(solver.agentCount());
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_position(BtsAvoidanceSystem* system,
                                                               uint64_t agent,
                                                               const BtsVec3* position) {
    if (!position)
        return accepted(false);
    return access(system, [&](auto& solver) {
        return accepted(solver.setPosition(agent, convert(*position)));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_preferred_velocity(BtsAvoidanceSystem* system,
                                                                         uint64_t agent,
                                                                         const BtsVec3* velocity) {
    if (!velocity)
        return accepted(false);
    return access(system, [&](auto& solver) {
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
    return access(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_shape(BtsAvoidanceSystem* system,
                                                            uint64_t agent,
                                                            const BtsAvoidanceShape* shape) {
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    const auto geometry = shapeOf(shape);
    if (!geometry)
        return accepted(false);
    return access(system,
                  [&](auto& solver) { return accepted(solver.setShape(agent, *geometry)); });
#else
    (void)agent;
    (void)shape;
    return access(system, [] {});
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
    return access(system, [&](auto& solver) -> BtsNavigationStatus {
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
    return access(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_step(BtsAvoidanceSystem* system,
                                                       const BtsNavigationVolume* volume,
                                                       float boundary_padding) {
    if (!std::isfinite(boundary_padding) || boundary_padding < 0 || (volume && !volume->value))
        return accepted(false);
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return access(system, [&](auto& solver) {
        if constexpr (std::is_same_v<std::decay_t<decltype(solver)>, ContextSteeringSystem>) {
            return accepted(volume && boundary_padding == 0 && solver.step(*volume->value));
        } else
            return accepted(volume ? solver.step(*volume->value, boundary_padding) : solver.step());
    });
#else
    return access(system, [] {});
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
    return access(system, [] {});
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
    return access(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_set_intent(BtsAvoidanceSystem* system,
                                                             uint64_t agent,
                                                             const BtsSteeringIntent* intent,
                                                             const BtsVec3* forward) {
    if (!forward)
        return accepted(false);
    // Use the same ABI evaluator as standalone Java/C callers; no second steering implementation.
    return access(system, [&](auto& solver) -> BtsNavigationStatus {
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
} // extern "C"
