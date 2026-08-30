#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/runtime/navigation_modifier_system.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

class NavigationQueryScheduler;
class VolumeRegistry;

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
    NavigationNavigator(VolumeRegistry& registry,
                        NavigationQueryScheduler& scheduler,
                        NavigationAgentProfile agent = {},
                        MovementControllerSettings controllerSettings = {},
                        NavigationModifierSystem* modifiers = nullptr);
    ~NavigationNavigator();
    NavigationNavigator(const NavigationNavigator&) = delete;
    NavigationNavigator& operator=(const NavigationNavigator&) = delete;
    NavigationNavigator(NavigationNavigator&&) noexcept;
    NavigationNavigator& operator=(NavigationNavigator&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::optional<NavigationMoveRequestId>
    moveTo(Vec3 currentPosition, Vec3 destination, NavigationMoveSettings settings = {});
    [[nodiscard]] std::optional<NavigationMoveRequestId>
    moveThrough(Vec3 currentPosition,
                std::span<const Vec3> destinations,
                NavigationMoveSettings settings = {});
    [[nodiscard]] std::optional<NavigationMoveRequestId>
    track(Vec3 currentPosition, Vec3 target, NavigationMoveSettings settings = {});
    bool updateTrackedTarget(Vec3 target);
    bool appendDestination(Vec3 destination);
    bool setLookTarget(std::optional<Vec3> target);
    bool stop();
    bool cancel();
    void reset();

    [[nodiscard]] NavigationNavigatorOutput update(const MovementState& state, float deltaTime);
    [[nodiscard]] NavigationMoveState state() const noexcept;
    [[nodiscard]] NavigationMoveRequestId requestId() const noexcept;
    [[nodiscard]] std::vector<NavigationMoveEvent> drainEvents();

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
