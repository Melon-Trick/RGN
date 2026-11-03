#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/avoidance_motion_algorithm.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_pair_improvement.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Frame {
    Vec3 forward, side, up, origin;
    Vec3 point(float x, float y) const {
        return origin + forward * x + side * y;
    }
};
void samples(avoidance_detail::IntentForecast& out,
             std::initializer_list<float> values,
             const Frame& frame,
             float scale,
             float sign) {
    out.states.clear();
    out.observation.preferred = frame.forward * sign;
    for (const auto value : values) {
        MovementState state;
        state.position = frame.point(value * scale * sign, 0);
        if (!out.states.empty()) {
            const auto& previous = out.states.back();
            state.velocity = state.position - previous.position;
            state.acceleration = state.velocity - previous.velocity;
        }
        out.states.push_back(state);
    }
}
void meritContract(const Frame& frame, float scale, float sign) {
    avoidance_detail::IntentForecast old(std::pmr::get_default_resource());
    avoidance_detail::IntentForecast next(std::pmr::get_default_resource());
    samples(old, {0, 1, 2, 3, 3, 3}, frame, scale, sign);
    const auto check = [&](std::initializer_list<float> values, bool expected) {
        samples(next, values, frame, scale, sign);
        require(avoidance_detail::preservesForecastAdvance(next, old) == expected,
                "temporal merit preserves every projected knot, including terminal holds");
    };
    check({0, 1, 2, 3, 3, 3}, true);
    check({0, 1.25F, 2.25F, 3.25F, 3.25F, 3.25F}, true);
    // Both first-command and terminal-only filters accept this middle regression.
    check({0, 1.25F, 1.75F, 3.25F, 3.25F, 3.25F}, false);
    check({0, .75F, 2.25F, 3.25F, 3.25F, 3.25F}, false);
    check({0, 1.25F, 2.25F, 2.75F, 2.75F, 2.75F}, false);
    check({0, 3.25F, 3.25F, 3.25F}, true);
    check({0, 1.25F, 2.25F, 3.25F, 4, 4, 4}, true);
    check({0, .75F, .75F, .75F}, false);
    check({}, false);
    samples(next, {0, 1, 2, 3, 3, 3}, frame, scale, sign);
    next.states.front().position += frame.forward * scale;
    require(!avoidance_detail::preservesForecastAdvance(next, old),
            "changed source position refuses");
    samples(next, {0, 1, 2, 3, 3, 3}, frame, scale, sign);
    next.states.back().velocity = frame.forward;
    require(!avoidance_detail::preservesForecastAdvance(next, old), "a moving tail is not a hold");
    next.states.back().velocity = {};
    next.states.back().acceleration = frame.forward;
    require(!avoidance_detail::preservesForecastAdvance(next, old),
            "unreleased acceleration refuses");
    next.states.back().acceleration = {};
    next.states[2].position.x = std::numeric_limits<float>::quiet_NaN();
    require(!avoidance_detail::preservesForecastAdvance(next, old), "nonfinite interior refuses");
    samples(next, {0, 1, 2, 3, 3, 3}, frame, scale, sign);
    old.observation.preferred.x = std::numeric_limits<float>::quiet_NaN();
    require(!avoidance_detail::preservesForecastAdvance(next, old), "nonfinite preference refuses");
    samples(old, {}, frame, scale, sign);
    require(!avoidance_detail::preservesForecastAdvance(next, old), "missing baseline refuses");
}
class FreeSupport final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 41, 1};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return from.finite() && to.finite() && radius >= 0;
    }
};
struct Actor {
    std::uint64_t id{};
    std::unique_ptr<MovementController> controller;
    MovementState state;
    bool parked{};
};
NavigationAgentProfile profile(float scale) {
    NavigationAgentProfile out;
    out.radius = .3F * scale;
    out.height = .6F * scale;
    out.maximumSpeed = 3 * scale;
    out.maximumAcceleration = 8 * scale;
    out.maximumDeceleration = 12 * scale;
    out.maximumJerk = 64 * scale;
    out.maximumTurnRateRadians = std::numbers::pi_v<float>;
    return out;
}
MovementControllerSettings movement(float scale) {
    MovementControllerSettings out;
    out.arrivalTolerance = 5 * scale;
    out.waypointTolerance = .25F * scale;
    out.lookAheadDistance = 2 * scale;
    out.slowdownDistance = 2 * scale;
    out.maximumPredictionSteps = 32;
    out.progress.minimumProgressDistance = .1F * scale;
    out.progress.stallTimeoutSeconds = 1.25F;
    out.progress.maximumSampleSeconds = .25F;
    return out;
}
double squared(Vec3 value) {
    return double(value.x) * double(value.x) + double(value.y) * double(value.y)
           + double(value.z) * double(value.z);
}
void sweptPairs(const std::vector<Actor>& actors,
                const std::vector<MovementState>& previous,
                float radius) {
    for (std::size_t i = 0; i < actors.size(); ++i)
        for (std::size_t j = 0; j < i; ++j) {
            const auto start = previous[i].position - previous[j].position;
            const auto delta = actors[i].state.position - actors[j].state.position - start;
            const double length = squared(delta);
            const double projection = double(start.x) * double(delta.x)
                                      + double(start.y) * double(delta.y)
                                      + double(start.z) * double(delta.z);
            const double t = length > 0 ? std::clamp(-projection / length, 0., 1.) : 0.;
            const double x = double(start.x) + t * double(delta.x);
            const double y = double(start.y) + t * double(delta.y);
            const double z = double(start.z) + t * double(delta.z);
            const double minimum = double(2 * radius) - 1.e-6;
            require(x * x + y * y + z * z >= minimum * minimum,
                    "published sphere sweeps remain separated");
        }
}
void journey(const Frame& frame, float scale, std::size_t count, bool reverse) {
    const auto body = profile(scale);
    AvoidanceSettings settings;
    settings.neighbourDistance *= scale;
    settings.defaultRadius *= scale;
    settings.defaultMaximumSpeed *= scale;
    const float dt = settings.timeStep;
    LocalAvoidanceSystem solver(settings);
    auto support = std::make_shared<FreeSupport>();
    std::vector<Actor> actors;
    actors.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto index = reverse ? count - i - 1 : i;
        const float sign = index % 2 == 0 ? 1.F : -1.F;
        const float lane = index / 2 == 0 ? -.625F : .625F;
        Actor actor;
        actor.state.position = frame.point(-sign * 17.8F * scale, lane * scale);
        actor.state.forward = frame.forward;
        actor.state.up = frame.up;
        actor.controller = std::make_unique<MovementController>(body, movement(scale));
        Path route;
        route.points = {{actor.state.position}, {frame.point(sign * 17 * scale, 0)}};
        require(actor.controller->setMotionPlan(
                    MotionPlan::buildConstrained(route, support, body.radius)),
                "public constrained route is admitted");
        AvoidanceAgentSettings agent;
        agent.neighbourDistance *= scale;
        agent.radius = body.radius;
        agent.maximumSpeed = body.maximumSpeed;
        agent.velocityPlaneNormal = frame.up;
        const auto id =
            solver.addAgent(actor.state.position + frame.up * (body.height * .5F), agent);
        require(id.has_value(), "public solver registration succeeds");
        actor.id = *id;
        actors.push_back(std::move(actor));
    }
    AvoidanceMotionSettings motion;
    motion.algorithm = AvoidanceMotionAlgorithm::reciprocalBraking;
    motion.maximumIterations = 512;
    motion.support(support, body.radius).offset(frame.up * (body.height * .5F));
    AvoidanceIntentSettings intents;
    intents.forecastAlgorithm = AvoidanceForecastAlgorithm::stopping;
    intents.maximumAgents = 128;
    intents.maximumBytes = 2097152;
    intents.maximumForecastSteps = 8192;
    intents.maximumPairChecks = 100000;
    intents.retrySteps = 60;
    std::vector<AvoidanceMotionIntent> sources(count);
    std::vector<MovementState> previous(count);
    for (std::size_t tick = 0; tick < 1800; ++tick) {
        for (std::size_t i = 0; i < count; ++i) {
            auto& actor = actors[i];
            previous[i] = actor.state;
            const auto command = actor.controller->update(actor.state, dt);
            require(command.valid, "observed route produces a valid command");
            require(actor.controller->progress().status != NavigationProgressStatus::stalled,
                    "each participant preserves the authored progress window");
            actor.parked = actor.parked
                           || (command.reachedPathEnd && actor.state.velocity == Vec3{}
                               && actor.state.acceleration == Vec3{});
            require(solver.setPreferredVelocity(actor.id,
                                                actor.parked ? Vec3{} : command.desiredVelocity),
                    "public preference is accepted");
            require(solver.observeMotion(actor.id, body, actor.state, motion),
                    "public physical observation succeeds");
            sources[i] = {actor.id, actor.parked ? nullptr : actor.controller.get(), 1};
        }
        const auto result = solver.stepWithIntents(sources, intents);
        require(result.applied() && result.status != AvoidanceIntentStatus::budgetExhausted,
                "bounded shared intent step is published without hiding a quota refusal");
        for (std::size_t i = 0; i < count; ++i) {
            const auto observed = solver.motionState(actors[i].id);
            require(observed.has_value(), "published physical observation is available");
            actors[i].state = *observed;
            require(observed->position.finite() && observed->velocity.finite()
                        && observed->acceleration.finite(),
                    "published state remains finite");
            require(observed->velocity.length() <= body.maximumSpeed + 1.e-5F,
                    "published speed respects the profile");
            require(observed->acceleration.length()
                        <= std::max(body.maximumAcceleration, body.maximumDeceleration) + 1.e-4F,
                    "published acceleration respects the profile");
            require((observed->acceleration - previous[i].acceleration).length()
                        <= body.maximumJerk * dt + 1.e-3F,
                    "published jerk respects the profile");
        }
        sweptPairs(actors, previous, body.radius);
        if (std::ranges::all_of(actors, [](const auto& actor) { return actor.parked; }))
            return;
    }
    throw std::runtime_error("authored journey did not finish inside its unchanged horizon");
}
} // namespace
int main() {
    try {
        const std::array frames{Frame{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {}},
                                Frame{{0, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {48, -24, 0}},
                                Frame{{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, 8, -12}}};
        for (const auto& frame : frames)
            for (float scale : {.5F, 1.F})
                for (float sign : {-1.F, 1.F})
                    meritContract(frame, scale, sign);
        for (const auto& frame : frames)
            for (float scale : {.5F, 1.F})
                for (std::size_t count : {2U, 4U})
                    for (bool reverse : {false, true}) {
                        std::cout << "journey forward=" << frame.forward.x << ',' << frame.forward.y
                                  << ',' << frame.forward.z << " scale=" << scale
                                  << " count=" << count << " reverse=" << reverse << '\n';
                        journey(frame, scale, count, reverse);
                    }
        std::cout << "24 public native progress journeys passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
