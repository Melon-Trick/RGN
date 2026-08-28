#include <BeyondTheStars/Navigation/Runtime/NavigationNavigator.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

namespace beyond_the_stars {

bool NavigationMoveSettings::valid() const noexcept {
    return usage.valid() && std::isfinite(maximumInterVolumeGap) &&
           maximumInterVolumeGap >= 0.0F && std::isfinite(arrivalDistance) &&
           arrivalDistance >= 0.0F &&
           std::isfinite(trackedTargetRepathDistance) &&
           trackedTargetRepathDistance >= 0.0F &&
           std::isfinite(replanCheckInterval) && replanCheckInterval > 0.0F &&
           maximumReplans > 0 && maximumQueryRuntime.count() >= 0;
}

NavigationNavigator::NavigationNavigator(
    VolumeRegistry& registry, NavigationQueryScheduler& scheduler,
    NavigationAgentProfile agent,
    MovementControllerSettings controllerSettings,
    NavigationModifierSystem* modifiers)
    : registry_(&registry), scheduler_(&scheduler), modifiers_(modifiers),
      controller_(agent, controllerSettings) {}

bool NavigationNavigator::valid() const noexcept {
    return registry_ && scheduler_ && scheduler_->valid() && controller_.valid();
}

std::optional<NavigationMoveRequestId> NavigationNavigator::moveTo(
    Vec3 currentPosition, Vec3 destination, NavigationMoveSettings settings) {
    const std::array<Vec3, 1> destinations{destination};
    return beginRequest(currentPosition, destinations, std::move(settings), false)
               ? std::optional<NavigationMoveRequestId>{requestId_}
               : std::nullopt;
}

std::optional<NavigationMoveRequestId> NavigationNavigator::moveThrough(
    Vec3 currentPosition, std::span<const Vec3> destinations,
    NavigationMoveSettings settings) {
    return beginRequest(currentPosition, destinations, std::move(settings), false)
               ? std::optional<NavigationMoveRequestId>{requestId_}
               : std::nullopt;
}

std::optional<NavigationMoveRequestId> NavigationNavigator::track(
    Vec3 currentPosition, Vec3 target, NavigationMoveSettings settings) {
    const std::array<Vec3, 1> destinations{target};
    return beginRequest(currentPosition, destinations, std::move(settings), true)
               ? std::optional<NavigationMoveRequestId>{requestId_}
               : std::nullopt;
}

bool NavigationNavigator::beginRequest(
    Vec3 currentPosition, std::span<const Vec3> destinations,
    NavigationMoveSettings settings, bool tracking) {
    if (!valid() || !currentPosition.finite() || destinations.empty() ||
        !settings.valid() ||
        std::any_of(destinations.begin(), destinations.end(),
                    [](Vec3 value) { return !value.finite(); }) ||
        nextRequestId_ == std::numeric_limits<NavigationMoveRequestId>::max())
        return false;
    static_cast<void>(cancel());
    events_.clear();
    destinations_.assign(destinations.begin(), destinations.end());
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

bool NavigationNavigator::submit(
    Vec3 currentPosition, NavigationMoveEventType eventType) {
    if (destinations_.empty()) return false;
    if (query_.valid() && !query_.ready()) static_cast<void>(query_.cancel());
    controller_.clear();
    snapshot_ = registry_->captureSnapshot();
    if (!snapshot_ || snapshot_->volumeCount() == 0) return false;
    QueryOptions options = settings_.query;
    options.traversal.agentRadius = std::max(options.traversal.agentRadius, controller_.agent().radius);
    modifierSnapshot_.reset();
    if (modifiers_) {
        modifierSnapshot_ = modifiers_->snapshot();
        modifierRevision_ = modifierSnapshot_->revision();
        auto modifierFilter = std::make_shared<NavigationModifierQueryFilter>(
            modifierSnapshot_, settings_.usage);
        if (!modifierFilter->valid()) return false;
        if (options.policies.queryFilter)
            options.policies.queryFilter = std::make_shared<NavigationCompositeQueryFilter>(
                std::vector<std::shared_ptr<const NavigationQueryFilter>>{
                    options.policies.queryFilter, std::move(modifierFilter)});
        else
            options.policies.queryFilter = std::move(modifierFilter);
    }
    AsyncNavigationQuery query;
    query.snapshot = snapshot_;
    query.start = currentPosition;
    query.goal = destinations_.front();
    query.options = std::move(options);
    query.maximumInterVolumeGap = settings_.maximumInterVolumeGap;
    query.priority = settings_.queryPriority;
    query.maximumRuntime = settings_.maximumQueryRuntime;
    query_ = scheduler_->submit(std::move(query));
    if (!query_.valid()) return false;
    state_ = NavigationMoveState::awaitingPath;
    if (eventType == NavigationMoveEventType::replanning)
        emit(eventType, PathStatus::staleVolume, "navigation state changed");
    return true;
}

bool NavigationNavigator::updateTrackedTarget(Vec3 target) {
    if (!tracking_ || destinations_.empty() || !target.finite()) return false;
    if (distance(target, destinations_.front()) >=
        settings_.trackedTargetRepathDistance) {
        destinations_.front() = target;
        targetDirty_ = true;
    }
    return true;
}

bool NavigationNavigator::appendDestination(Vec3 destination) {
    if (!destination.finite() || requestId_ == 0 ||
        tracking_ || (state_ != NavigationMoveState::awaitingPath &&
                      state_ != NavigationMoveState::moving))
        return false;
    destinations_.push_back(destination);
    return true;
}

bool NavigationNavigator::setLookTarget(std::optional<Vec3> target) {
    if (target && !target->finite()) return false;
    lookTarget_ = target;
    return true;
}

bool NavigationNavigator::cancel() {
    if (state_ == NavigationMoveState::idle ||
        state_ == NavigationMoveState::succeeded ||
        state_ == NavigationMoveState::failed ||
        state_ == NavigationMoveState::cancelled)
        return false;
    static_cast<void>(query_.cancel());
    controller_.clear();
    state_ = NavigationMoveState::cancelled;
    emit(NavigationMoveEventType::cancelled, PathStatus::cancelled);
    return true;
}

bool NavigationNavigator::stop() {
    if (state_ == NavigationMoveState::idle) return false;
    static_cast<void>(query_.cancel());
    controller_.clear();
    destinations_.clear();
    state_ = NavigationMoveState::succeeded;
    emit(NavigationMoveEventType::completed, PathStatus::success,
         "movement stopped");
    return true;
}

void NavigationNavigator::reset() {
    static_cast<void>(cancel());
    controller_.clear();
    destinations_.clear();
    events_.clear();
    snapshot_.reset();
    modifierSnapshot_.reset();
    query_ = {};
    state_ = NavigationMoveState::idle;
    requestId_ = 0;
    tracking_ = false;
    targetDirty_ = false;
    replanCount_ = 0;
}

NavigationNavigatorOutput NavigationNavigator::update(
    const MovementState& movementState, float deltaTime) {
    NavigationNavigatorOutput output;
    output.state = state_;
    output.request = requestId_;
    output.destination = destinations_.empty() ? Vec3{} : destinations_.front();
    output.destinationsRemaining = destinations_.size();
    output.replanCount = replanCount_;
    if (!valid() || !movementState.valid() || !std::isfinite(deltaTime) ||
        deltaTime <= 0.0F)
        return output;

    if (state_ == NavigationMoveState::awaitingPath) {
        if (targetDirty_) {
            targetDirty_ = false;
            if (!submit(movementState.position, NavigationMoveEventType::replanning))
                fail(PathStatus::invalidRequest, "tracked target replan submission failed");
        } else if (query_.ready()) {
            const auto result = query_.result();
            if (!result || !*result || !controller_.setPath(result->path)) {
                fail(result ? result->status : PathStatus::invalidRequest,
                     result ? result->message : "asynchronous query returned no result");
            } else {
                partialPath_ = result->status == PathStatus::partial;
                state_ = NavigationMoveState::moving;
                emit(NavigationMoveEventType::pathReady, result->status);
            }
        }
    }


    if (state_ == NavigationMoveState::holding && tracking_) {
        if (targetDirty_ || (!destinations_.empty() &&
            distance(movementState.position, destinations_.front()) >
                settings_.arrivalDistance)) {
            targetDirty_ = false;
            if (!submit(movementState.position,
                        NavigationMoveEventType::replanning))
                fail(PathStatus::invalidRequest,
                     "tracked target resume query failed");
        }
    }

    if (state_ == NavigationMoveState::moving) {
        replanElapsed_ += deltaTime;
        const bool destinationMoved = targetDirty_;
        const bool checkDue = replanElapsed_ >= settings_.replanCheckInterval;
        const bool modifiersChanged = checkDue && modifiers_ &&
            modifiers_->pathAffected(controller_.path(), modifierRevision_);
        const bool navigationChanged = checkDue && !snapshotCurrent();
        if (destinationMoved || modifiersChanged || navigationChanged) {
            targetDirty_ = false;
            replanElapsed_ = 0.0F;
            if (++replanCount_ > settings_.maximumReplans ||
                !submit(movementState.position,
                        NavigationMoveEventType::replanning))
                fail(PathStatus::budgetExceeded,
                     "automatic replan budget exhausted");
        } else {
            output.movement = controller_.update(movementState, deltaTime);
            if (lookTarget_ && output.movement.valid) {
                const Vec3 look = (*lookTarget_ - movementState.position).normalized();
                if (look.lengthSquared() > 0.5F)
                    output.movement.desiredForward = look;
            }
            const bool arrived = !destinations_.empty() &&
                distance(movementState.position, destinations_.front()) <=
                    settings_.arrivalDistance;
            if (arrived || output.movement.reachedPathEnd) {
                if (partialPath_ && !arrived) {
                    if (++replanCount_ > settings_.maximumReplans ||
                        !submit(movementState.position,
                                NavigationMoveEventType::replanning))
                        fail(PathStatus::noPath,
                             "partial path ended before destination");
                } else {
                    emit(NavigationMoveEventType::destinationReached,
                         PathStatus::success);
                    if (!tracking_) destinations_.pop_front();
                    if (tracking_) {
                        controller_.clear();
                        state_ = NavigationMoveState::holding;
                    } else if (destinations_.empty()) {
                        controller_.clear();
                        state_ = NavigationMoveState::succeeded;
                        emit(NavigationMoveEventType::completed,
                             PathStatus::success);
                    } else if (!submit(movementState.position,
                                       NavigationMoveEventType::requested)) {
                        fail(PathStatus::invalidRequest,
                             "next destination query could not be submitted");
                    }
                }
            }
        }
    }

    output.state = state_;
    output.destination = destinations_.empty() ? Vec3{} : destinations_.front();
    output.destinationsRemaining = destinations_.size();
    output.replanCount = replanCount_;
    return output;
}

bool NavigationNavigator::snapshotCurrent() const {
    if (!snapshot_ || registry_->generation() != snapshot_->generation())
        return false;
    for (const auto& manifest : snapshot_->manifest()) {
        const auto current = registry_->volume(manifest.id);
        if (!current || current->revision() != manifest.revision) return false;
    }
    return true;
}

void NavigationNavigator::fail(PathStatus status, std::string message) {
    controller_.clear();
    state_ = NavigationMoveState::failed;
    emit(NavigationMoveEventType::failed, status, std::move(message));
}

void NavigationNavigator::emit(
    NavigationMoveEventType type, PathStatus status, std::string message) {
    events_.push_back({type, requestId_, status,
                       destinations_.empty() ? Vec3{} : destinations_.front(),
                       std::move(message)});
}

std::vector<NavigationMoveEvent> NavigationNavigator::drainEvents() {
    std::vector<NavigationMoveEvent> result;
    result.swap(events_);
    return result;
}

} // namespace beyond_the_stars
