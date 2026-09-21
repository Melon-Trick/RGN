#pragma once
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/planning/core/query_options.h>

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

/// Monotonic identifier assigned to a high-level movement request.
using NavigationMoveRequestId = std::uint64_t;

/// Observable lifecycle of the navigator's current request.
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

/// Ordered lifecycle notification retained until drainEvents() is called.
struct NavigationMoveEvent {
    NavigationMoveEventType type{NavigationMoveEventType::requested};
    NavigationMoveRequestId request{};
    PathStatus pathStatus{PathStatus::invalidRequest};
    Vec3 destination{};
    std::string message;
};

/// Query, usage and replanning policy for one movement request.
struct NavigationMoveSettings {
    QueryOptions query{};
    NavigationUsagePolicy usage{};
    float maximumInterVolumeGap{configuration::defaults::runtime::navigator::maximumInterVolumeGap};
    float arrivalDistance{configuration::defaults::runtime::navigator::arrivalDistance};
    float trackedTargetRepathDistance{
        configuration::defaults::runtime::navigator::trackedTargetRepathDistance};
    float replanCheckInterval{configuration::defaults::runtime::navigator::replanCheckInterval};
    std::size_t maximumReplans{configuration::defaults::runtime::navigator::maximumReplans};
    int queryPriority{configuration::defaults::runtime::navigator::queryPriority};
    std::chrono::milliseconds maximumQueryRuntime{
        configuration::defaults::runtime::navigator::maximumQueryRuntime};

    [[nodiscard]] bool valid() const noexcept;
};

/// Current high-level state and low-level command returned by update().
struct NavigationNavigatorOutput {
    NavigationMoveState state{NavigationMoveState::idle};
    NavigationMoveRequestId request{};
    MovementCommand movement{};
    Vec3 destination{};
    std::size_t destinationsRemaining{};
    std::size_t replanCount{};
};

/// Asynchronous request-oriented façade joining planning, replanning and path following.
///
/// A navigator is single-owner and should be updated from one gameplay thread. Expensive searches
/// are submitted to NavigationQueryScheduler and operate on immutable snapshots.
class NavigationNavigator final {
public:
    /// Binds the navigator to world and scheduler services, which must outlive it.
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
