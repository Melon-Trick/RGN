#pragma once

#include <rgn/engine/configuration/navigation_agent_setup.h>
#include <rgn/engine/configuration/navigation_link_setup.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/planning/core/i_navigation_provider.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

namespace rgn_test::action_composition {
using namespace rgn;
inline constexpr float timeStep = .03125F;
inline constexpr auto firstAction = NavAction::fromName("test.composition.first");
inline constexpr auto secondAction = NavAction::fromName("test.composition.second");
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
// Deliberately simple provider geometry. This fixture certifies lifecycle and
// identity composition, not a contact simulation or a retained body corridor.
class BoxProvider final : public INavigationProvider {
public:
    BoxProvider(Aabb box, NavDomain domain) : box_(box), domain_(domain) {}
    NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return box_.valid();
    }
    Aabb bounds() const noexcept override {
        return box_;
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        if (!box_.contains(start) || !box_.contains(goal))
            return {PathStatus::noPath, {}, "outside fixture provider"};
        Path path;
        path.points = {{start}, {goal}};
        path.length = path.cost = (goal - start).length();
        return {PathStatus::success, std::move(path), {}};
    }

private:
    Aabb box_;
    NavDomain domain_;
};
struct ServicePort {
    using Region = NavProviderId;
    NavigationService owner;
    NavigationAgentHandle agent;
    Region region(std::shared_ptr<const INavigationProvider> provider) {
        const auto id = owner.registerProvider(std::move(provider));
        require(id.has_value(), "service region");
        return *id;
    }
    void link(Region from, Region to, Vec3 entry, Vec3 exit, NavAction action) {
        NavDomainTransition edge;
        edge.fromProvider = from;
        edge.toProvider = to;
        edge.entry = entry;
        edge.exit = exit;
        edge.action = action;
        edge.bidirectional = true;
        require(owner.addTransition(std::move(edge)).has_value(), "service link");
    }
    void configure(const NavigationAgentSettings& settings) {
        for (auto action : {firstAction, secondAction})
            require(owner.registerActionHandler(
                        action, NavigationActionRegistration::external(1, 10, true)),
                    "service handler");
        const auto id = owner.registerAgent(settings.profile(), settings.tracking);
        require(id.has_value(), "service actor");
        agent = *id;
    }
    NavigationMoveRequestId start(Vec3 source, Vec3 goal) {
        return owner.navigate(agent, source, goal).value_or(0);
    }
    auto status() const {
        return owner.status(agent);
    }
    auto pending() const {
        return owner.pendingAction(agent);
    }
    auto update(const MovementState& state) {
        return owner.update(agent, state, timeStep);
    }
    auto action(const NavigationPendingAction& pending,
                const MovementState& old,
                const MovementState& proposed) {
        return owner.updateAction(
            agent, pending.execution.id, pending.execution.request, old, proposed, timeStep);
    }
    bool acknowledge(const NavigationPendingAction& pending) {
        return owner.completeAction(agent,
                                    pending.execution.id,
                                    pending.execution.request,
                                    NavigationActionStatus::succeeded);
    }
    bool cancel() {
        return owner.cancel(agent);
    }
    bool arrived() const {
        return status().state == NavigationServiceState::succeeded;
    }
    bool failed() const {
        return status().state == NavigationServiceState::failed;
    }
    bool cancelled() const {
        return status().state == NavigationServiceState::cancelled;
    }
};
struct EnginePort {
    using Region = NavigationRegionHandle;
    NavigationEngine owner;
    NavigationEngineAgentHandle agent;
    Region region(std::shared_ptr<const INavigationProvider> provider) {
        const auto result = owner.registerProvider(std::move(provider));
        require(static_cast<bool>(result), "engine region");
        return result.region;
    }
    void link(Region from, Region to, Vec3 entry, Vec3 exit, NavAction action) {
        require(owner
                    .connect(from,
                             to,
                             [&](auto& value) {
                                 value.at(entry, exit).action(action).bidirectional(true);
                             })
                    .has_value(),
                "engine link");
    }
    void configure(const NavigationAgentSettings& settings) {
        for (auto action : {firstAction, secondAction})
            require(owner.registerTraversalAction(
                        action, NavigationActionRegistration::external(1, 10, true)),
                    "engine handler");
        const auto id = owner.agent([&](auto& value) { value.settings(settings); });
        require(id.has_value(), "engine actor");
        agent = *id;
    }
    NavigationMoveRequestId start(Vec3 source, Vec3 goal) {
        return owner.navigate(agent, source, goal).request;
    }
    auto status() const {
        return owner.status(agent);
    }
    auto pending() const {
        return owner.pendingAction(agent);
    }
    auto update(const MovementState& state) {
        return owner.update(agent, state, timeStep);
    }
    auto action(const NavigationPendingAction& pending,
                const MovementState& old,
                const MovementState& proposed) {
        return owner.updateAction(
            agent, pending.execution.id, pending.execution.request, old, proposed, timeStep);
    }
    bool acknowledge(const NavigationPendingAction& pending) {
        return owner.completeAction(agent,
                                    pending.execution.id,
                                    pending.execution.request,
                                    NavigationActionStatus::succeeded);
    }
    bool cancel() {
        return owner.cancel(agent);
    }
    bool arrived() const {
        return status().state == NavigationEngineAgentState::succeeded;
    }
    bool failed() const {
        return status().state == NavigationEngineAgentState::failed;
    }
    bool cancelled() const {
        return status().state == NavigationEngineAgentState::cancelled;
    }
};
struct Space {
    float scale;
    bool rotated;
    Vec3 point(float x, float y = 0, float z = 0) const {
        return rotated ? Vec3{(8 - y) * scale, (-4 + x) * scale, (2 + z) * scale}
                       : Vec3{(8 + x) * scale, (-4 + y) * scale, (2 + z) * scale};
    }
    Aabb box(float from, float to) const {
        const auto a = point(from, -2, -2), b = point(to, 2, 2);
        return {{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
    }
};
template <class Port>
struct Journey {
    Port port;
    Space space;
    MovementState observed;
    Vec3 goal;
    NavigationMoveRequestId request{};
    std::optional<NavigationPendingAction> host;
    Vec3 takeoff;
    int phase{};
    std::array<NavAction, 8> completed{};
    std::size_t count{};
    Journey(float scale, bool rotated, bool reverse, bool zero)
        : space{scale, rotated}, goal(space.point(reverse ? 1 : 11)) {
        const auto a =
            port.region(std::make_shared<BoxProvider>(space.box(0, 4), navigation_domains::ground));
        const auto b =
            port.region(std::make_shared<BoxProvider>(space.box(4, 8), navigation_domains::volume));
        const auto c = port.region(
            std::make_shared<BoxProvider>(space.box(8, 12), navigation_domains::surface));
        port.link(a, b, space.point(zero ? 4 : 3), space.point(zero ? 4 : 5), firstAction);
        port.link(b, c, space.point(7), space.point(9), secondAction);
        NavigationAgentSettings settings;
        settings.body = {.1F * scale, .2F * scale};
        settings.motion.maximumSpeed = 2 * scale;
        settings.motion.maximumAcceleration = 16 * scale;
        settings.motion.maximumDeceleration = 16 * scale;
        settings.motion.maximumJerk = 256 * scale;
        settings.tracking.waypointTolerance = .025F * scale;
        settings.tracking.arrivalTolerance = .05F * scale;
        for (auto domain :
             {navigation_domains::ground, navigation_domains::volume, navigation_domains::surface})
            static_cast<void>(settings.domains.allow(domain));
        for (auto action : {firstAction, secondAction})
            static_cast<void>(settings.actions.allow(action));
        port.configure(settings);
        observed.position = space.point(reverse ? 11 : 1);
        observed.support = NavigationSupportState::supported;
        begin();
    }
    // Registration and the initial observation must exist before requesting a route.
    void begin() {
        request = port.start(observed.position, goal);
        require(request != 0 && !port.failed(), "composed request accepted");
    }
    bool tick() {
        require(!port.failed(), "composed journey must not fail");
        if (const auto pending = port.pending()) {
            if (!host) {
                host = pending;
                phase = 0;
                takeoff = observed.position;
            }
            require(host->execution.id == pending->execution.id
                        && host->execution.request == request,
                    "one retained external authority");
            auto next = observed;
            if (phase == 64) {
                require(port.acknowledge(*pending), "matching host acknowledgement");
                require(count < completed.size(), "bounded fixture action count");
                completed[count++] = pending->execution.traversal.action;
                require(port.action(*pending, observed, next).movement.valid,
                        "landing acknowledgement frame");
                host.reset();
            } else {
                ++phase;
                // Zero-displacement transitions still execute and consume host time.
                const bool stationary = pending->takeoff == pending->landing;
                // Independent C2 host oracle: quintic interpolation over two
                // seconds, with zero analytic velocity/acceleration at both ends.
                // This is an observed kinematic trajectory, not contact simulation.
                const float u = static_cast<float>(phase) / 64;
                const float duration = 64 * timeStep;
                const auto delta = stationary ? Vec3{} : pending->landing - takeoff;
                next.position = takeoff + delta * (u * u * u * (10 + u * (-15 + 6 * u)));
                next.velocity = delta * (30 * u * u * (1 - u) * (1 - u) / duration);
                next.acceleration =
                    delta * (60 * u * (1 - u) * (1 - 2 * u) / (duration * duration));
                next.support = phase == 64 ? NavigationSupportState::supported
                                           : NavigationSupportState::unsupported;
                require(port.action(*pending, observed, next).movement.valid,
                        "host proposal admitted");
                observed = next;
            }
        } else {
            const auto frame = port.update(observed);
            if (port.failed())
                std::cerr << "observed=" << observed.position.x << ',' << observed.position.y << ','
                          << observed.position.z << " v=" << observed.velocity.x << ','
                          << observed.velocity.y << " a=" << observed.acceleration.x << ','
                          << observed.acceleration.y << " segment=" << frame.segmentIndex
                          << " actions=" << count << '\n';
            require(!port.failed(), frame.message.c_str());
            if (frame.movement.valid) {
                const auto velocity = frame.movement.desiredVelocity;
                observed.position += velocity * timeStep;
                observed.acceleration = (velocity - observed.velocity) / timeStep;
                observed.velocity = velocity;
            }
        }
        return port.arrived();
    }
    void finish() {
        for (int i = 0; i < 4096 && !port.arrived(); ++i)
            static_cast<void>(tick());
        require(port.arrived() && (observed.position - goal).length() <= .1F * space.scale,
                "composed journey arrives");
        require(observed.velocity == Vec3{} && observed.acceleration == Vec3{},
                "composed journey arrives with a complete resting observation");
    }
    void reachAction(int ticks) {
        for (int i = 0; i < 4096; ++i) {
            const auto current = port.pending();
            if (current && (!host ? 0 : phase) == ticks)
                return;
            static_cast<void>(tick());
        }
        require(false, "expected an engaged action");
    }
};
template <class Port>
inline void staleAuthority(Journey<Port>& journey, const NavigationPendingAction& old) {
    const auto before = journey.port.status();
    require(!journey.port.acknowledge(old), "retired action acknowledgement is refused");
    const auto refused = journey.port.action(old, journey.observed, journey.observed);
    const auto after = journey.port.status();
    require(!refused.movement.valid && after.request == before.request
                && after.state == before.state && after.pathStatus == before.pathStatus
                && after.segmentIndex == before.segmentIndex,
            "retired action cannot advance or overwrite the current authority");
}
enum class Interruption {
    invalidRequest,
    cancel,
    replace,
    acceptedFailure
};
template <class Port>
inline void interruptCase(float scale, bool reverse, bool zero, Interruption kind, int phase) {
    Journey<Port> journey(scale, reverse, reverse, zero);
    journey.reachAction(phase);
    const auto old = *journey.port.pending();
    const auto prior = journey.request;
    if (kind == Interruption::invalidRequest) {
        const auto elapsed = old.execution.elapsedSeconds;
        require(journey.port.start(journey.observed.position,
                                   {std::numeric_limits<float>::quiet_NaN(), 0, 0})
                    == 0,
                "pre-acceptance invalid request is rejected");
        const auto current = journey.port.pending();
        require(current && current->execution.id == old.execution.id
                    && current->execution.request == prior
                    && current->execution.elapsedSeconds == elapsed
                    && journey.port.status().request == prior,
                "rejected request preserves action, request and clock");
        journey.finish();
        require(journey.count == 2, "rejection preserves the original two-action journey");
        return;
    }
    if (kind == Interruption::cancel) {
        require(journey.port.cancel() && journey.port.cancelled(),
                "explicit cancellation is terminal");
        const auto stopped = journey.port.update(journey.observed);
        require(!stopped.movement.valid && journey.port.cancelled(),
                "cancellation cannot invent a stop proposal or an implicit retry");
    } else {
        journey.goal = kind == Interruption::replace ? journey.space.point(reverse ? 11 : 1)
                                                     : journey.space.point(100, 100);
        journey.request = journey.port.start(journey.observed.position, journey.goal);
        require(journey.request != 0 && journey.request != prior,
                "accepted request has a fresh identity");
        if (kind == Interruption::acceptedFailure) {
            require(journey.port.failed() && journey.port.status().pathStatus == PathStatus::noPath,
                    "accepted unreachable goal remains a typed terminal failure");
            require(!journey.port.update(journey.observed).movement.valid,
                    "accepted failure has no movement proposal");
        }
    }
    staleAuthority(journey, old);
    if (kind != Interruption::replace) {
        journey.goal = journey.space.point(reverse ? 1 : 11);
        const auto previous = journey.port.status().request;
        journey.request = journey.port.start(journey.observed.position, journey.goal);
        require(journey.request != 0 && journey.request != previous,
                "recovery requires an explicit fresh request");
        staleAuthority(journey, old);
    }
    journey.host.reset();
    journey.finish();
}
template <class Port>
inline void interruptions() {
    std::size_t refused{}, cancelled{}, replaced{}, failed{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            for (bool zero : {false, true}) {
                interruptCase<Port>(scale, reverse, zero, Interruption::invalidRequest, 32);
                ++refused;
                interruptCase<Port>(scale, reverse, zero, Interruption::replace, 32);
                ++replaced;
                interruptCase<Port>(scale, reverse, zero, Interruption::acceptedFailure, 32);
                ++failed;
                for (int phase : {0, 32, 64}) {
                    interruptCase<Port>(scale, reverse, zero, Interruption::cancel, phase);
                    ++cancelled;
                }
            }
    std::cout << "composition_rejected_requests=" << refused << " replacements=" << replaced
              << " accepted_failures_recovered=" << failed
              << " cancellations_recovered=" << cancelled << '\n';
}
template <class Port>
inline void baseline() {
    std::size_t journeys{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool rotated : {false, true})
            for (bool reverse : {false, true})
                for (bool zero : {false, true}) {
                    std::cout << "composition_case scale=" << scale << " rotated=" << rotated
                              << " reverse=" << reverse << " zero=" << zero << '\n';
                    Journey<Port> journey(scale, rotated, reverse, zero);
                    journey.finish();
                    require(journey.count == 2
                                && journey.completed[0] == (reverse ? secondAction : firstAction)
                                && journey.completed[1] == (reverse ? firstAction : secondAction),
                            "two actions execute in route order");
                    ++journeys;
                }
    std::cout << "composition_journeys=" << journeys << " acknowledged=" << 2 * journeys << '\n';
}
template <class Port>
inline void run() {
    baseline<Port>();
    interruptions<Port>();
}
inline void run() {
    std::cout << "composition_port=service\n";
    run<ServicePort>();
    std::cout << "composition_port=engine\n";
    run<EnginePort>();
}
} // namespace rgn_test::action_composition
