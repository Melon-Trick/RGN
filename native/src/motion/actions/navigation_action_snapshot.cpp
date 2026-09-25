#include <beyond_the_stars/motion/actions/navigation_action_system.h>

#include <algorithm>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace beyond_the_stars {
bool NavigationActionSystem::snapshotExternalTo(
    NavigationActionSystem& target, std::optional<NavigationActionExecutionId> execution) const {
    if (&target == this)
        return false;
    std::scoped_lock lock(mutex_, target.mutex_);
    if (!target.actionHandlers_.empty() || !target.transitionHandlers_.empty()
        || !target.providerLinkHandlers_.empty() || !target.active_.empty())
        return false;
    const auto external = [](const auto& entries) {
        return std::ranges::all_of(entries, [](const auto& entry) {
            return entry.second.registration.mode == NavigationActionExecutionMode::external;
        });
    };
    if (!external(actionHandlers_) || !external(transitionHandlers_)
        || !external(providerLinkHandlers_))
        return false;
    const auto found = execution ? active_.find(*execution) : active_.end();
    if (execution && (found == active_.end() || found->second->callbackInProgress))
        return false;
    NavigationActionSystem staged;
    staged.actionHandlers_ = actionHandlers_;
    staged.transitionHandlers_ = transitionHandlers_;
    staged.providerLinkHandlers_ = providerLinkHandlers_;
    if (execution) {
        const auto& source = *found->second;
        auto copy = std::make_shared<ActiveExecution>();
        copy->state = source.state;
        copy->registration = staged.select(copy->state.traversal);
        copy->lastPosition = source.lastPosition;
        copy->pendingOutcome = source.pendingOutcome;
        staged.active_.emplace(*execution, std::move(copy));
    }
    target.actionHandlers_.swap(staged.actionHandlers_);
    target.transitionHandlers_.swap(staged.transitionHandlers_);
    target.providerLinkHandlers_.swap(staged.providerLinkHandlers_);
    target.active_.swap(staged.active_);
    target.nextExecutionId_ = nextExecutionId_;
    return true;
}
} // namespace beyond_the_stars
