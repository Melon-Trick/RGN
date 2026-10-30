#pragma once
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/native_api.h>

#include <optional>

namespace rgn::ffi_detail {
/// Shared, prefix-safe decoder for controller and Engine observations.
[[nodiscard]] MovementState convertMovementState(const RgnMovementState& state) noexcept;
void copyMovementState(const MovementState& state, RgnMovementState& output) noexcept;
void copyMovement(const MovementCommand& command, RgnMovementCommand& output);
void writeTrajectorySample(RgnNavigationTrajectorySample& output,
                           const NavigationTrajectorySample& sample) noexcept;
[[nodiscard]] std::optional<NavigationTrajectorySettings>
convertTrajectorySettings(const RgnNavigationTrajectorySettings* settings) noexcept;
[[nodiscard]] std::optional<SmoothingSettings>
convertSmoothingSettings(const RgnSmoothingSettings* policy) noexcept;
[[nodiscard]] std::optional<NavigationAgentProfile>
convertAgentProfile(const RgnNavigationAgentProfile* profile);
[[nodiscard]] std::optional<MovementControllerSettings>
convertMovementSettings(const RgnMovementControllerSettings* settings) noexcept;
} // namespace rgn::ffi_detail
