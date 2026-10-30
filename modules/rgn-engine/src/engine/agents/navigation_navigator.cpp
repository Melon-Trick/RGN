#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/agents/navigator_state_machine.h>
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn {

bool NavigationMoveSettings::valid() const noexcept {
    return usage.valid() && std::isfinite(maximumInterVolumeGap) && maximumInterVolumeGap >= 0.0F
           && std::isfinite(arrivalDistance) && arrivalDistance >= 0.0F
           && std::isfinite(trackedTargetRepathDistance) && trackedTargetRepathDistance >= 0.0F
           && std::isfinite(replanCheckInterval) && replanCheckInterval > 0.0F && maximumReplans > 0
           && maximumQueryRuntime.count() >= 0;
}

struct NavigationNavigator::Implementation {
    Implementation(VolumeRegistry& registry,
                   NavigationQueryScheduler& scheduler,
                   NavigationAgentProfile agent,
                   const MovementControllerSettings& controllerSettings,
                   NavigationModifierSystem* modifiers)
        : stateMachine_(registry, scheduler, std::move(agent), controllerSettings, modifiers) {}

    runtime_detail::NavigatorStateMachine stateMachine_;
};

// Preserve the public by-value ABI and its owned construction snapshot. Private hops borrow.
NavigationNavigator::NavigationNavigator(VolumeRegistry& registry,
                                         NavigationQueryScheduler& scheduler,
                                         NavigationAgentProfile agent,
                                         // NOLINTNEXTLINE(performance-unnecessary-value-param)
                                         MovementControllerSettings controllerSettings,
                                         NavigationModifierSystem* modifiers)
    : implementation_(std::make_unique<Implementation>(
          registry, scheduler, std::move(agent), controllerSettings, modifiers)) {}

NavigationNavigator::~NavigationNavigator() = default;
NavigationNavigator::NavigationNavigator(NavigationNavigator&&) noexcept = default;
NavigationNavigator& NavigationNavigator::operator=(NavigationNavigator&&) noexcept = default;

bool NavigationNavigator::valid() const noexcept {
    return implementation_ && implementation_->stateMachine_.valid();
}

std::optional<NavigationMoveRequestId> NavigationNavigator::moveTo(
    Vec3 currentPosition, Vec3 destination, NavigationMoveSettings settings) {
    return implementation_ ? implementation_->stateMachine_.moveTo(
                                 currentPosition, destination, std::move(settings))
                           : std::nullopt;
}

std::optional<NavigationMoveRequestId> NavigationNavigator::moveThrough(
    Vec3 currentPosition, std::span<const Vec3> destinations, NavigationMoveSettings settings) {
    return implementation_ ? implementation_->stateMachine_.moveThrough(
                                 currentPosition, destinations, std::move(settings))
                           : std::nullopt;
}

std::optional<NavigationMoveRequestId>
NavigationNavigator::track(Vec3 currentPosition, Vec3 target, NavigationMoveSettings settings) {
    return implementation_
               ? implementation_->stateMachine_.track(currentPosition, target, std::move(settings))
               : std::nullopt;
}

bool NavigationNavigator::updateTrackedTarget(Vec3 target) {
    return implementation_ && implementation_->stateMachine_.updateTrackedTarget(target);
}

bool NavigationNavigator::appendDestination(Vec3 destination) {
    return implementation_ && implementation_->stateMachine_.appendDestination(destination);
}

bool NavigationNavigator::setLookTarget(std::optional<Vec3> target) {
    return implementation_ && implementation_->stateMachine_.setLookTarget(target);
}

bool NavigationNavigator::stop() {
    return implementation_ && implementation_->stateMachine_.stop();
}

bool NavigationNavigator::cancel() {
    return implementation_ && implementation_->stateMachine_.cancel();
}

void NavigationNavigator::reset() {
    if (implementation_)
        implementation_->stateMachine_.reset();
}

NavigationNavigatorOutput NavigationNavigator::update(const MovementState& state, float deltaTime) {
    return implementation_ ? implementation_->stateMachine_.update(state, deltaTime)
                           : NavigationNavigatorOutput{};
}

NavigationMoveState NavigationNavigator::state() const noexcept {
    return implementation_ ? implementation_->stateMachine_.state() : NavigationMoveState::idle;
}

NavigationMoveRequestId NavigationNavigator::requestId() const noexcept {
    return implementation_ ? implementation_->stateMachine_.requestId() : 0;
}

std::vector<NavigationMoveEvent> NavigationNavigator::drainEvents() {
    return implementation_ ? implementation_->stateMachine_.drainEvents()
                           : std::vector<NavigationMoveEvent>{};
}

} // namespace rgn
