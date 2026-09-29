#pragma once
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/smoothing_settings.h>
#include <beyond_the_stars/native_api.h>

#include <optional>

namespace beyond_the_stars::ffi_detail {
/// Shared, prefix-safe decoder for controller and Engine observations.
[[nodiscard]] MovementState convertMovementState(const BtsMovementState& state) noexcept;
void copyMovementState(const MovementState& state, BtsMovementState& output) noexcept;
void copyMovement(const MovementCommand& command, BtsMovementCommand& output);
void writeTrajectorySample(BtsNavigationTrajectorySample& output,
                           const NavigationTrajectorySample& sample) noexcept;
[[nodiscard]] std::optional<NavigationTrajectorySettings>
convertTrajectorySettings(const BtsNavigationTrajectorySettings* settings) noexcept;
[[nodiscard]] std::optional<SmoothingSettings>
convertSmoothingSettings(const BtsSmoothingSettings* policy) noexcept;
[[nodiscard]] std::optional<NavigationAgentProfile>
convertAgentProfile(const BtsNavigationAgentProfile* profile);
[[nodiscard]] std::optional<MovementControllerSettings>
convertMovementSettings(const BtsMovementControllerSettings* settings) noexcept;
} // namespace beyond_the_stars::ffi_detail
