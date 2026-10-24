#pragma once

#include <rgn/engine/agents/destination_queue.h>
#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/agents/navigator_query_pipeline.h>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace rgn::runtime_detail {

class NavigatorStateMachine final {
public:
    // Borrowed only during construction; MovementController retains its own settings copy.
    // For S bytes of settings/handles, forwarding uses O(1) time and auxiliary memory per hop
    // instead of materializing O(S) temporary state. Retained controller state remains O(S).
    // S is fixed for this type: this removes constants, not an asymptotic cost. Excludes agent
    // transfer, query/controller construction, and shared-handle copy/reclamation costs.
    NavigatorStateMachine(VolumeRegistry& registry,
                          NavigationQueryScheduler& scheduler,
                          NavigationAgentProfile agent,
                          const MovementControllerSettings& controllerSettings,
                          NavigationModifierSystem* modifiers);

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::optional<NavigationMoveRequestId>
    moveTo(Vec3 currentPosition, Vec3 destination, NavigationMoveSettings settings);
    [[nodiscard]] std::optional<NavigationMoveRequestId> moveThrough(
        Vec3 currentPosition, std::span<const Vec3> destinations, NavigationMoveSettings settings);
    [[nodiscard]] std::optional<NavigationMoveRequestId>
    track(Vec3 currentPosition, Vec3 target, NavigationMoveSettings settings);
    bool updateTrackedTarget(Vec3 target);
    bool appendDestination(Vec3 destination);
    bool setLookTarget(std::optional<Vec3> target);
    bool stop();
    bool cancel();
    void reset();

    [[nodiscard]] NavigationNavigatorOutput update(const MovementState& movementState,
                                                   float deltaTime);
    [[nodiscard]] NavigationMoveState state() const noexcept {
        return state_;
    }
    [[nodiscard]] NavigationMoveRequestId requestId() const noexcept {
        return requestId_;
    }
    [[nodiscard]] std::vector<NavigationMoveEvent> drainEvents();

private:
    bool beginRequest(Vec3 currentPosition,
                      std::span<const Vec3> destinations,
                      NavigationMoveSettings settings,
                      bool tracking);
    bool submit(Vec3 currentPosition, NavigationMoveEventType eventType);
    void updateAwaitingPath(const MovementState& movementState);
    void updateHolding(const MovementState& movementState);
    [[nodiscard]] MovementCommand updateMoving(const MovementState& movementState, float deltaTime);
    [[nodiscard]] NavigationNavigatorOutput output(MovementCommand movement = {}) const;
    void fail(PathStatus status, std::string message);
    void emit(NavigationMoveEventType type, PathStatus status, std::string message = {});

    NavigatorQueryPipeline queryPipeline_;
    MovementController controller_;
    NavigationMoveSettings settings_{};
    NavigationQueryHandle query_;
    std::shared_ptr<const NavigationSnapshot> snapshot_;
    DestinationQueue destinations_;
    std::vector<NavigationMoveEvent> events_;
    std::optional<Vec3> lookTarget_;
    NavigationMoveState state_{NavigationMoveState::idle};
    NavigationMoveRequestId requestId_{};
    NavigationMoveRequestId nextRequestId_{1};
    std::uint64_t modifierRevision_{};
    float replanElapsed_{};
    std::size_t replanCount_{};
    bool tracking_{};
    bool targetDirty_{};
    bool partialPath_{};
};

} // namespace rgn::runtime_detail
