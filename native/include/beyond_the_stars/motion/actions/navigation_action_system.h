#pragma once

#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cmath>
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
    /// Host reported success, but required current physical support was not observed.
    invalidLanding,
    /// A physical executor stopped before normal completion; the route needs replanning.
    interrupted,
};

/// Immutable per-callback view. traversal borrows the execution's stable storage and is valid
/// only for the duration of the callback. To retain data, copy traversal into an owning
/// TransitionTraversal: copying the context alone does not extend the borrowed data's lifetime.
/// Context creation/update/cancellation does not allocate or copy guide points.
struct NavigationActionContext {
    NavigationActionExecutionId execution{};
    NavigationMoveRequestId request{};
    const TransitionTraversal& traversal;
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

/// Selects native callbacks or a host-polled action with explicit completion acknowledgement.
enum class NavigationActionExecutionMode {
    callback,
    external
};

/// Execution policy and concurrency capacity for one registration.
struct NavigationActionRegistration {
    NavigationActionHandlerFactory factory;
    std::size_t capacity{1};
    NavigationActionExecutionMode mode{NavigationActionExecutionMode::callback};
    float timeoutSeconds{configuration::defaults::runtime::action::timeoutSeconds};

    /// Require a fresh supported observation when consuming success, not an earlier contact.
    /// Independent of destination corridor checks. Leave false for actions not requiring support.
    bool requireLandingSupport{};

    /// External execution allocates no callback object. The host polls and acknowledges it.
    [[nodiscard]] static NavigationActionRegistration
    external(std::size_t capacity = 1,
             float timeoutSeconds = configuration::defaults::runtime::action::timeoutSeconds,
             bool requireLandingSupport = false) {
        return {{},
                capacity,
                NavigationActionExecutionMode::external,
                timeoutSeconds,
                requireLandingSupport};
    }

    [[nodiscard]] bool valid() const noexcept {
        const bool validMode = mode == NavigationActionExecutionMode::callback
                                   ? static_cast<bool>(factory)
                                   : mode == NavigationActionExecutionMode::external && !factory;
        return validMode && capacity > 0 && std::isfinite(timeoutSeconds) && timeoutSeconds > 0.0F;
    }
};

/// Public snapshot of an active or terminal action execution.
struct NavigationActionExecution {
    NavigationActionExecutionId id{};
    NavigationMoveRequestId request{};
    TransitionTraversal traversal{};
    NavigationActionStatus status{NavigationActionStatus::running};
    float elapsedSeconds{};
    float timeoutSeconds{configuration::defaults::runtime::action::timeoutSeconds};
    NavigationActionExecutionMode mode{NavigationActionExecutionMode::callback};
    bool requireLandingSupport{};
};

/// Immutable host request captured with the active plan's exact endpoints, including registered
/// inter-provider actions whose traversal descriptor does not carry provider-local endpoints.
struct NavigationPendingAction {
    NavigationActionExecution execution;
    Vec3 takeoff{};
    Vec3 landing{};
    std::size_t segmentIndex{};
    /// Immutable intent captured for live execution or this isolated forecast.
    /// Captured request to stop. A pure full-body predictor may brake to an admissible rest
    /// and report interruption; ordinary predictors may continue to the landing.
    bool braking{};
};

/// Capacity-aware registry and executor for application-defined transition actions.
///
/// Transition-specific handlers take precedence over action-wide handlers. User callbacks are
/// serialized per execution and never invoked while the system's registry lock is held.
/// External registrations use the same lifecycle without allocating a handler: completeExternal()
/// queues an outcome, update() consumes it, and cancel() invalidates queued outcomes immediately.
/// Capacity bounds active executions; terminal snapshots remain owned until release().
/// Updates consume host-supplied simulation time, not wall time. Polls do not advance deadlines.
/// Identity lookups and acknowledgements are average O(1); snapshots copy O(G) guide points.
/// Failed preparation/publication returns its capacity; a callback begun before a publication
/// failure is cancelled outside the registry lock. Factory/allocation exceptions propagate after
/// rollback. Handler methods are noexcept by contract. Callbacks borrow immutable traversal data;
/// their registry-side update/cancellation performs no allocation, regardless of rail length.
/// Registration/capture construction and final host-reference release occur outside mutex_.
/// Removal is visible before a release callback reenters read/write operations. A begun
/// execution pins its registration while its factory is copied/invoked outside the lock.
/// Callers must not reenter an ActionSystem whose own lifetime is ending.
class NavigationActionSystem final {
public:
    /// Optionally shares Engine's retained-payload ledger. Admission covers execution state and
    /// its requested rail payload before copying it or invoking begin; copied capacity is checked
    /// before publication. The charge lasts until release/destruction,
    /// including terminal executions. Registrations, registry nodes, handler-owned memory and
    /// value snapshots returned to callers are not included. No budget means no admission limit.
    explicit NavigationActionSystem(std::shared_ptr<RetainedMemoryBudget> budget = {});
    /// Registers the fallback handler for @p action. Existing registrations are not replaced.
    bool registerHandler(NavAction action, NavigationActionRegistration registration);
    bool registerTransitionHandler(NavTransitionId transition,
                                   NavigationActionRegistration registration);
    /// Handles selected links inside a provider domain. Independent of global transition IDs.
    bool registerProviderLinkHandler(NavDomain domain, NavigationActionRegistration registration);
    bool unregisterProviderLinkHandler(NavDomain domain);
    bool unregisterHandler(NavAction action);
    bool unregisterHandlers(std::span<const NavAction> actions);
    bool unregisterTransitionHandler(NavTransitionId transition);

