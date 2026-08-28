#pragma once

#include <BeyondTheStars/Navigation/Runtime/MovementController.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationModifierSystem.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationQueryScheduler.h>
#include <BeyondTheStars/Navigation/Runtime/VolumeRegistry.h>

#include <chrono>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

using NavigationMoveRequestId = std::uint64_t;

enum class NavigationMoveState {
    idle,
    awaitingPath,
    moving,
    holding,
    succeeded,
    failed,
    cancelled,
};

enum class NavigationMoveEventType {
    requested,
    pathReady,
    replanning,
    destinationReached,
    completed,
    failed,
    cancelled,
};

struct NavigationMoveEvent {
    NavigationMoveEventType type{NavigationMoveEventType::requested};
    NavigationMoveRequestId request{};
    PathStatus pathStatus{PathStatus::invalidRequest};
    Vec3 destination{};
    std::string message;
};

struct NavigationMoveSettings {
    QueryOptions query{};
    NavigationUsagePolicy usage{};
    float maximumInterVolumeGap{};
    float arrivalDistance{0.25F};
    float trackedTargetRepathDistance{1.0F};
    float replanCheckInterval{0.25F};
    std::size_t maximumReplans{32};
    int queryPriority{};
    std::chrono::milliseconds maximumQueryRuntime{50};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationNavigatorOutput {
    NavigationMoveState state{NavigationMoveState::idle};
    NavigationMoveRequestId request{};
    MovementCommand movement{};
    Vec3 destination{};
    std::size_t destinationsRemaining{};
    std::size_t replanCount{};
};

class NavigationNavigator final {
public:
    NavigationNavigator(
        VolumeRegistry& registry, NavigationQueryScheduler& scheduler,
        NavigationAgentProfile agent = {},
        MovementControllerSettings controllerSettings = {},
        NavigationModifierSystem* modifiers = nullptr);

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::optional<NavigationMoveRequestId> moveTo(
        Vec3 currentPosition, Vec3 destination,
        NavigationMoveSettings settings = {});
    [[nodiscard]] std::optional<NavigationMoveRequestId> moveThrough(
        Vec3 currentPosition, std::span<const Vec3> destinations,
        NavigationMoveSettings settings = {});
    [[nodiscard]] std::optional<NavigationMoveRequestId> track(
        Vec3 currentPosition, Vec3 target,
        NavigationMoveSettings settings = {});
    bool updateTrackedTarget(Vec3 target);
    bool appendDestination(Vec3 destination);
    bool setLookTarget(std::optional<Vec3> target);
    bool stop();
    bool cancel();
    void reset();

    [[nodiscard]] NavigationNavigatorOutput update(
        const MovementState& state, float deltaTime);
    [[nodiscard]] NavigationMoveState state() const noexcept { return state_; }
    [[nodiscard]] NavigationMoveRequestId requestId() const noexcept {
        return requestId_;
    }
    [[nodiscard]] std::vector<NavigationMoveEvent> drainEvents();

private:
    bool beginRequest(
        Vec3 currentPosition, std::span<const Vec3> destinations,
        NavigationMoveSettings settings, bool tracking);
    bool submit(Vec3 currentPosition, NavigationMoveEventType eventType);
    bool snapshotCurrent() const;
    void fail(PathStatus status, std::string message);
    void emit(NavigationMoveEventType type, PathStatus status,
              std::string message = {});

    VolumeRegistry* registry_{};
    NavigationQueryScheduler* scheduler_{};
    NavigationModifierSystem* modifiers_{};
    MovementController controller_;
    NavigationMoveSettings settings_{};
    NavigationQueryHandle query_{};
    std::shared_ptr<const NavigationSnapshot> snapshot_;
    std::shared_ptr<const NavigationModifierSnapshot> modifierSnapshot_;
    std::deque<Vec3> destinations_;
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

} // namespace beyond_the_stars
