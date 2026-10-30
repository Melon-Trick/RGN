#pragma once

#include <rgn/framework/identity/typed_identifier.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

namespace rgn {

/// Tag separating traversal-action identifiers from every other identifier family.
struct NavActionTag;
/// Application-defined executable transition identifier.
///
/// Actions are deliberately generic: doors, jumps, rails, teleports and project-specific movement
/// all use identifiers registered by the host rather than a closed engine-specific enumeration.
using NavAction = NavigationIdentifier<NavActionTag>;
/// Allow-list of transition actions an agent or query may execute.
using NavigationActionSet = NavigationIdentifierSet<NavAction>;

namespace navigation_actions {
/// Default generated ballistic-link label; the host supplies physical execution.
inline constexpr NavAction jump = NavAction::fromValue(RGN_NAVIGATION_ACTION_JUMP);
/// Default generated guided-link label; the host supplies physical execution.
inline constexpr NavAction guided = NavAction::fromValue(RGN_NAVIGATION_ACTION_GUIDED);
/// Opt-in capability for generated Ground jumps/drops. The host still supplies physical execution.
inline constexpr NavAction groundLink = NavAction::fromValue(RGN_NAVIGATION_ACTION_GROUND_LINK);
} // namespace navigation_actions

} // namespace rgn
