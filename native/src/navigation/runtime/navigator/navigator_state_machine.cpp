#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/runtime/navigation_modifier_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_navigator.h>
#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/navigator/navigator_query_pipeline.h>
#include <beyond_the_stars/navigation/runtime/navigator/navigator_state_machine.h>
#include <beyond_the_stars/navigation/runtime/volume_registry.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::runtime_detail {

NavigatorStateMachine::NavigatorStateMachine(VolumeRegistry& registry,
                                             NavigationQueryScheduler& scheduler,
                                             NavigationAgentProfile agent,
                                             MovementControllerSettings controllerSettings,
                                             NavigationModifierSystem* modifiers)
    : queryPipeline_(registry, scheduler, modifiers),
      controller_(std::move(agent), std::move(controllerSettings)) {}

bool NavigatorStateMachine::valid() const noexcept {
    return queryPipeline_.valid() && controller_.valid();
}

std::optional<NavigationMoveRequestId> NavigatorStateMachine::moveTo(
    Vec3 currentPosition, Vec3 destination, NavigationMoveSettings settings) {
    const std::array<Vec3, 1> destinations{destination};
    return beginRequest(currentPosition, destinations, std::move(settings), false)
               ? std::optional<NavigationMoveRequestId>{requestId_}
               : std::nullopt;
}

std::optional<NavigationMoveRequestId> NavigatorStateMachine::moveThrough(
    Vec3 currentPosition, std::span<const Vec3> destinations, NavigationMoveSettings settings) {
    return beginRequest(currentPosition, destinations, std::move(settings), false)
               ? std::optional<NavigationMoveRequestId>{requestId_}
               : std::nullopt;
}

std::optional<NavigationMoveRequestId>
NavigatorStateMachine::track(Vec3 currentPosition, Vec3 target, NavigationMoveSettings settings) {
    const std::array<Vec3, 1> destinations{target};
    return beginRequest(currentPosition, destinations, std::move(settings), true)
               ? std::optional<NavigationMoveRequestId>{requestId_}
               : std::nullopt;
}

bool NavigatorStateMachine::beginRequest(Vec3 currentPosition,
                                         std::span<const Vec3> destinations,
                                         NavigationMoveSettings settings,
                                         bool tracking) {
    if (!valid() || !currentPosition.finite() || destinations.empty() || !settings.valid()
        || std::any_of(
            destinations.begin(), destinations.end(), [](Vec3 value) { return !value.finite(); })
        || nextRequestId_ == std::numeric_limits<NavigationMoveRequestId>::max())
        return false;

    static_cast<void>(cancel());
    events_.clear();
    if (!destinations_.reset(destinations))
        return false;
    settings_ = std::move(settings);
    tracking_ = tracking;
    targetDirty_ = false;
    partialPath_ = false;
    replanCount_ = 0;
    replanElapsed_ = 0.0F;
    requestId_ = nextRequestId_++;
    emit(NavigationMoveEventType::requested, PathStatus::invalidRequest);
    if (!submit(currentPosition, NavigationMoveEventType::requested)) {
        fail(PathStatus::invalidRequest, "navigation query could not be submitted");
        return false;
    }
    return true;
}

bool NavigatorStateMachine::submit(Vec3 currentPosition, NavigationMoveEventType eventType) {
    const Vec3* destination = destinations_.current();
    if (!destination)
        return false;
    if (query_.valid() && !query_.ready())
        static_cast<void>(query_.cancel());
    controller_.clear();

    NavigatorQueryParameters parameters;
    parameters.options = settings_.query;
    parameters.usage = settings_.usage;
    parameters.maximumInterVolumeGap = settings_.maximumInterVolumeGap;
    parameters.agentRadius = controller_.agent().radius;
    parameters.priority = settings_.queryPriority;
    parameters.maximumRuntime = settings_.maximumQueryRuntime;
    auto submission = queryPipeline_.submit(currentPosition, *destination, std::move(parameters));
    if (!submission)
        return false;

    query_ = std::move(submission->handle);
    snapshot_ = std::move(submission->snapshot);
    modifierRevision_ = submission->modifierRevision;
    state_ = NavigationMoveState::awaitingPath;
    if (eventType == NavigationMoveEventType::replanning) {
        emit(eventType, PathStatus::staleVolume, "navigation state changed");
    }
    return true;
}

bool NavigatorStateMachine::updateTrackedTarget(Vec3 target) {
    const Vec3* destination = destinations_.current();
    if (!tracking_ || !destination || !target.finite())
        return false;
    if (distance(target, *destination) >= settings_.trackedTargetRepathDistance) {
        static_cast<void>(destinations_.retarget(target));
        targetDirty_ = true;
    }
    return true;
}

bool NavigatorStateMachine::appendDestination(Vec3 destination) {
    if (!destination.finite() || requestId_ == 0 || tracking_
        || (state_ != NavigationMoveState::awaitingPath && state_ != NavigationMoveState::moving))
        return false;
    return destinations_.append(destination);
}

bool NavigatorStateMachine::setLookTarget(std::optional<Vec3> target) {
    if (target && !target->finite())
        return false;
    lookTarget_ = target;
    return true;
}

bool NavigatorStateMachine::cancel() {
    if (state_ == NavigationMoveState::idle || state_ == NavigationMoveState::succeeded
        || state_ == NavigationMoveState::failed || state_ == NavigationMoveState::cancelled)
        return false;
    static_cast<void>(query_.cancel());
    controller_.clear();
    state_ = NavigationMoveState::cancelled;
    emit(NavigationMoveEventType::cancelled, PathStatus::cancelled);
    return true;
}

