#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars {
namespace {
// Construct callable ownership outside the lock. Node transfer neither allocates
// nor copies a host callable, including duplicate registration and failure paths.
template <class Map>
bool publishRegistration(Map& handlers,
                         std::mutex& mutex,
                         const typename Map::key_type& key,
                         typename Map::mapped_type value) {
    Map staged;
    staged.emplace(key, std::move(value));
    auto candidate = staged.extract(staged.begin());
    bool inserted{};
    {
        std::lock_guard lock(mutex);
        auto result = handlers.insert(std::move(candidate));
        inserted = result.inserted;
        candidate = std::move(result.node);
    }
    return inserted;
}
template <class Map>
bool retireRegistration(Map& handlers, std::mutex& mutex, const typename Map::key_type& key) {
    typename Map::node_type retired;
    {
        std::lock_guard lock(mutex);
        const auto found = handlers.find(key);
        if (found == handlers.end() || found->second.active != 0)
            return false;
        retired = handlers.extract(found);
    }
    return true;
}
} // namespace

NavigationActionSystem::NavigationActionSystem(std::shared_ptr<RetainedMemoryBudget> budget)
    : retainedBudget_(std::move(budget)) {}

bool NavigationActionSystem::registerHandler(NavAction action,
                                             NavigationActionRegistration registration) {
    if (!action.valid() || !registration.valid())
        return false;
    return publishRegistration(
        actionHandlers_, mutex_, action, RegisteredHandler{std::move(registration), 0});
}

bool NavigationActionSystem::registerTransitionHandler(NavTransitionId transition,
                                                       NavigationActionRegistration registration) {
    if (transition == 0 || !registration.valid())
        return false;
    return publishRegistration(
        transitionHandlers_, mutex_, transition, RegisteredHandler{std::move(registration), 0});
}

bool NavigationActionSystem::unregisterHandler(NavAction action) {
    return unregisterHandlers(std::span<const NavAction>{&action, 1});
}

bool NavigationActionSystem::registerProviderLinkHandler(
    NavDomain domain, NavigationActionRegistration registration) {
    if (!domain.valid() || !registration.valid())
        return false;
    return publishRegistration(
        providerLinkHandlers_, mutex_, domain, RegisteredHandler{std::move(registration), 0});
}

bool NavigationActionSystem::unregisterProviderLinkHandler(NavDomain domain) {
    return retireRegistration(providerLinkHandlers_, mutex_, domain);
}

bool NavigationActionSystem::unregisterHandlers(std::span<const NavAction> actions) {
    decltype(actionHandlers_) retired;
    {

        std::lock_guard lock(mutex_);
        for (std::size_t index = 0; index < actions.size(); ++index) {
            const auto found = actionHandlers_.find(actions[index]);
            if (found == actionHandlers_.end() || found->second.active != 0)
                return false;
            if (std::find(actions.begin(),
                          actions.begin() + static_cast<std::ptrdiff_t>(index),
                          actions[index])
                != actions.begin() + static_cast<std::ptrdiff_t>(index))
                return false;
        }
        for (const NavAction action : actions)
            retired.insert(actionHandlers_.extract(action));
    }
    return true;
}

bool NavigationActionSystem::unregisterTransitionHandler(NavTransitionId transition) {
    return retireRegistration(transitionHandlers_, mutex_, transition);
}

bool NavigationActionSystem::acceptsExternalProposal(NavigationActionExecutionId execution,
                                                     bool unchanged) const {
    std::lock_guard lock(mutex_);
    const auto found = active_.find(execution);
    if (found == active_.end())
        return false;
    const auto& active = *found->second;
    return active.state.mode == NavigationActionExecutionMode::external
           && active.state.status == NavigationActionStatus::running
           && (!active.pendingOutcome || unchanged);
}

bool NavigationActionSystem::externallyDriven(const TransitionTraversal& traversal) {
    std::lock_guard lock(mutex_);
    const auto* selected = select(traversal);
    return selected && selected->registration.mode == NavigationActionExecutionMode::external;
}