    /// Inspect the selected registration without invoking a factory or consuming capacity.
    [[nodiscard]] bool externallyDriven(const TransitionTraversal& traversal);

    /// Allocation-free proposal guard. A queued acknowledgement requires an unchanged pose.
    [[nodiscard]] bool acceptsExternalProposal(NavigationActionExecutionId execution,
                                               bool unchanged) const;

    /// Copies traversal only after identity/capacity checks and memory admission. Input remains
    /// caller-owned. Memory-admission failure throws std::bad_alloc after returning capacity;
    /// NavigationService translates admission failure into PathStatus::budgetExceeded.
    [[nodiscard]] std::optional<NavigationActionExecutionId>
    begin(NavigationMoveRequestId request,
          const TransitionTraversal& traversal,
          Vec3 agentPosition,
          std::optional<float> timeoutSeconds = std::nullopt);
    /// Consumes fresh position and contact; required landing support rejects unknown/unsupported
    /// success. Timeout takes precedence. Admission is O(1), allocation-free and shared by both
    /// modes.
    [[nodiscard]] NavigationActionStatus
    update(NavigationActionExecutionId execution,
           Vec3 agentPosition,
           float deltaTime,
           NavigationSupportState support = NavigationSupportState::unknown);
    /// Queues success/failure/interruption for an external execution owned by this request.
    /// This low-level registry does not validate physical rest; NavigationService does.
    /// Consumed once by the next update, using its fresh position and contact; timeout takes
    /// precedence. Callback executions, stale identities and duplicate acknowledgements are
    /// rejected.
    bool completeExternal(NavigationActionExecutionId execution,
                          NavigationMoveRequestId request,
                          NavigationActionStatus outcome);
    bool cancel(NavigationActionExecutionId execution);
    bool release(NavigationActionExecutionId execution);
    [[nodiscard]] std::optional<NavigationActionExecution>
    execution(NavigationActionExecutionId id) const;
    [[nodiscard]] std::size_t activeCount() const noexcept;

    /// Copy an external-only registry and optionally one execution into an empty isolated system.
    /// Other active executions retain their capacity but cannot advance in the copy. No host
    /// callback is invoked. Caller serializes mutations across capture; false leaves target empty.
    /// Returned snapshot storage, like execution() value snapshots, is caller-owned memory.
    bool snapshotExternalTo(NavigationActionSystem& target,
                            std::optional<NavigationActionExecutionId> execution) const;

private:
    struct RegisteredHandler {
        NavigationActionRegistration registration;
        std::size_t active{};
    };
    struct ActiveExecution {
        // Destroy the charge after the payload, not merely when its handler becomes terminal.
        RetainedMemoryBudget::Reservation retention;
        NavigationActionExecution state;
        std::unique_ptr<INavigationActionHandler> handler;
        RegisteredHandler* registration{};
        Vec3 lastPosition{};
        bool callbackInProgress{};
        std::optional<NavigationActionStatus> pendingOutcome{std::nullopt};
    };

    [[nodiscard]] RegisteredHandler* select(const TransitionTraversal& traversal);
    void finish(ActiveExecution& execution, NavigationActionStatus status);

    std::shared_ptr<RetainedMemoryBudget> retainedBudget_;
    mutable std::mutex mutex_;
    std::map<NavAction, RegisteredHandler> actionHandlers_;
    std::map<NavTransitionId, RegisteredHandler> transitionHandlers_;
    std::map<NavDomain, RegisteredHandler> providerLinkHandlers_;
    std::unordered_map<NavigationActionExecutionId, std::shared_ptr<ActiveExecution>> active_;
    NavigationActionExecutionId nextExecutionId_{1};
};

} // namespace beyond_the_stars
