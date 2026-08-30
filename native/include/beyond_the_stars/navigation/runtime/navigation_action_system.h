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

using NavigationActionExecutionId = std::uint64_t;
using NavigationMoveRequestId = std::uint64_t;

enum class NavigationActionStatus {
    running,
    succeeded,
    failed,
    cancelled,
    timedOut,
};

struct NavigationActionContext {
    NavigationActionExecutionId execution{};
    NavigationMoveRequestId request{};
    TransitionTraversal traversal{};
    Vec3 agentPosition{};
    float elapsedSeconds{};
};

class INavigationActionHandler {
public:
    virtual ~INavigationActionHandler() = default;
    [[nodiscard]] virtual bool begin(const NavigationActionContext& context) noexcept = 0;
    [[nodiscard]] virtual NavigationActionStatus update(const NavigationActionContext& context,
                                                        float deltaTime) noexcept = 0;
    virtual void cancel(const NavigationActionContext& context) noexcept = 0;
};

using NavigationActionHandlerFactory = std::function<std::unique_ptr<INavigationActionHandler>()>;

struct NavigationActionRegistration {
    NavigationActionHandlerFactory factory;
    std::size_t capacity{1};

    [[nodiscard]] bool valid() const noexcept {
        return static_cast<bool>(factory) && capacity > 0;
    }
};

struct NavigationActionExecution {
    NavigationActionExecutionId id{};
    NavigationMoveRequestId request{};
    TransitionTraversal traversal{};
    NavigationActionStatus status{NavigationActionStatus::running};
    float elapsedSeconds{};
    float timeoutSeconds{10.0F};
};

class NavigationActionSystem final {
public:
    bool registerHandler(NavAction action, NavigationActionRegistration registration);
    bool registerTransitionHandler(NavTransitionId transition,
                                   NavigationActionRegistration registration);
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
    std::unordered_map<NavigationActionExecutionId, std::shared_ptr<ActiveExecution>> active_;
    NavigationActionExecutionId nextExecutionId_{1};
};

} // namespace beyond_the_stars