std::optional<NavigationActionExecutionId>
NavigationActionSystem::begin(NavigationMoveRequestId request,
                              const TransitionTraversal& traversal,
                              Vec3 agentPosition,
                              std::optional<float> timeoutSeconds) {
    const bool validIdentity = traversal.providerLink
                                   ? traversal.providerLink->valid() && traversal.transition == 0
                                         && traversal.fromProvider != 0
                                         && traversal.fromProvider == traversal.toProvider
                                   : traversal.transition != 0 && traversal.action.valid();
    if (request == 0 || !validIdentity || !traversal.action.valid() || !agentPosition.finite()
        || (timeoutSeconds && (!std::isfinite(*timeoutSeconds) || *timeoutSeconds <= 0.0F)))
        return std::nullopt;
    RegisteredHandler* selected{};
    NavigationActionHandlerFactory factory;
    NavigationActionExecutionId id{};
    NavigationActionExecutionMode mode{};
    float executionTimeout{};
    {
        std::lock_guard lock(mutex_);
        selected = select(traversal);
        if (!selected || selected->active >= selected->registration.capacity
            || nextExecutionId_ == std::numeric_limits<NavigationActionExecutionId>::max())
            return std::nullopt;
        mode = selected->registration.mode;
        executionTimeout = timeoutSeconds.value_or(selected->registration.timeoutSeconds);
        ++selected->active;
        id = nextExecutionId_++;
    }
    // The reserved capacity pins selected's map entry until publication or rollback. Keep the
    // owning shared_ptr locally even while inserting: a throwing hash-table growth must not
    // destroy a begun handler before we can cancel it. Callbacks always run outside mutex_.
    const auto releaseCapacity = [&] {
        std::lock_guard lock(mutex_);
        --selected->active;
    };
    std::shared_ptr<ActiveExecution> active;
    bool begun = false;
    try {
        // Capacity pins the immutable registration while a host callable is copied.
        // Its copy constructor may itself reenter the action system.
        factory = selected->registration.factory;
        const auto payloadBytes = [](std::size_t count) {
            if (count > (std::numeric_limits<std::size_t>::max() - sizeof(ActiveExecution))
                            / sizeof(Vec3))
                throw foundation_detail::MemoryBudgetExceeded{};
            return sizeof(ActiveExecution) + count * sizeof(Vec3);
        };
        RetainedMemoryBudget::Reservation retention;
        if (retainedBudget_) {
            auto admitted =
                retainedBudget_->reserve(payloadBytes(traversal.constraint.guidePoints.size()));
            if (!admitted)
                throw foundation_detail::MemoryBudgetExceeded{};
            retention = std::move(*admitted);
        }
        active = std::make_shared<ActiveExecution>(
            ActiveExecution{std::move(retention),
                            {id,
                             request,
                             traversal,
                             NavigationActionStatus::running,
                             0.0F,
                             executionTimeout,
                             mode,
                             selected->registration.requireLandingSupport},
                            nullptr,
                            selected,
                            agentPosition,
                            false});
        // The copied vector normally has size == capacity. Account for any implementation
        // over-allocation before exposing the state; failure unwinds it without starting a handler.
        if (retainedBudget_
            && !active->retention.resize(
                payloadBytes(active->state.traversal.constraint.guidePoints.capacity())))
            throw foundation_detail::MemoryBudgetExceeded{};
        active->handler = factory ? factory() : nullptr;
        const NavigationActionContext context{
            id, request, active->state.traversal, agentPosition, 0.0F};
        if (mode == NavigationActionExecutionMode::callback) {
            if (!active->handler || !active->handler->begin(context)) {
                releaseCapacity();
                return std::nullopt;
            }
            begun = true;
        }
        {
            std::lock_guard lock(mutex_);
            active_.emplace(id, active);
        }
    } catch (...) {
        if (begun) {
            const NavigationActionContext context{
                id, request, active->state.traversal, agentPosition, 0.0F};
            active->handler->cancel(context);
        }
        releaseCapacity();
        throw;
    }
    return id;
}

NavigationActionStatus NavigationActionSystem::update(NavigationActionExecutionId execution,
                                                      Vec3 agentPosition,
                                                      float deltaTime,
                                                      NavigationSupportState support) {
    if (!validSupportState(support) || !agentPosition.finite() || !std::isfinite(deltaTime)
        || deltaTime <= 0.0F)
        return NavigationActionStatus::failed;
    std::shared_ptr<ActiveExecution> active;
    bool timedOut{};
    const auto admitOutcome = [&](NavigationActionStatus outcome) {
        // Support is observed this update. Acknowledged contact from a previous frame cannot
        // authorize a landing after lift-off; unknown contact fails closed for opt-in policies.
        return outcome == NavigationActionStatus::succeeded && active->state.requireLandingSupport
                       && support != NavigationSupportState::supported
                   ? NavigationActionStatus::invalidLanding
                   : outcome;
    };
    {
        std::lock_guard lock(mutex_);
        const auto found = active_.find(execution);
        if (found == active_.end())
            return NavigationActionStatus::failed;
        active = found->second;
        if (active->state.status != NavigationActionStatus::running || active->callbackInProgress)
            return active->state.status;
        active->state.elapsedSeconds += deltaTime;
        active->lastPosition = agentPosition;
        timedOut = active->state.elapsedSeconds >= active->state.timeoutSeconds;
        if (active->state.mode == NavigationActionExecutionMode::external) {
            // Completion never changes lifecycle state outside update(). In particular a late
            // success cannot bypass the native timeout, and landing uses this frame's position.
            if (timedOut)
                finish(*active, NavigationActionStatus::timedOut);
            else if (active->pendingOutcome)
                finish(*active, admitOutcome(*active->pendingOutcome));
            return active->state.status;
        }
        active->callbackInProgress = true;
    }
    const NavigationActionContext context{active->state.id,
                                          active->state.request,
                                          active->state.traversal,
                                          agentPosition,
                                          active->state.elapsedSeconds};
    NavigationActionStatus status{NavigationActionStatus::failed};
    if (timedOut) {
        active->handler->cancel(context);
        status = NavigationActionStatus::timedOut;
    } else {
        status = active->handler->update(context, deltaTime);
    }
    std::lock_guard lock(mutex_);
    active->callbackInProgress = false;
    if (active->state.status == NavigationActionStatus::running
        && status != NavigationActionStatus::running)
        finish(*active, admitOutcome(status));
    return active->state.status;
}

