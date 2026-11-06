// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <span>

namespace rgn {
class MovementExecution;

enum class WaypointOrder {
    loop,
    pingPong
};
struct WaypointSettings {
    WaypointOrder order;
    double positionTolerance, speedTolerance;
};
struct WaypointRouteRevision {
    SourceRevision route, world;
    friend bool operator==(WaypointRouteRevision, WaypointRouteRevision) = default;
};
struct WaypointRoute {
    std::span<const Vec3> points;
    WaypointRouteRevision revision;
};
struct WaypointTarget {
    std::size_t index;
    Vec3 position;
};
enum class WaypointStatus {
    ready,
    holding,
    bound,
    awaitingLeg,
    advanced,
    invalidRoute,
    invalidSettings,
    staleRoute,
    wrongExecution,
    legFailed,
    staleObservation,
    notReached
};
struct WaypointTargetResult {
    WaypointStatus status;
    std::optional<WaypointTarget> target;
};

// One cursor per agent. The host keeps the shared points alive and immutable
// and supplies the latest route/world stamps. Points and tolerances use the
// movement source's frame and units. On replacement, settle or interrupt the
// old movement owner independently before creating a new cursor.
class WaypointCursor {
public:
    WaypointCursor(WaypointRoute, WaypointSettings, MovementBody) noexcept;
    WaypointTargetResult target(WaypointRouteRevision current) const noexcept;
    // Bind before issuing commands. Each leg uses a fresh execution grant.
    // The host retains the execution and settles it through the usual protocol.
    WaypointStatus bind(WaypointRouteRevision current, const MovementExecution&) noexcept;
    WaypointStatus settle(WaypointRouteRevision current, const MovementExecution&) noexcept;

private:
    WaypointRoute route_;
    WaypointSettings settings_;
    MovementBody body_;
    std::size_t index_{};
    bool backward_{}, holding_{};
    std::optional<SourceRevision> leg_;
};
} // namespace rgn
