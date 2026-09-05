#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>

namespace beyond_the_stars {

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
/// Opt-in capability for generated Ground jumps/drops. The host still supplies physical execution.
inline constexpr NavAction groundLink = NavAction::fromName("beyond-the-stars.ground-link");
} // namespace navigation_actions

} // namespace beyond_the_stars
