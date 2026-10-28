#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/actions/navigation_action_trajectory.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_link_physics.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
constexpr float tick = .03125F;
enum class Outcome {
    arrival,
    unsupportedLanding,
    unknownLanding,
    wrongLanding,
    cancelled
};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Scene {
    float scale{1};
    float offset{};
    bool rotated{}, reverse{};
    Vec3 point(float x, float y, float z) const {
        return {offset + scale * (rotated ? y : x), -offset + scale * (rotated ? x : y), scale * z};
    }
    TriangleSoup geometry() const {
        std::vector<Triangle> triangles;
        for (const auto limits : {std::array{-4.F, -1.F}, std::array{1.F, 4.F}}) {
            const auto a = point(limits[0], -2, 0), b = point(limits[1], -2, 0),
                       c = point(limits[1], 2, 0), d = point(limits[0], 2, 0);
            triangles.push_back(rotated ? Triangle{a, c, b} : Triangle{a, b, c});
            triangles.push_back(rotated ? Triangle{a, d, c} : Triangle{a, c, d});
        }
        return TriangleSoup{std::move(triangles)};
    }
    GroundBuildSettings build() const {
        GroundBuildSettings value;
        value.cellSize = .25F * scale;
        value.cellHeight = .1F * scale;
        value.agentRadius = .2F * scale;
        value.agentHeight = scale;
        value.minimumRegionSize = 1;
        value.mergedRegionSize = 2;
        value.maximumGeneratedLinks = 64;
        value.maximumClimb = .6F * scale;
        value.maximumJumpRise = 1.25F * scale;
        value.maximumJumpDistance = 4 * scale;
        value.maximumFallDistance = 3 * scale;
        return value;
    }
};
struct Journey {
    explicit Journey(const Scene& input) : scene(input) {
        provider = std::make_shared<GroundNavigationProvider>();
        require(static_cast<bool>(provider->build(scene.geometry(),
                                                  {scene.point(-5, -3, -1), scene.point(5, 3, 3)},
                                                  scene.build())),
                "generated Ground fixture build");
        require(static_cast<bool>(engine.registerProvider(provider)), "Ground provider admission");
        NavigationAgentSettings body;
        body.body.radius = .15F * scene.scale;
        body.body.height = scene.scale;
        body.motion.maximumSpeed = 2 * scene.scale;
        body.motion.maximumAcceleration = 8 * scene.scale;
        body.motion.maximumDeceleration = 8 * scene.scale;
        body.motion.maximumJerk = 40 * scene.scale;
        body.tracking.waypointTolerance = .25F * scene.scale;
        body.tracking.arrivalTolerance = .1F * scene.scale;
        body.tracking.lookAheadDistance = 2 * scene.scale;
        body.tracking.slowdownDistance = 2 * scene.scale;
        arrivalRadius = body.tracking.arrivalTolerance;
        static_cast<void>(body.actions.allow(navigation_actions::groundLink));
        agent = engine.createAgent(body);
        require(agent.has_value(), "Ground agent admission");
        require(engine.registerProviderLinkHandler(
                    navigation_domains::ground, NavigationActionRegistration::external(1, 4, true)),
                "host-owned Ground executor");
        const auto from = scene.point(scene.reverse ? 3.F : -3.F, 0, 0);
        goal = scene.point(scene.reverse ? -3.F : 3.F, 0, 0);
        require(static_cast<bool>(engine.navigate(*agent, from, goal)), "generated jump route");
        const auto plan = engine.motionPlan(*agent);
        require(plan && plan->segmentCount() == 2 && plan->departure(0)
                    && plan->departure(0)->providerLink,
                "generated gap must remain one explicit provider-local action");
        state.position = plan->path().points.front().position;
        arrival = plan->path().points.back().position;
        state.support = NavigationSupportState::supported;
        witness.emplace(body.profile(), body.tracking);
        require(witness->setMotionPlan(*plan->segment(1)), "independent landing controller");
    }
    void integrate(const NavigationEngineFrame& frame) {
        if (frame.state == NavigationEngineAgentState::failed)
            std::cerr << "refused_position=" << state.position.x << ',' << state.position.y << ','
                      << state.position.z << " velocity=" << state.velocity.x << ','
                      << state.velocity.y << ',' << state.velocity.z
                      << " acceleration=" << state.acceleration.x << ',' << state.acceleration.y
                      << ',' << state.acceleration.z << " segment=" << frame.segmentIndex
                      << " independent_valid=" << witnessCommand.valid << '\n';
        require(frame.state != NavigationEngineAgentState::failed, frame.message.c_str());
        if (frame.movement.valid) {
            state.position += frame.movement.desiredVelocity * tick;
            state.velocity = frame.movement.desiredVelocity;
            state.acceleration = frame.movement.desiredAcceleration;
            state.forward = frame.movement.desiredForward;
            state.up = frame.movement.desiredUp;
        }
    }
    NavigationPendingAction approach() {
        for (std::size_t n = 0; n < 2048; ++n) {
            if (const auto pending = engine.pendingAction(*agent))
                return *pending;
            integrate(engine.update(*agent, state, tick));
        }
        throw std::runtime_error("generated Ground jump never dispatched");
    }
    bool fly(const NavigationPendingAction& pending, Outcome outcome) {
        const auto polled = engine.pendingAction(*agent);
        require(polled && polled->execution.elapsedSeconds == pending.execution.elapsedSeconds
                    && pending.execution.traversal.providerLink
                    && pending.execution.traversal.providerLink->source != 0
                    && pending.execution.traversal.providerLink->reference != 0,
                "polling preserves clock and generated provider provenance");
        require(!engine.completeAction(*agent,
                                       pending.execution.id,
                                       pending.execution.request + 1,
                                       NavigationActionStatus::succeeded)
                    && engine.pendingAction(*agent)->execution.elapsedSeconds
                           == pending.execution.elapsedSeconds,
                "stale request cannot consume the generated action");
        if (outcome == Outcome::cancelled) {
            require(engine.cancel(*agent) && !engine.pendingAction(*agent)
                        && !engine.completeAction(*agent,
                                                  pending.execution.id,
                                                  pending.execution.request,
                                                  NavigationActionStatus::succeeded),
                    "cancellation invalidates the exact pending execution");
            return false;
        }
        const auto arc = makeActionTrajectory(state.position, pending.landing, 0, [&](auto& p) {
            p.motion(NavigationTransitionMotion::ballistic)
                .durationSeconds(1)
                .gravity({0, 0, -8 * scene.scale})
                .entryDirection(
                    (pending.landing - state.position + Vec3{0, 0, 4 * scene.scale}).normalized())
                .maximumSpeed(8 * scene.scale);
        });
        require(arc && arc->sample(0)->position == state.position,
                "host launch starts at the observed position, never snapped to takeoff");
        for (std::size_t n = 1; n <= 32; ++n) {
            auto next = *arc->sample(static_cast<float>(n) * tick);
            // This fixture has only two horizontal floors and no ceiling/walls.
            // Its analytic flight stays in their open upper half-space; ordinary
            // approach/landing spans keep the native positive-body Ground certificate.
            require(next.position.z >= std::min(state.position.z, pending.landing.z),
                    "host arc must remain above the fixture floors");
            next.support = NavigationSupportState::unsupported;
            const auto accepted = engine.updateAction(
                *agent, pending.execution.id, pending.execution.request, state, next, tick);
            require(accepted.movement.valid, "native protocol must accept host-owned flight");
            state = next;
        }
        require(engine.pendingAction(*agent).has_value(),
                "reaching the endpoint cannot implicitly acknowledge landing");
        // Fixture host resolves impact, then reports current support. The pre-contact
        // trajectory intentionally preserves its nonzero endpoint velocity.
        require(state.velocity != Vec3{}, "ballistic helper must not hide landing impulse");
        state.velocity = {};
        state.acceleration = {};
        state.support = outcome == Outcome::unknownLanding ? NavigationSupportState::unknown
                        : outcome == Outcome::unsupportedLanding
                            ? NavigationSupportState::unsupported
                            : NavigationSupportState::supported;
        if (outcome == Outcome::wrongLanding)
            state.position = pending.takeoff;
        require(engine.completeAction(*agent,
                                      pending.execution.id,
                                      pending.execution.request,
                                      NavigationActionStatus::succeeded),
                "host acknowledges its current landing");
        const auto landed = engine.update(*agent, state, tick);
        if (outcome != Outcome::arrival) {
            require(landed.state == NavigationEngineAgentState::failed,
                    "host success cannot bypass fresh support or the destination floor");
            return false;
        }
        require(!landed.movement.valid,
                "landing acknowledgement must not spend another movement tick");
        integrate(landed);
        require(!engine.pendingAction(*agent), "fresh supported landing must consume the action");
        require(!engine.completeAction(*agent,
                                       pending.execution.id,
                                       pending.execution.request,
                                       NavigationActionStatus::succeeded),
                "completed execution cannot be acknowledged twice");
        return true;
    }
    void compareControl(const NavigationEngineFrame& frame) const {
        const auto& actual = frame.movement;
        // The raw controller may mark its geometric endpoint while still braking.
        // Engine owns physical completion and masks that flag until the exported
        // velocity AND acceleration are zero. The actuation proposal stays equal.
        const bool admittedEnd = witnessCommand.reachedPathEnd
                                 && witnessCommand.desiredVelocity == Vec3{}
                                 && witnessCommand.desiredAcceleration == Vec3{};
        const bool same = actual.valid == witnessCommand.valid
                          && (!actual.valid
                              || (actual.desiredVelocity == witnessCommand.desiredVelocity
                                  && actual.desiredAcceleration == witnessCommand.desiredAcceleration
                                  && actual.desiredJerk == witnessCommand.desiredJerk
                                  && actual.target == witnessCommand.target
                                  && actual.reachedPathEnd == admittedEnd));
        if (!same)
            std::cerr << "control_mismatch frame=" << static_cast<int>(frame.state)
                      << " valid=" << actual.valid << '/' << witnessCommand.valid
                      << " velocity=" << (actual.desiredVelocity == witnessCommand.desiredVelocity)
                      << " acceleration=" << (actual.desiredAcceleration == witnessCommand.desiredAcceleration)
                      << " jerk=" << (actual.desiredJerk == witnessCommand.desiredJerk)
                      << " target=" << (actual.target == witnessCommand.target)
                      << " reached=" << actual.reachedPathEnd << '/' << witnessCommand.reachedPathEnd << '\n';
        require(same,
                "post-action Engine commands must match the isolated landing controller");
    }
    void finish() {
        for (std::size_t n = 0; n < 2048; ++n) {
            witnessCommand = witness->update(state, tick);
            const auto frame = engine.update(*agent, state, tick);
            compareControl(frame);
            integrate(frame);
            if (frame.state == NavigationEngineAgentState::succeeded) {
                require(distance(state.position, arrival) <= arrivalRadius
                            && state.velocity == Vec3{} && state.acceleration == Vec3{},
                        "Ground route must finish at rest after the observed action");
                return;
            }
        }
        throw std::runtime_error("generated Ground route never arrives after landing");
    }
    Scene scene;
    NavigationEngine engine;
    std::shared_ptr<GroundNavigationProvider> provider;
    std::optional<NavigationEngineAgentHandle> agent;
    MovementState state;
    Vec3 goal;
    Vec3 arrival;
    float arrivalRadius{};
    std::optional<MovementController> witness;
    MovementCommand witnessCommand;
};
void exercise(Outcome outcome, const Scene& scene) {
    const char* stage = "prepare";
    try {
        Journey journey{scene};
        stage = "approach";
        const auto pending = journey.approach();
        stage = "flight/landing";
        if (journey.fly(pending, outcome)) {
            stage = "finish";
            journey.finish();
        }
    } catch (...) {
        std::cerr << "stage=" << stage << " outcome=" << static_cast<int>(outcome)
                  << " scale=" << scene.scale << " offset=" << scene.offset
                  << " rotated=" << scene.rotated << " reverse=" << scene.reverse << '\n';
        throw;
    }
}
} // namespace

int main() {
    try {
        std::cerr << std::hexfloat;
        std::array<std::size_t, 5> counts{};
        for (const auto outcome : {Outcome::arrival,
                                   Outcome::unsupportedLanding,
                                   Outcome::unknownLanding,
                                   Outcome::wrongLanding,
                                   Outcome::cancelled})
            for (float scale : {.5F, 1.F, 2.F})
                for (float offset : {-32.F, 32.F})
                    for (bool rotated : {false, true})
                        for (bool reverse : {false, true}) {
                            exercise(outcome, {scale, offset, rotated, reverse});
                            ++counts[static_cast<std::size_t>(outcome)];
                        }
        std::cout << "generated_ground_jump_arrivals=" << counts[0]
                  << " unsupported_landing=" << counts[1] << " unknown_landing=" << counts[2]
                  << " wrong_landing=" << counts[3] << " cancelled=" << counts[4] << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
