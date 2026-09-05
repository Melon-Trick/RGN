#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <unordered_map>

namespace beyond_the_stars {

/// Unique identity of one active special-action execution.
using NavigationActionExecutionId = std::uint64_t;
/// Movement request that owns an action execution.
using NavigationMoveRequestId = std::uint64_t;

/// Lifecycle result returned by an action handler.
enum class NavigationActionStatus {
    running,
    succeeded,
    failed,
    cancelled,
    timedOut,
};

/// Immutable per-callback context supplied to an action handler.
struct NavigationActionContext {
    NavigationActionExecutionId execution{};
    NavigationMoveRequestId request{};
    TransitionTraversal traversal{};
    Vec3 agentPosition{};
    float elapsedSeconds{};
};

/// Per-execution host extension for doors, jumps, teleports and arbitrary transitions.
class INavigationActionHandler {
public:
    INavigationActionHandler() = default;
    INavigationActionHandler(const INavigationActionHandler&) = default;
    INavigationActionHandler& operator=(const INavigationActionHandler&) = default;
    INavigationActionHandler(INavigationActionHandler&&) = default;
    INavigationActionHandler& operator=(INavigationActionHandler&&) = default;
    virtual ~INavigationActionHandler() = default;
    /// Starts execution; false rejects it without entering update().
    [[nodiscard]] virtual bool begin(const NavigationActionContext& context) noexcept = 0;
    [[nodiscard]] virtual NavigationActionStatus update(const NavigationActionContext& context,
                                                        float deltaTime) noexcept = 0;
    virtual void cancel(const NavigationActionContext& context) noexcept = 0;
};

/// Factory producing isolated handler state for each action execution.
using NavigationActionHandlerFactory = std::function<std::unique_ptr<INavigationActionHandler>()>;

/// Handler factory and concurrency capacity for one registration.
struct NavigationActionRegistration {
    NavigationActionHandlerFactory factory;
    std::size_t capacity{1};

    [[nodiscard]] bool valid() const noexcept {
        return static_cast<bool>(factory) && capacity > 0;
    }
};

/// Public snapshot of an active or terminal action execution.
struct NavigationActionExecution {
    NavigationActionExecutionId id{};
    NavigationMoveRequestId request{};
    TransitionTraversal traversal{};
    NavigationActionStatus status{NavigationActionStatus::running};
    float elapsedSeconds{};
    float timeoutSeconds{10.0F};
};

/// Capacity-aware registry and executor for application-defined transition actions.
///
/// Transition-specific handlers take precedence over action-wide handlers. User callbacks are
/// serialized per execution and never invoked while the system's registry lock is held.
class NavigationActionSystem final {
public:
    /// Registers/replaces the fallback handler for @p action.
    bool registerHandler(NavAction action, NavigationActionRegistration registration);
    bool registerTransitionHandler(NavTransitionId transition,
                                   NavigationActionRegistration registration);
    /// Handles selected links inside a provider domain. Independent of global transition IDs.
    bool registerProviderLinkHandler(NavDomain domain, NavigationActionRegistration registration);
    bool unregisterProviderLinkHandler(NavDomain domain);
    bool unregisterHandler(NavAction action);
    bool unregisterHandlers(std::span<const NavAction> actions);
    bool unregisterTransitionHandler(NavTransitionId transition);

    [[nodiscard]] std::optional<NavigationActionExecutionId> begin(NavigationMoveRequestId request,
                                                                   TransitionTraversal traversal,
                                                                   Vec3 agentPosition,
                                                                   float timeoutSeconds = 10.0F);
    [[nodiscard]] NavigationActionStatus
    update(NavigationActionExecutionId execution, Vec3 agentPosition, float deltaTime);
    bool cancel(NavigationActionExecutionId execution);
    bool release(NavigationActionExecutionId execution);
    [[nodiscard]] std::optional<NavigationActionExecution>
    execution(NavigationActionExecutionId id) const;
    [[nodiscard]] std::size_t activeCount() const noexcept;

private:
    struct RegisteredHandler {
        NavigationActionRegistration registration;
        std::size_t active{};
    };
    struct ActiveExecution {
        NavigationActionExecution state;
        std::unique_ptr<INavigationActionHandler> handler;
        RegisteredHandler* registration{};
        Vec3 lastPosition{};
        bool callbackInProgress{};
    };

    [[nodiscard]] RegisteredHandler* select(const TransitionTraversal& traversal);
    void finish(ActiveExecution& execution, NavigationActionStatus status);

    mutable std::mutex mutex_;
    std::map<NavAction, RegisteredHandler> actionHandlers_;
    std::map<NavTransitionId, RegisteredHandler> transitionHandlers_;
    std::map<NavDomain, RegisteredHandler> providerLinkHandlers_;
    std::unordered_map<NavigationActionExecutionId, std::shared_ptr<ActiveExecution>> active_;
    NavigationActionExecutionId nextExecutionId_{1};
};

} // namespace beyond_the_stars
