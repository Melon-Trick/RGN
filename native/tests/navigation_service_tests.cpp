#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <thread>
#include <utility>

#include "allocation_failure.h"

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    BoxProvider(beyond_the_stars::Aabb bounds, beyond_the_stars::NavDomain domain)
        : bounds_(bounds), domain_(domain) {}

    beyond_the_stars::NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return bounds_.valid();
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    beyond_the_stars::PathResult findPath(beyond_the_stars::Vec3 start,
                                          beyond_the_stars::Vec3 goal,
                                          const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (!bounds_.contains(start, 1.0e-4F) || !bounds_.contains(goal, 1.0e-4F))
            return {PathStatus::noPath, {}, "outside provider"};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::Aabb bounds_;
    beyond_the_stars::NavDomain domain_;
};

class CompletingAction final : public beyond_the_stars::INavigationActionHandler {
public:
    bool begin(const beyond_the_stars::NavigationActionContext&) noexcept override {
        begun_ = true;
        return true;
    }
    beyond_the_stars::NavigationActionStatus
    update(const beyond_the_stars::NavigationActionContext&, float) noexcept override {
        return begun_ ? beyond_the_stars::NavigationActionStatus::succeeded
                      : beyond_the_stars::NavigationActionStatus::failed;
    }
    void cancel(const beyond_the_stars::NavigationActionContext&) noexcept override {}

private:
    bool begun_{};
};

class CancellableProvider final : public beyond_the_stars::INavigationProvider {
public:
    beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    beyond_the_stars::Aabb bounds() const noexcept override {
        return {{-2.0F, -2.0F, -2.0F}, {2.0F, 2.0F, 2.0F}};
    }
    beyond_the_stars::PathResult
    findPath(beyond_the_stars::Vec3,
             beyond_the_stars::Vec3,
             const beyond_the_stars::QueryOptions& options) const override {
        entered_.store(true, std::memory_order_release);
        while (!options.execution.cancellationRequested())
            std::this_thread::yield();
        return {beyond_the_stars::PathStatus::cancelled, {}, "fixture query cancelled"};
    }

    [[nodiscard]] bool waitUntilEntered(std::chrono::milliseconds timeout) const {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        while (!entered_.load(std::memory_order_acquire)
               && std::chrono::steady_clock::now() < deadline)
            std::this_thread::yield();
        return entered_.load(std::memory_order_acquire);
    }

private:
    mutable std::atomic_bool entered_;
};

bool driveToTerminal(beyond_the_stars::NavigationService& service,
                     beyond_the_stars::NavigationAgentHandle agent,
                     beyond_the_stars::MovementState& movement) {
    using namespace beyond_the_stars;
    for (std::size_t iteration = 0; iteration < 32; ++iteration) {
        const NavigationServiceOutput output = service.update(agent, movement, 0.1F);
        if (output.state == NavigationServiceState::succeeded)
            return true;
        if (output.state == NavigationServiceState::failed
            || output.state == NavigationServiceState::cancelled)
            return false;
        if (output.movement.valid) {
            movement.position = output.movement.target;
            movement.velocity = {};
            movement.acceleration = {};
        }
    }
    return false;
}