bool NavigatorStateMachine::stop() {
    if (state_ == NavigationMoveState::idle)
        return false;
    static_cast<void>(query_.cancel());
    controller_.clear();
    destinations_.clear();
    state_ = NavigationMoveState::succeeded;
    emit(NavigationMoveEventType::completed, PathStatus::success, "movement stopped");
    return true;
}

void NavigatorStateMachine::reset() {
    static_cast<void>(cancel());
    controller_.clear();
    destinations_.clear();
    events_.clear();
    snapshot_.reset();
    query_ = {};
    lookTarget_.reset();
    state_ = NavigationMoveState::idle;
    requestId_ = 0;
    modifierRevision_ = 0;
    replanElapsed_ = 0.0F;
    replanCount_ = 0;
    tracking_ = false;
    targetDirty_ = false;
    partialPath_ = false;
}

void NavigatorStateMachine::updateAwaitingPath(const MovementState& movementState) {
    if (state_ != NavigationMoveState::awaitingPath)
        return;
    if (targetDirty_) {
        targetDirty_ = false;
        if (!submit(movementState.position, NavigationMoveEventType::replanning)) {
            fail(PathStatus::invalidRequest, "tracked target replan submission failed");
        }
        return;
    }
    if (!query_.ready())
        return;

    const auto result = query_.result();
    if (!result || !*result || !controller_.setPath(result->path)) {
        fail(result ? result->status : PathStatus::invalidRequest,
             result ? result->message : "asynchronous query returned no result");
        return;
    }
    partialPath_ = result->status == PathStatus::partial;
    state_ = NavigationMoveState::moving;
    emit(NavigationMoveEventType::pathReady, result->status);
}

void NavigatorStateMachine::updateHolding(const MovementState& movementState) {
    if (state_ != NavigationMoveState::holding || !tracking_)
        return;
    if (!targetDirty_
        && (destinations_.empty()
            || distance(movementState.position, *destinations_.current())
                   <= settings_.arrivalDistance))
        return;

    targetDirty_ = false;
    if (!submit(movementState.position, NavigationMoveEventType::replanning)) {
        fail(PathStatus::invalidRequest, "tracked target resume query failed");
    }
}

MovementCommand NavigatorStateMachine::updateMoving(const MovementState& movementState,
                                                    float deltaTime) {
    if (state_ != NavigationMoveState::moving)
        return {};

    replanElapsed_ += deltaTime;
    const bool destinationMoved = targetDirty_;
    const bool checkDue = replanElapsed_ >= settings_.replanCheckInterval;
    const bool modifiersChanged =
        checkDue && queryPipeline_.pathAffected(controller_.path(), modifierRevision_);
    const bool navigationChanged = checkDue && !queryPipeline_.snapshotCurrent(snapshot_);
    if (destinationMoved || modifiersChanged || navigationChanged) {
        targetDirty_ = false;
        replanElapsed_ = 0.0F;
        if (++replanCount_ > settings_.maximumReplans
            || !submit(movementState.position, NavigationMoveEventType::replanning)) {
            fail(PathStatus::budgetExceeded, "automatic replan budget exhausted");
        }
        return {};
    }

    auto movement = controller_.update(movementState, deltaTime);
    if (lookTarget_ && movement.valid) {
        const Vec3 look = (*lookTarget_ - movementState.position).normalized();
        if (look.lengthSquared() > 0.5F)
            movement.desiredForward = look;
    }

    const bool arrived =
        !destinations_.empty()
        && distance(movementState.position, *destinations_.current()) <= settings_.arrivalDistance;
    if (!arrived && !movement.reachedPathEnd)
        return movement;

    if (partialPath_ && !arrived) {
        if (++replanCount_ > settings_.maximumReplans
            || !submit(movementState.position, NavigationMoveEventType::replanning)) {
            fail(PathStatus::noPath, "partial path ended before destination");
        }
        return {};
    }

    emit(NavigationMoveEventType::destinationReached, PathStatus::success);
    if (!tracking_)
        static_cast<void>(destinations_.advance());
    if (tracking_) {
        controller_.clear();
        state_ = NavigationMoveState::holding;
    } else if (destinations_.empty()) {
        controller_.clear();
        state_ = NavigationMoveState::succeeded;
        emit(NavigationMoveEventType::completed, PathStatus::success);
    } else if (!submit(movementState.position, NavigationMoveEventType::requested)) {
        fail(PathStatus::invalidRequest, "next destination query could not be submitted");
    }
    return movement;
}

NavigationNavigatorOutput NavigatorStateMachine::output(MovementCommand movement) const {
    NavigationNavigatorOutput result;
    result.state = state_;
    result.request = requestId_;
    result.movement = std::move(movement);
    result.destination = destinations_.empty() ? Vec3{} : *destinations_.current();
    result.destinationsRemaining = destinations_.size();
    result.replanCount = replanCount_;
    return result;
}

NavigationNavigatorOutput NavigatorStateMachine::update(const MovementState& movementState,
                                                        float deltaTime) {
    if (!valid() || !movementState.valid() || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return output();

    updateAwaitingPath(movementState);
    updateHolding(movementState);
    return output(updateMoving(movementState, deltaTime));
}

void NavigatorStateMachine::fail(PathStatus status, std::string message) {
    controller_.clear();
    state_ = NavigationMoveState::failed;
    emit(NavigationMoveEventType::failed, status, std::move(message));
}

void NavigatorStateMachine::emit(NavigationMoveEventType type,
                                 PathStatus status,
                                 std::string message) {
    events_.push_back({type,
                       requestId_,
                       status,
                       destinations_.empty() ? Vec3{} : *destinations_.current(),
                       std::move(message)});
}

std::vector<NavigationMoveEvent> NavigatorStateMachine::drainEvents() {
    std::vector<NavigationMoveEvent> result;
    result.swap(events_);
    return result;
}

} // namespace beyond_the_stars::runtime_detail
