// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <rgn/planning/search.h>
#include <variant>

namespace rgn {
enum class MovementRouteMode {
    fastest,
    clearance,
    balanced
};
struct MovementRoutePreference {
    MovementRouteMode mode;
    // Margin beyond the swept body in world units. The clearance objectives
    // saturate at this target. Balance weights the deficit relative to time.
    double preferredClearance{}, clearanceWeight{};
};
struct MovementRouteClearance {
    SearchSourceStatus status;
    double distance{};
};
// Optional capability of the captured MovementWorld. Supply a conservative
// clearance for the whole swept body against relevant non-contact obstacles.
// Called only after physical preparation, under the same revision and grant.
// No actuation, reentry or retention of borrowed inputs. Unknown coverage must
// be reported explicitly, including when it prevents bounding the clearance.
class MovementRouteClearanceProvider {
public:
    virtual ~MovementRouteClearanceProvider() = default;
    virtual MovementRouteClearance
    clearance(const MovementCandidate&, MovementTrajectory&, WorkContext&) = 0;
};
struct MovementRouteCost {
    SearchSourceStatus status;
    double value{};
};
class MovementRouteObjective {
public:
    virtual ~MovementRouteObjective() = default;
    // Costs are finite and nonnegative. The same immutable phase and world
    // revision must yield the same cost on every query direction and replay.
    // Effects, reentry and retention of borrowed inputs are prohibited.
    virtual MovementRouteCost score(const MovementCandidate&,
                                    const MovementModel&,
                                    MovementTrajectory&,
                                    MovementWorld&,
                                    WorkContext&) const = 0;
};
using MovementRouteSelection =
    std::variant<MovementRoutePreference, std::shared_ptr<const MovementRouteObjective>>;

[[nodiscard]] bool validMovementRouteSelection(const MovementRouteSelection&) noexcept;
[[nodiscard]] SearchSourceStatus movementSourceStatus(MovementStatus) noexcept;
[[nodiscard]] bool supportsMovementRoute(const MovementRouteSelection&,
                                         const MovementWorld&) noexcept;
// Computes a search objective. Physical feasibility and the model's own cost
// remain properties of the original prepared candidate.
[[nodiscard]] MovementRouteCost movementRouteCost(const MovementRouteSelection&,
                                                  const MovementCandidate&,
                                                  const MovementModel&,
                                                  MovementWorld&,
                                                  WorkContext&);
} // namespace rgn