bool actionMemoryAdmission() {
    using namespace beyond_the_stars;
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    NavigationService service({}, budget);
    const auto ground = service.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}, navigation_domains::ground));
    const auto volume = service.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{5, -2, -2}, {9, 2, 2}}, navigation_domains::volume));
    constexpr auto action = NavAction::fromName("test.budgeted-action");
    NavigationAgentProfile profile;
    static_cast<void>(profile.domains.allow(navigation_domains::volume));
    static_cast<void>(profile.actions.allow(action));
    const auto agent = service.registerAgent(profile);
    if (!ground || !volume || !agent)
        return false;
    NavDomainTransition transition;
    transition.fromProvider = *ground;
    transition.toProvider = *volume;
    transition.entry = {3.5F, 0, 0};
    transition.exit = {5.5F, 0, 0};
    transition.action = action;
    if (!service.addTransition(transition)
        || !service.registerActionHandler(action, NavigationActionRegistration::external())
        || !service.navigate(*agent, transition.entry, {8, 0, 0})
        || service.status(*agent).state != NavigationServiceState::followingPath)
        return false;
    auto occupied = budget->tryReserve(budget->maximum() - budget->used());
    if (!occupied)
        return false;
    MovementState position;
    position.position = transition.entry;
    const auto denied = service.update(*agent, position, 0.05F);
    bool ok = require(denied.state == NavigationServiceState::failed
                          && denied.pathStatus == PathStatus::budgetExceeded
                          && !service.pendingAction(*agent),
                      "full Engine budget must reject action start with an explicit memory status");
    occupied.reset();
    ok &=
        service.cancel(*agent) && service.navigate(*agent, transition.entry, {8, 0, 0}).has_value();
    const auto retried = service.update(*agent, position, 0.05F);
    ok &= require(retried.state == NavigationServiceState::executingTransition
                      && service.pendingAction(*agent).has_value(),
                  "refused action must return its capacity and allow retry after memory release");
    return service.cancel(*agent) && ok;
}