bool NavigationActionSystem::completeExternal(NavigationActionExecutionId execution,
                                              NavigationMoveRequestId request,
                                              NavigationActionStatus outcome) {
    if (outcome != NavigationActionStatus::succeeded && outcome != NavigationActionStatus::failed
        && outcome != NavigationActionStatus::interrupted)
        return false;
    std::lock_guard lock(mutex_);
    const auto found = active_.find(execution);
    if (found == active_.end())
        return false;
    auto& active = *found->second;
    if (active.state.request != request
        || active.state.mode != NavigationActionExecutionMode::external
        || active.state.status != NavigationActionStatus::running || active.pendingOutcome)
        return false;
    active.pendingOutcome = outcome;
    return true;
}

bool NavigationActionSystem::cancel(NavigationActionExecutionId execution) {
    std::shared_ptr<ActiveExecution> active;
    {
        std::lock_guard lock(mutex_);
        const auto found = active_.find(execution);
        if (found == active_.end() || found->second->state.status != NavigationActionStatus::running
            || found->second->callbackInProgress)
            return false;
        active = found->second;
        if (active->state.mode == NavigationActionExecutionMode::external) {
            finish(*active, NavigationActionStatus::cancelled);
            return true;
        }
        active->callbackInProgress = true;
    }
    const NavigationActionContext context{active->state.id,
                                          active->state.request,
                                          active->state.traversal,
                                          active->lastPosition,
                                          active->state.elapsedSeconds};
    active->handler->cancel(context);
    std::lock_guard lock(mutex_);
    active->callbackInProgress = false;
    if (active->state.status == NavigationActionStatus::running)
        finish(*active, NavigationActionStatus::cancelled);
    return true;
}

bool NavigationActionSystem::release(NavigationActionExecutionId execution) {
    std::shared_ptr<ActiveExecution> retired;
    {

        std::lock_guard lock(mutex_);
        const auto found = active_.find(execution);
        if (found == active_.end() || found->second->state.status == NavigationActionStatus::running
            || found->second->callbackInProgress)
            return false;
        retired = std::move(found->second);
        active_.erase(found);
    }
    return true;
}

std::optional<NavigationActionExecution>
NavigationActionSystem::execution(NavigationActionExecutionId id) const {
    std::lock_guard lock(mutex_);
    const auto found = active_.find(id);
    return found == active_.end() ? std::nullopt
                                  : std::optional<NavigationActionExecution>{found->second->state};
}

std::size_t NavigationActionSystem::activeCount() const noexcept {
    std::lock_guard lock(mutex_);
    std::size_t count{};
    for (const auto& [id, execution] : active_) {
        static_cast<void>(id);
        count +=
            static_cast<std::size_t>(execution->state.status == NavigationActionStatus::running);
    }
    return count;
}

NavigationActionSystem::RegisteredHandler*
NavigationActionSystem::select(const TransitionTraversal& traversal) {
    if (traversal.providerLink) {
        const auto found = providerLinkHandlers_.find(traversal.providerLink->domain);
        return found == providerLinkHandlers_.end() ? nullptr : &found->second;
    }
    if (const auto found = transitionHandlers_.find(traversal.transition);
        found != transitionHandlers_.end())
        return &found->second;
    const auto found = actionHandlers_.find(traversal.action);
    return found == actionHandlers_.end() ? nullptr : &found->second;
}

void NavigationActionSystem::finish(ActiveExecution& execution, NavigationActionStatus status) {
    if (status == NavigationActionStatus::running)
        return;
    execution.state.status = status;
    if (execution.registration && execution.registration->active > 0)
        --execution.registration->active;
    execution.registration = nullptr;
}

} // namespace beyond_the_stars