bool requestPreparationFailures() {
    using namespace beyond_the_stars;
    std::size_t failures = 0;
    bool ok = true;
    for (std::size_t ordinal = 0; ordinal < 12; ++ordinal) {
        NavigationService service;
        const auto provider = service.registerProvider(std::make_shared<BoxProvider>(
            Aabb{{-2, -2, -2}, {10, 2, 2}}, navigation_domains::ground));
        NavigationAgentProfile profile;
        static_cast<void>(profile.actions.allow(NavAction::fromName("test.preparation")));
        const auto agent = service.registerAgent(profile);
        if (!provider || !agent || !service.navigate(*agent, {}, {8, 0, 0}))
            return false;
        const auto before = service.status(*agent);
        std::optional<engine_detail::ServicePlanning::Work> work;
        bool threw = false;
        allocation_failure::arm(ordinal);
        try {
            work = engine_detail::ServicePlanning::begin(service, *agent, {}, {2, 0, 0}, {});
        } catch (const std::bad_alloc&) {
            threw = true;
        }
        const bool injected = allocation_failure::disarm();
        ok &= require(injected == threw, "preparation fault must be propagated before acceptance");
        if (!injected)
            continue;
        ++failures;
        const auto after = service.status(*agent);
        ok &= require(!work && after.request == before.request && after.destination.x == 8
                          && after.state == NavigationServiceState::followingPath
                          && service.update(*agent, {}, 0.05F).movement.valid,
                      "refused Service preparation must preserve the active request and motion");
    }
    std::cout << "Service preparation failures=" << failures << '\n';
    return require(ok && failures >= 3, "preparation sweep must exercise token, profile and flags");
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    ok &= requestPreparationFailures();
    ok &= actionMemoryAdmission();
    NavigationService service;
    const auto first = service.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}, navigation_domains::ground));
    const auto second = service.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}, navigation_domains::ground));
    NavigationAgentProfile groundProfile;
    groundProfile.maximumSpeed = 8.0F;
    const auto groundAgent = service.registerAgent(groundProfile);
    MovementState movement;
    movement.position = {-3.0F, 0.0F, 0.0F};
    ok &= require(service.valid() && first && second && groundAgent && service.providerCount() == 2
                      && service.agentCount() == 1
                      && service.navigate(*groundAgent, movement.position, {3.0F, 0.0F, 0.0F})
                      && driveToTerminal(service, *groundAgent, movement),
                  "service must own seamless provider routing and path following");

    constexpr NavAction takeOff = NavAction::fromName("test.take-off");
    const auto volume = service.registerProvider(std::make_shared<BoxProvider>(
        Aabb{{5.0F, -2.0F, -2.0F}, {9.0F, 2.0F, 2.0F}}, navigation_domains::volume));
    NavDomainTransition transition;
    if (second && volume) {
        transition.fromProvider = *second;
        transition.toProvider = *volume;
    }
    transition.entry = {3.5F, 0.0F, 0.0F};
    transition.exit = {5.5F, 0.0F, 0.0F};
    transition.action = takeOff;
    const auto transitionId = service.addTransition(transition);
    NavigationActionRegistration actionRegistration;
    actionRegistration.factory = [] { return std::make_unique<CompletingAction>(); };
    NavigationAgentProfile flyingProfile = groundProfile;
    static_cast<void>(flyingProfile.domains.allow(navigation_domains::volume));
    static_cast<void>(flyingProfile.actions.allow(takeOff));
    const auto flyingAgent = service.registerAgent(flyingProfile);
    movement.position = {-3.0F, 0.0F, 0.0F};
    ok &= require(volume && transitionId && flyingAgent
                      && service.registerActionHandler(takeOff, std::move(actionRegistration))
                      && service.navigate(*flyingAgent, movement.position, {8.0F, 0.0F, 0.0F})
                      && driveToTerminal(service, *flyingAgent, movement)
                      && service.status(*flyingAgent).state == NavigationServiceState::succeeded,
                  "service must pause for semantic actions and resume in the next domain");

    const auto interruptedAgent = service.registerAgent(flyingProfile);
    const auto expiredAgent = service.registerAgent(flyingProfile);
    movement.position = {-3.0F, 0.0F, 0.0F};
    ok &= require(
        expiredAgent && service.unregisterActionHandler(takeOff)
            && service.registerActionHandler(takeOff,
                                             NavigationActionRegistration::external(1, 0.25F))
            && service.navigate(*expiredAgent, movement.position, {8.0F, 0.0F, 0.0F})
            && !driveToTerminal(service, *expiredAgent, movement)
            && service.status(*expiredAgent).state == NavigationServiceState::failed
            && service.status(*expiredAgent).pathStatus == PathStatus::timedOut
            && service.status(*expiredAgent).message == "semantic transition execution timed out"
            && !service.pendingAction(*expiredAgent),
        "an expired external action must release execution and retain its timeout diagnosis");
    movement.position = {-3.0F, 0.0F, 0.0F};
    ok &= require(interruptedAgent
                      && service.navigate(*interruptedAgent, movement.position, {8.0F, 0.0F, 0.0F})
                      && service.unregisterProvider(*volume)
                      && service.status(*interruptedAgent).state == NavigationServiceState::failed
                      && service.status(*interruptedAgent).pathStatus == PathStatus::staleVolume
                      && service.status(*flyingAgent).state == NavigationServiceState::succeeded,
                  "provider removal must fail active routes without rewriting terminal agents");

    const NavigationAgentHandle stale = *groundAgent;
    ok &= require(service.unregisterAgent(stale) && !service.unregisterAgent(stale)
                      && service.status(stale).state == NavigationServiceState::failed,
                  "service agent handles must reject stale slots");
    ok &= require(!service.diagnostics().empty(),
                  "service must centralize route lifecycle diagnostics");

    NavigationService cancellableService;
    auto cancellableProvider = std::make_shared<CancellableProvider>();
    const auto cancellableProviderId = cancellableService.registerProvider(cancellableProvider);
    const auto cancellableAgent = cancellableService.registerAgent(groundProfile);
    std::optional<NavigationMoveRequestId> cancelledRequest;
    std::thread planning([&] {
        cancelledRequest =
            cancellableService.navigate(*cancellableAgent, {-1.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F});
    });
    const bool entered = cancellableProvider->waitUntilEntered(std::chrono::seconds{2});
    const bool cancellationAccepted = entered && cancellableService.cancel(*cancellableAgent);
    planning.join();
    const NavigationServiceOutput cancelled = cancellableService.status(*cancellableAgent);
    ok &= require(cancellableProviderId && cancellableAgent && entered && cancellationAccepted
                      && cancelledRequest && cancelled.state == NavigationServiceState::cancelled
                      && cancelled.pathStatus == PathStatus::cancelled,
                  "service cancellation must stop a plan already executing on another thread");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
